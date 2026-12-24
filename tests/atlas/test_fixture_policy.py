#!/usr/bin/env python3
"""The native legacy-policy switch must be isolated to an explicitly copied ROM."""
from pathlib import Path
import shutil
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "dev_scripts"))
from atlas_fixture_policy import activate_fixture, fixture_offset


def refuses(rom, symbols):
    try:
        fixture_offset(rom, symbols)
    except ValueError:
        return
    raise AssertionError("malformed fixture policy symbol was accepted")


with tempfile.TemporaryDirectory() as temp:
    source = Path(temp) / "production.gba"
    copy = Path(temp) / "controlled.gba"
    original = bytes([7, 6, 0, 5])
    source.write_bytes(original)
    shutil.copyfile(source, copy)
    assert fixture_offset(source, "08000000 00000002 r Other") is None
    symbols = "08000002 00000001 r sAtlasHabitatFixtureMode"
    offset = fixture_offset(source, symbols)
    assert offset == 2
    activate_fixture(copy, offset)
    assert source.read_bytes() == original
    assert copy.read_bytes() == bytes([7, 6, 1, 5])
    for invalid in (
        "08000002 00000002 r sAtlasHabitatFixtureMode",
        "08000002 00000001 d sAtlasHabitatFixtureMode",
        "02000002 00000001 r sAtlasHabitatFixtureMode",
        "08000004 00000001 r sAtlasHabitatFixtureMode",
        "08000000 00000001 r sAtlasHabitatFixtureMode",
        symbols + "\n" + symbols,
    ):
        refuses(source, invalid)
    refuses(copy, symbols)
print("PASS readonly native fixture marker, copy isolation and malformed symbol refusal")
