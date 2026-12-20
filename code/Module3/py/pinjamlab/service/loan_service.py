"""Orchestration only: LoanService coordinates domain objects and raises the
domain's own typed exceptions. No CSV parsing, no console output here.
"""
from __future__ import annotations

from ..domain.equipment import Equipment
from ..domain.loan import Loan
from ..domain.loan_error import (
    EquipmentUnavailable,
    FineCapReached,
    InvalidLoanDuration,
    QuotaExceeded,
    ReservationConflict,
    UnknownAssetTag,
    UnknownMember,
)
from ..domain.member import Member
from ..domain.result import Result
from .database import Database
from .txn_guard import txn_guard

MAX_LOAN_DAYS = 90
MAX_FINE_CAP = 200000


class LoanService:
    def __init__(self) -> None:
        self._catalog: dict[str, Equipment] = {}
        self._roster: dict[str, Member] = {}
        self._reservations: dict[str, tuple[str, str]] = {}
        self._unpaid_fines: dict[str, int] = {}
        self._db = Database()

    def add_equipment(self, equipment: Equipment) -> None:
        self._catalog[equipment.tag] = equipment

    def add_member(self, member: Member) -> None:
        self._roster[member.member_id] = member

    def reserve_equipment(self, tag: str, member_id: str, until_date: str) -> None:
        self._reservations[tag] = (member_id, until_date)

    def add_unpaid_fine(self, member_id: str, amount: int) -> None:
        self._unpaid_fines[member_id] = self._unpaid_fines.get(member_id, 0) + amount

    def find_equipment(self, tag: str) -> Equipment | None:
        return self._catalog.get(tag)

    def find_member(self, member_id: str) -> Member | None:
        return self._roster.get(member_id)

    @property
    def ledger(self) -> Database:
        return self._db

    def borrow(self, tag: str, member_id: str, days: int) -> Loan:
        equipment = self._catalog.get(tag)
        if equipment is None:
            raise UnknownAssetTag(tag)

        member = self._roster.get(member_id)
        if member is None:
            raise UnknownMember(member_id)

        if days > MAX_LOAN_DAYS:
            raise InvalidLoanDuration(days, MAX_LOAN_DAYS)

        # Checked before any mutation, same order as the C++ side:
        # availability, then quota.
        if not equipment.is_available():
            raise EquipmentUnavailable(tag)
        if tag in self._reservations:
            res_by, until_date = self._reservations[tag]
            if res_by != member_id:
                raise ReservationConflict(tag, res_by, until_date)
        current_fine = self._unpaid_fines.get(member_id, 0)
        if current_fine >= MAX_FINE_CAP:
            raise FineCapReached(current_fine, MAX_FINE_CAP)
        if not member.can_borrow():
            raise QuotaExceeded(member.active_loans, member.max_loans)

        with txn_guard(self._db) as db:
            member.record_loan()
            db.stage(f"loan:{member_id}:{tag}")
            try:
                equipment.mark_loaned()
            except Exception:
                member.undo_record_loan()
                raise
            db.stage(f"equipment:{tag}:loaned")

        return Loan(f"L-{tag}-{member_id}", tag, member_id, days)

    def try_borrow(self, tag: str, member_id: str, days: int) -> Result[Loan]:
        """Lab 3.1 refactor: returns Result[Loan] for EquipmentUnavailable
        (expected outcome), while allowing other LoanError exceptions to travel.
        """
        try:
            return Result.success(self.borrow(tag, member_id, days))
        except EquipmentUnavailable as exc:
            return Result.failure(str(exc))

    def return_item(self, tag: str, member_id: str) -> None:
        equipment = self._catalog.get(tag)
        member = self._roster.get(member_id)
        if equipment is not None:
            equipment.mark_returned()
        if member is not None:
            member.record_return()
