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
import atlas_habitat_supplements
import atlas_land_calibration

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
    def read(symbol,width=2):
        matches=[line.split() for line in nm.splitlines() if line.endswith(" "+symbol)]
        if len(matches)!=1 or len(matches[0])!=4:raise ValueError("missing table "+symbol)
        addr,size,kind,_=matches[0]
        offset=int(addr,16)-0x08000000;size=int(size,16)
        if width not in (1,2) or kind.lower()!="r" or offset<0 or size%width or offset+size>len(data):
            raise ValueError("invalid ROM span "+symbol)
        return list(struct.unpack("<"+("H" if width==2 else "B")*(size//width),data[offset:offset+size]))
    for symbol,expected in (("sLandPools",expected_land),("sLandPoolStarts",expected_starts),
                            ("sWaterPools",expected_water),("sWaterPoolStarts",expected_water_starts)):
        if read(symbol)!=expected:raise ValueError("stale or incorrect linked table "+symbol)
    if read("sAtlasHabitatFixtureMode",width=1)!=[0]:
        raise ValueError("production ROM fixture mode is not the read-only zero default")
    # The native actor path includes the inline world classifier. A stale
    # atlas_wildlife.o can link new tables yet still call the old worldless
    # basin API. Inspect the linked call sites, including the case where GCC
    # outlines the inline classifier into a separate local function.
    names = {line.split()[-1] for line in nm.splitlines() if len(line.split()) == 4}
    def disassemble(name):
        return subprocess.check_output(["arm-none-eabi-objdump", "-d", "--disassemble="+name,
                                        str(elf)], text=True)
    roots = ["AtlasWildlife_Tick"] + sorted(n for n in names if n == "Survey" or n.startswith("Survey."))
    for root in roots:
        code = disassemble(root)
        helpers = {n for n in names if n == "AtlasPokemon_SelectWorldLayer" or n.startswith("AtlasPokemon_SelectWorldLayer.")}
        for helper in helpers:
            if re.search(r"<"+re.escape(helper)+r">", code):
                code += disassemble(helper)
        if not all(re.search(r"<"+name+r"(?:\.[^>]+)?>", code)
                   for name in ("AtlasPokemon_SelectHabitatLayer", "AtlasVolcano_Sample")):
            raise ValueError("stale native world habitat call path in "+root)
    volcanic = bytes(read("sVolcanicSpecialists", width=1))
    expected_volcanic = [("NUMEL",1,4,2),("TORKOAL",1,2,1),
                         ("CAMERUPT",2,0,4),("GOLEM",2,0,2),("TURTONATOR",3,1,1)]
    stride, remainder = divmod(len(volcanic), len(expected_volcanic))
    if remainder or stride not in (6,8) or any(
            struct.unpack_from("<HBBB", volcanic, i*stride) != (ids[name],rarity,slope,crater)
            for i,(name,rarity,slope,crater) in enumerate(expected_volcanic)):
        raise ValueError("incorrect linked volcanic specialist table")
    all_ids=expected_land+expected_water
    if len(set(all_ids))!=len(all_ids) or 0 in all_ids:raise ValueError("duplicate or zero species")
    # Supplemental membership is a separate ROM table, not another species
    # roster. Rebuild expected ordered spans directly from validated data
    # instead of comparing generator totals or symbol sizes alone.
    supplements=atlas_habitat_supplements.rows()
    counts={}
    for medium,title,habitats,primary in (
      ("LAND","Land",atlas_habitats.HABITATS,expected_land),
      ("WATER","Water",atlas_water_habitats.ACTIVE_HABITATS,expected_water)):
        members=[]; starts=[0]*5 if medium=="WATER" else []
        for habitat in habitats:
            starts.append(len(members))
            for tier in atlas_habitats.TIERS:
                ids_here=[ids[r["species"]] for r in supplements if
                          (r["medium"],r["habitat"],r["rarity"])==(medium,habitat,tier)]
                if len(ids_here)!=len(set(ids_here)) or not set(ids_here)<=set(primary):
                    raise ValueError(f"invalid supplemental IDs: {medium}/{habitat}/{tier}")
                members.extend(ids_here);starts.append(len(members))
        if read(f"s{title}Supplements")!=(members or [0]):
            raise ValueError("stale supplemental "+title+" IDs")
        if read(f"s{title}SupplementStarts",width=1)!=starts:
            raise ValueError("stale supplemental "+title+" spans")
        counts[medium]=len(primary)+len(members)
    # Reconstruct calibration arrays independently from authored row membership
    # and exact linked species numbers. Weights are not extra roster IDs.
    calibrated=atlas_land_calibration.rows()
    override_ids=[];override_weights=[];override_starts=[0]
    extra_ids=[];extra_starts=[]
    for habitat in atlas_habitats.HABITATS:
        members=sorted((r for r in calibrated if r["habitat"]==habitat),
                       key=lambda r:ids[r["species"]])
        for row in members:
            if row["weight"]!=2:
                override_ids.append(ids[row["species"]])
                override_weights.append(row["weight"])
        override_starts.append(len(override_ids))
        extra_starts.append(len(extra_ids))
        for tier in atlas_habitats.TIERS:
            extra_ids.extend(ids[r["species"]] for r in members if r["extra"] and r["rarity"]==tier)
            extra_starts.append(len(extra_ids))
    for symbol,width,expected in (
      ("sLandCalibrationSpecies",2,override_ids or [0]),
      ("sLandCalibrationWeights",1,override_weights or [0]),
      ("sLandCalibrationStarts",2,override_starts),
      ("sLandCalibrationExtra",2,extra_ids or [0]),
      ("sLandCalibrationExtraStarts",2,extra_starts)):
        if read(symbol,width)!=expected:raise ValueError("stale calibration ROM table "+symbol)
    active={(ids[r["species"]],r["habitat"]):2 for r in rows}
    active.update({(ids[r["species"]],r["habitat"]):2 for r in supplements if r["medium"]=="LAND"})
    active.update({(ids[r["species"]],r["habitat"]):r["weight"] for r in calibrated})
    if {species for (species,_),weight in active.items() if weight} != set(expected_land):
        raise ValueError("active weighted land roster differs from primary roster IDs")
    counts["LAND"]=sum(weight>0 for weight in active.values())
    return dict(rom_sha256=hashlib.sha256(data).hexdigest(),land=len(expected_land),
                aquatic=len(expected_water),total=len(all_ids),
                land_memberships=counts["LAND"],aquatic_memberships=counts["WATER"],
                total_memberships=sum(counts.values()),weighted_land_overrides=len(override_ids),
                weighted_land_additions=len(extra_ids),ordered_spans_verified=True,
                native_volcanic_path_verified=True,volcanic_specialists=len(expected_volcanic))

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom",type=Path,default=ROOT/"pokeemerald.gba")
    parser.add_argument("--elf",type=Path,default=ROOT/"pokeemerald.elf")
    args=parser.parse_args()
    print(json.dumps(verify(args.rom,args.elf),indent=2))
