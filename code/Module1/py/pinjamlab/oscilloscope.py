"""Concrete Oscilloscope equipment subclass."""
from __future__ import annotations
from .asset_tag import AssetTag
from .equipment import Equipment


class Oscilloscope(Equipment):
    """Laboratory digital oscilloscope available for engineering lab loans."""

    def __init__(
        self,
        tag: AssetTag,
        model: str,
        bandwidth_mhz: int = 100,
        channels: int = 4,
    ) -> None:
        super().__init__(tag, model)
        if bandwidth_mhz <= 0:
            raise ValueError("Bandwidth (MHz) must be positive.")
        if channels <= 0:
            raise ValueError("Number of channels must be positive.")
        self._bandwidth_mhz: int = bandwidth_mhz
        self._channels: int = channels

    @property
    def bandwidth_mhz(self) -> int:
        return self._bandwidth_mhz

    @property
    def channels(self) -> int:
        return self._channels

    def daily_fine(self) -> int:
        return 60000

    def category_name(self) -> str:
        return "Oscilloscope"

    def __repr__(self) -> str:
        return (
            f"Oscilloscope(tag={self._tag!r}, model='{self._model}', "
            f"bandwidth_mhz={self._bandwidth_mhz}, channels={self._channels})"
        )
