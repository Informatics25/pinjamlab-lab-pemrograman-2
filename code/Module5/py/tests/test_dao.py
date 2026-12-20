"""One behaviour per test, each with its own fresh database (conftest.py)."""
import sqlite3

import pytest

from pinjamlab.domain.loan import Loan
from pinjamlab.io.loan_dao import LoanDao


def test_find_by_member_returns_only_that_members_loans(db):
    db.execute("INSERT INTO members (member_id, name, max_loans) VALUES ('M-101','Ayu',2)")
    db.execute("INSERT INTO equipment (tag, model, daily_fine, state) "
               "VALUES ('LP-001','ThinkPad',50000,'AVAILABLE')")
    db.execute("INSERT INTO members (member_id, name, max_loans) VALUES ('M-102','Budi',2)")
    db.execute("INSERT INTO equipment (tag, model, daily_fine, state) "
               "VALUES ('PR-014','Epson',35000,'AVAILABLE')")
    dao = LoanDao(db)

    dao.save(Loan("L-001", "LP-001", "M-101", 7))     # arrange
    dao.save(Loan("L-002", "PR-014", "M-102", 3))

    found = dao.find_by_member("M-101")               # act

    assert len(found) == 1                            # assert
    assert found[0].id == "L-001"


def test_find_by_member_with_no_loans_returns_empty(db):
    db.execute("INSERT INTO members (member_id, name, max_loans) VALUES ('M-101','Ayu',2)")
    assert LoanDao(db).find_by_member("M-101") == []


def test_fk_constraint_rejects_a_loan_for_a_nonexistent_member(db):
    db.execute("INSERT INTO equipment (tag, model, daily_fine, state) "
               "VALUES ('LP-001','ThinkPad',50000,'AVAILABLE')")
    dao = LoanDao(db)
    with pytest.raises(sqlite3.IntegrityError):
        dao.save(Loan("L-001", "LP-001", "GHOST", 7))


def test_fk_constraint_rejects_a_loan_for_a_nonexistent_tag(db):
    db.execute("INSERT INTO members (member_id, name, max_loans) VALUES ('M-101','Ayu',2)")
    dao = LoanDao(db)
    with pytest.raises(sqlite3.IntegrityError):
        dao.save(Loan("L-001", "GHOST-TAG", "M-101", 7))


def test_check_constraint_rejects_a_non_positive_duration(db):
    db.execute("INSERT INTO members (member_id, name, max_loans) VALUES ('M-101','Ayu',2)")
    db.execute("INSERT INTO equipment (tag, model, daily_fine, state) "
               "VALUES ('LP-001','ThinkPad',50000,'AVAILABLE')")
    dao = LoanDao(db)
    with pytest.raises(sqlite3.IntegrityError):
        dao.save(Loan("L-001", "LP-001", "M-101", 0))


def test_save_is_transactional_a_failed_insert_leaves_no_partial_row(db):
    db.execute("INSERT INTO members (member_id, name, max_loans) VALUES ('M-101','Ayu',2)")
    db.execute("INSERT INTO equipment (tag, model, daily_fine, state) "
               "VALUES ('LP-001','ThinkPad',50000,'AVAILABLE')")
    dao = LoanDao(db)
    with pytest.raises(sqlite3.IntegrityError):
        dao.save(Loan("L-001", "LP-001", "M-101", -3))
    assert dao.find_by_member("M-101") == []  # the rollback actually ran


def test_total_fines_for_member_matches_hand_calculation_on_sample_data(db):
    from pathlib import Path
    sample_sql = (Path(__file__).resolve().parents[2] / "sample-data" / "sample-data.sql").read_text(encoding="utf-8")
    db.executescript(sample_sql)
    dao = LoanDao(db)

    # M-101: L-012 (7 * 75000 = 525000) + L-024 (13 * 35000 = 455000) = 980000
    assert dao.total_fines_for_member("M-101") == 980000


def test_total_fines_for_member_returns_zero_when_no_loans(db):
    db.execute("INSERT INTO members (member_id, name, max_loans) VALUES ('M-999','Baru',2)")
    assert LoanDao(db).total_fines_for_member("M-999") == 0


def test_total_fines_for_member_is_immune_to_sql_injection(db):
    from pathlib import Path
    sample_sql = (Path(__file__).resolve().parents[2] / "sample-data" / "sample-data.sql").read_text(encoding="utf-8")
    db.executescript(sample_sql)
    dao = LoanDao(db)

    assert dao.total_fines_for_member("M-101' OR '1'='1") == 0
