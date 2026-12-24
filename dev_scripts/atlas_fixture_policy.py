"""Readonly production habitat policy marker for disposable native fixtures.

No player control or live RAM switch is involved. An older ROM without the
marker can be used only after the caller verifies its historical pool layout.
"""
from pathlib import Path
import re
import subprocess
import tempfile

MARKER = "sAtlasHabitatFixtureMode"


def fixture_offset(rom: Path, sized_symbols: str):
    """Return verified default-zero ROM byte offset, or None for old ROMs."""
    rows = [line.split() for line in sized_symbols.splitlines()
            if line.endswith(" " + MARKER)]
    if not rows:
        return None
    if len(rows) != 1 or len(rows[0]) != 4:
        raise ValueError("unexpected habitat fixture policy symbol")
    address, length, kind, _ = rows[0]
    offset = int(address, 16) - 0x08000000
    if int(length, 16) != 1 or kind.lower() != "r" or not 0 <= offset < rom.stat().st_size:
        raise ValueError("habitat fixture marker is not a one-byte readonly ROM value")
    with rom.open("rb") as stream:
        stream.seek(offset)
        if stream.read(1) != b"\0":
            raise ValueError("original ROM habitat policy is not default production mode")
    return offset


def activate_fixture(copy: Path, offset):
    """Change only an already-isolated copy; fail if its byte is unexpected."""
    if offset is None:
        return
    with copy.open("r+b") as stream:
        stream.seek(offset)
        if stream.read(1) != b"\0":
            raise ValueError("fixture ROM habitat policy is not default mode")
        stream.seek(offset)
        stream.write(b"\1")


def historical_water_members(root: Path):
    """The immutable old 24-member roster, in legacy habitat/tier order."""
    source = (root / "include/constants/species.h").read_text()
    ids = {name: int(value) for name, value in
           re.findall(r"^\s*SPECIES_(\w+)\s*=\s*(\d+)\s*,", source, re.M)}
    for name, target in re.findall(r"^\s*SPECIES_(\w+)\s*=\s*SPECIES_(\w+)\s*,", source, re.M):
        if target in ids:
            ids[name] = ids[target]
    order = []
    for line in (root / "include/atlas_water_species.def").read_text().splitlines():
        if line.startswith("ATLAS_FISH("):
            order.extend(line[11:-1].split(", ")[1:])
    if len(order) != 24 or len(set(order)) != 24 or any(n not in ids for n in order):
        raise ValueError("invalid historical aquatic catalog")
    return [ids[name] for name in order]


def verify_pair(root: Path, rom: Path, elf: Path):
    """Prove ROM addresses from the ELF refer to the original fixture source."""
    with tempfile.TemporaryDirectory() as temp:
        rebuilt = Path(temp) / "linked.gba"
        subprocess.run(["arm-none-eabi-objcopy", "-O", "binary", str(elf), str(rebuilt)], check=True)
        subprocess.run([str(root / "tools/gbafix/gbafix"), str(rebuilt), "-p", "--silent"], check=True)
        if rebuilt.read_bytes() != rom.read_bytes():
            raise ValueError("fixture ROM does not match linked ELF")
