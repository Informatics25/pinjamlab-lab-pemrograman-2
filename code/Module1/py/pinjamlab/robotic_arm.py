"""Concrete RoboticArm equipment subclass."""
from __future__ import annotations
from .asset_tag import AssetTag
from .equipment import Equipment


class RoboticArm(Equipment):
    """Laboratory multi-axis robotic arm available for robotics lab loans."""

    def __init__(
        self,
        tag: AssetTag,
        model: str,
        dof: int = 6,
        payload_grams: int = 500,
    ) -> None:
        super().__init__(tag, model)
        if dof <= 0:
            raise ValueError("Degrees of freedom (DOF) must be positive.")
        if payload_grams <= 0:
            raise ValueError("Payload (grams) must be positive.")
        self._dof: int = dof
        self._payload_grams: int = payload_grams

    @property
    def dof(self) -> int:
        return self._dof

    @property
    def payload_grams(self) -> int:
        return self._payload_grams

    def daily_fine(self) -> int:
        return 75000

    def category_name(self) -> str:
        return "RoboticArm"

    def __repr__(self) -> str:
        return (
            f"RoboticArm(tag={self._tag!r}, model='{self._model}', "
            f"dof={self._dof}, payload_grams={self._payload_grams})"
        )
