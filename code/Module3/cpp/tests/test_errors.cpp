// One test per failure mode in the LoanError hierarchy, plus the catch-order
// and catch-precision guarantees the module's Figure "Hierarchy" promises.

#include "mini_catch.hpp"
#include "pinjamlab/app/runner.hpp"
#include "pinjamlab/app/seed.hpp"
#include "pinjamlab/service/loan_service.hpp"
#include <fstream>

using namespace pinjamlab;

static LoanService seeded() {
    LoanService svc;
    seedPinjamLab(svc);
    return svc;
}

TEST_CASE("UnknownAssetTag: unknown tag, carries the tag") {
    LoanService svc = seeded();
    try {
        (void)svc.borrow("LP-999", "M-101", 7);
        REQUIRE(false);  // must not reach here
    } catch (const UnknownAssetTag& e) {
        REQUIRE(e.tag() == "LP-999");
        REQUIRE(std::string(e.what()) == "Unknown asset tag: LP-999");
    }
}

TEST_CASE("UnknownMember: unknown member, carries the id") {
    LoanService svc = seeded();
    try {
        (void)svc.borrow("LP-001", "M-404", 7);
        REQUIRE(false);
    } catch (const UnknownMember& e) {
        REQUIRE(e.memberId() == "M-404");
    }
}

TEST_CASE("InvalidLoanDuration: business-rule maximum, not the format check") {
    LoanService svc = seeded();
    try {
        (void)svc.borrow("LP-001", "M-101", 400);
        REQUIRE(false);
    } catch (const InvalidLoanDuration& e) {
        REQUIRE(e.days() == 400);
        REQUIRE(e.maxDays() == 90);
        REQUIRE(std::string(e.what()) == "Loan duration exceeds maximum: 400 > 90");
    }
}

TEST_CASE("EquipmentUnavailable: already on loan, carries the tag") {
    LoanService svc = seeded();  // LP-002 was loaned to M-103 during seeding
    try {
        (void)svc.borrow("LP-002", "M-101", 7);
        REQUIRE(false);
    } catch (const EquipmentUnavailable& e) {
        REQUIRE(e.tag() == "LP-002");
    }
}

TEST_CASE("QuotaExceeded: over quota, carries active and limit") {
    LoanService svc = seeded();  // M-102 was seeded to exactly 2/2
    try {
        (void)svc.borrow("LP-003", "M-102", 7);
        REQUIRE(false);
    } catch (const QuotaExceeded& e) {
        REQUIRE(e.active() == 2);
        REQUIRE(e.limit() == 2);
    }
}

TEST_CASE("Every concrete error is catchable as the LoanError family") {
    LoanService svc = seeded();
    int caughtAsFamily = 0;
    const struct { const char* tag; const char* member; int days; } cases[] = {
        {"LP-999", "M-101", 7}, {"LP-001", "M-404", 7}, {"LP-001", "M-101", 400},
        {"LP-002", "M-101", 7}, {"LP-003", "M-102", 7},
    };
    for (const auto& c : cases) {
        try {
            (void)svc.borrow(c.tag, c.member, c.days);
        } catch (const LoanError&) {
            ++caughtAsFamily;
        }
    }
    REQUIRE(caughtAsFamily == 5);
}

TEST_CASE("Catch order: most-specific handler runs when listed first") {
    // Mirrors the module's warning that catch (LoanError&) above
    // catch (QuotaExceeded&) makes the second one unreachable -- this test
    // proves the CORRECT order (specific first) actually dispatches specific.
    LoanService svc = seeded();
    bool sawQuotaExceeded = false;
    bool sawGenericLoanError = false;
    try {
        (void)svc.borrow("LP-003", "M-102", 7);
    } catch (const QuotaExceeded&) {
        sawQuotaExceeded = true;
    } catch (const LoanError&) {
        sawGenericLoanError = true;
    }
    REQUIRE(sawQuotaExceeded);
    REQUIRE(!sawGenericLoanError);
}

TEST_CASE("A successful borrow raises nothing and updates both entities") {
    LoanService svc = seeded();
    const Loan loan = svc.borrow("LP-001", "M-101", 7);
    REQUIRE(loan.tag() == "LP-001");
    REQUIRE(loan.memberId() == "M-101");
    REQUIRE(svc.findEquipment("LP-001")->isAvailable() == false);
    REQUIRE(svc.findMember("M-101")->activeLoans() == 1);
}

TEST_CASE("Original Lab 2.1: ReservationConflict carries tag, reservedBy, and untilDate") {
    LoanService svc = seeded();
    svc.reserveEquipment("LP-001", "M-103", "2026-12-31");
    try {
        (void)svc.borrow("LP-001", "M-101", 7);
        REQUIRE(false);
    } catch (const ReservationConflict& e) {
        REQUIRE(e.tag() == "LP-001");
        REQUIRE(e.reservedBy() == "M-103");
        REQUIRE(e.untilDate() == "2026-12-31");
        REQUIRE(std::string(e.what()) ==
                "Reservation conflict on LP-001: reserved by M-103 until 2026-12-31");
    }
}

TEST_CASE("Original Lab 2.1: FineCapReached carries currentFine and maxCap") {
    LoanService svc = seeded();
    svc.addUnpaidFine("M-103", 250000);
    try {
        (void)svc.borrow("LP-003", "M-103", 7);
        REQUIRE(false);
    } catch (const FineCapReached& e) {
        REQUIRE(e.currentFine() == 250000);
        REQUIRE(e.maxCap() == 200000);
        REQUIRE(std::string(e.what()) == "Fine cap reached: Rp 250000 >= max Rp 200000");
    }
}

TEST_CASE("Lab 1.3 BYO Input: my-bad-requests.csv matches my-expected-output.txt") {
    LoanService svc = seeded();
    svc.reserveEquipment("LP-001", "M-103", "2026-12-31");
    svc.addUnpaidFine("M-103", 250000);
    const auto res = runCatalogue(svc, "sample-data/my-bad-requests.csv");
    REQUIRE(res.total == 5);
    REQUIRE(res.rejected == 5);
    REQUIRE(res.exitCode() == 1);

    std::ifstream expected("sample-data/my-expected-output.txt");
    REQUIRE(expected.good());
    std::string line;
    std::size_t idx = 0;
    while (std::getline(expected, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        REQUIRE(idx < res.rejectedLines.size());
        REQUIRE(res.rejectedLines[idx] == line);
        ++idx;
    }
    REQUIRE(idx == 5);
}

int main() { return test_runner::runAll(); }
