#!/usr/bin/env python3
"""Check the actual linked ROM's land/aquatic lookup tables against source.

A successful make invocation alone is not evidence that a changed catalog
was rebuilt. This fails on a stale pool or mismatched ROM/ELF.
"""
import argparse
import csv
import hashlib
import json
import re
import struct
import subprocess
import tempfile
from pathlib import Path
import atlas_habitats
import atlas_water_habitats

ROOT=Path(__file__).resolve().parents[1]
def verify(rom,elf):
    data=rom.read_bytes()
    with tempfile.TemporaryDirectory() as d:
        rebuilt=Path(d)/"linked.gba"
        subprocess.run(["arm-none-eabi-objcopy","-O","binary",str(elf),str(rebuilt)],check=True)
        subprocess.run([str(ROOT/"tools/gbafix/gbafix"),str(rebuilt),"-p","--silent"],check=True)
        if data!=rebuilt.read_bytes():raise ValueError("ROM does not match ELF")
    source=(ROOT/"include/constants/species.h").read_text()
    ids={n:int(v) for n,v in re.findall(r"^\s*SPECIES_(\w+)\s*=\s*(\d+)\s*,",source,re.M)}
    for name,target in re.findall(r"^\s*SPECIES_(\w+)\s*=\s*SPECIES_(\w+)\s*,",source,re.M):
        if target in ids:ids[name]=ids[target]
    rows=[]
    for source in atlas_habitats.ACTIVE_SOURCES:
        with source.open() as f:rows.extend(csv.DictReader(f))
    expected_land=[];expected_starts=[]
    for habitat in atlas_habitats.HABITATS:
        expected_starts.append(len(expected_land))
        for tier in atlas_habitats.TIERS:
            tier_ids=[ids[r["species"]] for r in rows if r["habitat"]==habitat and r["rarity"]==tier]
            if not tier_ids:raise ValueError(f"empty {habitat}/{tier}")
            expected_land.extend(tier_ids);expected_starts.append(len(expected_land))
    water_names, water_starts = atlas_water_habitats.spans()
    expected_water = [ids[n] for n in water_names]
    expected_water_starts = [n for row in water_starts for n in row]
    nm=subprocess.check_output(["arm-none-eabi-nm","-S",str(elf)],text=True)
    def read(symbol):
        matches=[line.split() for line in nm.splitlines() if line.endswith(" "+symbol)]
        if len(matches)!=1 or len(matches[0])!=4:raise ValueError("missing table "+symbol)
        addr,size,kind,_=matches[0]
        offset=int(addr,16)-0x08000000;size=int(size,16)
        if kind.lower()!="r" or offset<0 or size%2 or offset+size>len(data):
            raise ValueError("invalid ROM span "+symbol)
        return list(struct.unpack("<"+"H"*(size//2),data[offset:offset+size]))
    for symbol,expected in (("sLandPools",expected_land),("sLandPoolStarts",expected_starts),
                            ("sWaterPools",expected_water),("sWaterPoolStarts",expected_water_starts)):
        if read(symbol)!=expected:raise ValueError("stale or incorrect linked table "+symbol)
    all_ids=expected_land+expected_water
    if len(set(all_ids))!=len(all_ids) or 0 in all_ids:raise ValueError("duplicate or zero species")
    return dict(rom_sha256=hashlib.sha256(data).hexdigest(),land=len(expected_land),
                aquatic=len(expected_water),total=len(all_ids),ordered_spans_verified=True)

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom",type=Path,default=ROOT/"pokeemerald.gba")
    parser.add_argument("--elf",type=Path,default=ROOT/"pokeemerald.elf")
    args=parser.parse_args()
    print(json.dumps(verify(args.rom,args.elf),indent=2))
