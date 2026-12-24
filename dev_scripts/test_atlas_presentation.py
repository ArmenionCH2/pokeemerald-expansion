#!/usr/bin/env python3
"""Qualify native candidate presentation with real mGBA field input.

Writes only isolated test ROM copies and disposable saves. Qualification of
a fixture is not production geographic coverage. Return 3 means unobserved.
"""
import argparse
import concurrent.futures
from collections import Counter
import fcntl
import hashlib
import json
import os
import shutil
import struct
import subprocess
import tempfile
import time
from pathlib import Path
from atlas_candidate_audit import audit_catalog, audit_aquatic_catalog, LEGACY_CATALOG
from atlas_fixture_policy import activate_fixture, fixture_offset, historical_water_members

ROOT = Path(__file__).resolve().parents[1]
p = argparse.ArgumentParser(description=__doc__)
p.add_argument("species", nargs="*", help="optional candidate species names")
p.add_argument("--rom", type=Path, default=ROOT/"pokeemerald.gba")
p.add_argument("--elf", type=Path, default=ROOT/"pokeemerald.elf")
p.add_argument("--catalog", type=Path, help="candidate addition CSV; default original 62 (land) or water_expansion.csv (aquatic)")
p.add_argument("--aquatic", action="store_true", help="qualify only water-admitted candidates")
p.add_argument("--layer", choices=("surface","underwater"), default="surface")
p.add_argument("--alternate-route",action="store_true",help="bounded alternate four-direction aquatic key route")
p.add_argument("--batch-size", type=int, choices=(1,2,3), default=3)
p.add_argument("--batch-index", type=int)
p.add_argument("--jobs", type=int, choices=range(1,7), default=1)
p.add_argument("--retry-unobserved", action="store_true", help="retry only missing observations as single-species fixtures")
a = p.parse_args()
if not a.aquatic and (a.layer!="surface" or a.alternate_route):p.error("--layer underwater and --alternate-route require --aquatic")
rom, elf = a.rom.resolve(), a.elf.resolve()
# Verify that symbols identify the exact ROM before deriving fixture offsets.
with tempfile.TemporaryDirectory() as tmp:
    rebuilt=Path(tmp)/"linked.gba"
    subprocess.run(["arm-none-eabi-objcopy","-O","binary",str(elf),str(rebuilt)],check=True)
    subprocess.run([str(ROOT/"tools/gbafix/gbafix"),str(rebuilt),"-p","--silent"],check=True)
    if hashlib.sha256(rebuilt.read_bytes()).digest()!=hashlib.sha256(rom.read_bytes()).digest():
        p.error("ROM does not match ELF")
catalog = (a.catalog or (ROOT/"data/atlas/water_expansion.csv" if a.aquatic else LEGACY_CATALOG)).resolve()
records = audit_aquatic_catalog(catalog) if a.aquatic else audit_catalog(catalog)
catalog_hash=hashlib.sha256(catalog.read_bytes()).hexdigest()
indexed = {r["species"]:r for r in records}
chosen = a.species or list(indexed)
if len(chosen)!=len(set(chosen)) or any(x not in indexed for x in chosen):
    p.error("unknown or duplicate candidate")
rows=[]
for x in chosen:
    r=indexed[x]
    # Compile source pixels into exactly the native 4bpp frame format and
    # compute a per-frame digest independently of the running VRAM loader.
    with tempfile.TemporaryDirectory() as tmp:
        raw=Path(tmp)/"frames.4bpp"
        subprocess.run([str(ROOT/"tools/gbagfx/gbagfx"),str(ROOT/r["image_path"]),str(raw),"-mwidth","4","-mheight","4"],check=True)
        data=raw.read_bytes()
    if len(data)!=512*r["frames"]:p.error("unexpected compiled frame size for "+x)
    hashes=[]
    for start in range(0,len(data),512):
        value=2166136261
        for word in struct.unpack("<256H",data[start:start+512]):
            value=((value^word)*16777619)&0xffffffff
        hashes.append(value)
    rows.append((r["species_id"],r["picture_table"],r["animation"],r["normal_palette"],r["width"],hashes))
syms=subprocess.check_output(["arm-none-eabi-nm",str(elf)],text=True)
sized=subprocess.check_output(["arm-none-eabi-nm","-S",str(elf)],text=True)
try:
    habitat_fixture_offset=fixture_offset(rom,sized)
except ValueError as error:
    p.error(str(error))
if habitat_fixture_offset is not None:
    print("CONTROLLED HABITAT POLICY: legacy classifier + substituted pools; not active ecological-range evidence", flush=True)
names=Counter(x.split()[-1] for x in syms.splitlines() if x.split())
if any(any(names[symbol]!=1 for symbol in (pic,anim,pal)) for _,pic,anim,pal,_,_ in rows):
    p.error("expected picture table missing in linked ELF")
def span(name):
    matches=[x.split() for x in sized.splitlines() if x.endswith(" "+name)]
    if len(matches)!=1 or len(matches[0])!=4:
        p.error("missing sized symbol "+name)
    addr,length,kind,_=matches[0];addr=int(addr,16)-0x08000000;length=int(length,16)
    if kind.lower()!="r" or addr<0 or not length or length%2 or addr+length>rom.stat().st_size:
        p.error("invalid ROM u16 table "+name)
    return addr,length
# Fail closed if the linked production ABI differs from pinned probe offsets.
abi={"sAtlasActorRoster":84,"gObjectEvents":576,"gSprites":4420,"gTasks":640,
     "sSpriteTileRangeTags":128,"sSpriteTileRanges":256,"sSpritePaletteTags":32,"sSpriteTileAllocBitmap":128}
for name,wanted in abi.items():
    matches=[x.split() for x in sized.splitlines() if x.endswith(" "+name)]
    if len(matches)!=1 or int(matches[0][1],16)!=wanted:p.error("probe ABI mismatch: "+name)
land,water,spans=map(span,("sLandPools","sWaterPools","sLandPoolStarts"))
for i,x in enumerate((land,water,spans)):
    for y in (land,water,spans)[i+1:]:
        if x[0]<y[0]+y[1] and y[0]<x[0]+x[1]:p.error("overlapping table symbols")
if spans[1]!=100:p.error("unexpected land pool layout")
hasWaterSpans=any(x.endswith(" sWaterPoolStarts") for x in sized.splitlines())
if hasWaterSpans:
    waterSpans=span("sWaterPoolStarts")
    if waterSpans[1]!=70 or any(waterSpans[0]<x[0]+x[1] and x[0]<waterSpans[0]+waterSpans[1] for x in (land,water,spans)):
        p.error("invalid water pool span symbol")
    with rom.open("rb") as f:
        f.seek(waterSpans[0]);wstarts=struct.unpack("<35H",f.read(70))
        f.seek(water[0]);wold=struct.unpack("<"+"H"*(water[1]//2),f.read(water[1]))
    if wstarts[:5]!=(0,)*5 or wstarts[-1]!=len(wold) or not all(wold):p.error("invalid water pool bounds")
    for h in range(1,7):
        wr=wstarts[5*h:5*h+5]
        if wr[0]!=wstarts[5*h-1] or any(x>=y for x,y in zip(wr,wr[1:])):p.error("invalid water rarity spans")
    if habitat_fixture_offset is None:
        widths=[wstarts[5*h+t+1]-wstarts[5*h+t] for h in range(1,7) for t in range(4)]
        firsts=[wold[wstarts[5*h+t]] for h in range(1,7) for t in range(4)]
        if len(set(widths))!=1 or widths[0] not in (1,2) or firsts!=historical_water_members(ROOT):
            p.error("missing fixture policy marker and unrecognized historical water spans")
else:
    if water[1]!=56:p.error("unexpected legacy water pool layout")
    with rom.open("rb") as f:
        f.seek(water[0]);legacyWater=struct.unpack("<28H",f.read(56))
    if habitat_fixture_offset is not None or list(legacyWater)!=[0]*4+historical_water_members(ROOT):p.error("invalid legacy water pool entries")
    # Legacy fixed-width row 0 is dry and must remain zero.
    wstarts=None
with rom.open("rb") as f:
    f.seek(spans[0]);starts=struct.unpack("<50H",f.read(spans[1]))
    f.seek(land[0]);old=struct.unpack("<"+"H"*(land[1]//2),f.read(land[1]))
if starts[0]!=0 or starts[-1]!=len(old) or not all(old):p.error("invalid flat pools")
for h in range(10):
    row=starts[5*h:5*h+5]
    if (h and row[0]!=starts[5*h-1]) or any(x>=y for x,y in zip(row,row[1:])):
        p.error("invalid land rarity spans")
rom_hash=hashlib.sha256(rom.read_bytes()).hexdigest()
elf_hash=hashlib.sha256(elf.read_bytes()).hexdigest()
harness_hash=hashlib.sha256((ROOT/"tests/atlas/emulator.c").read_bytes()).hexdigest()
tag=rom_hash[:12]
out=ROOT/"build/atlas-presentation"/tag
out.mkdir(parents=True,exist_ok=True)
lock=(out/".run.lock").open("a")
fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
out=out/("run-"+str(time.time_ns()))
out.mkdir()
exe=out/"emulator"
subprocess.run([os.environ.get("CC","cc"),"-O2",str(ROOT/"tests/atlas/emulator.c"),"-lmgba","-o",str(exe)],check=True)
symbols=out/"symbols.txt";symbols.write_text(syms)
groups=[rows[i:i+a.batch_size] for i in range(0,len(rows),a.batch_size)]
if a.batch_index is not None:
    if not 0<=a.batch_index<len(groups):p.error("batch index out of range")
    groups=[groups[a.batch_index]]
def run(batch):
    folder=out/("batch-"+"-".join(str(i) for i,_,_,_,_,_ in batch))
    folder.mkdir(exist_ok=True)
    (folder/"build/atlas-emulator").mkdir(parents=True,exist_ok=True)
    fixture=folder/"atlas.gba";shutil.copyfile(rom,fixture)
    activate_fixture(fixture,habitat_fixture_offset)
    (folder/"atlas.sav").unlink(missing_ok=True)
    manifest=folder/"manifest.txt";manifest.write_text("".join(f"{i} {pic} {anim} {pal} {w} {len(hashes)} "+" ".join(f"{h:08x}" for h in hashes)+"\n" for i,pic,anim,pal,w,hashes in batch))
    replacements=[]
    for h in range(10):
        row=starts[5*h:5*h+5]
        for tier,(begin,end) in enumerate(zip(row,row[1:])):
            replacements.extend(batch[(i+h+tier)%len(batch)][0] for i in range(end-begin))
    assert(len(replacements)==len(old))
    with fixture.open("r+b") as f:
        if a.aquatic:
            f.seek(land[0]);f.write(bytes(land[1]))
            waterValues=[]
            if wstarts is None:
                waterValues=[0]*4+[batch[i%len(batch)][0] for i in range(24)]
            else:
                for h in range(1,7):
                    row=wstarts[5*h:5*h+5]
                    for tier,(begin,end) in enumerate(zip(row,row[1:])):
                        waterValues.extend(batch[(i+h+tier)%len(batch)][0] for i in range(end-begin))
            if len(waterValues)*2!=water[1]:raise ValueError("invalid water fixture size")
            f.seek(water[0]);f.write(struct.pack("<"+"H"*len(waterValues),*waterValues))
        else:
            f.seek(land[0]);f.write(struct.pack("<"+"H"*len(old),*replacements))
            f.seek(water[0]);f.write(bytes(water[1]))
    log=folder/"result.log"
    option="--presentation="
    if a.aquatic:
        option=("--water-presentation" if a.layer=="surface" else "--deep-presentation")+("-alt=" if a.alternate_route else "=")
    with log.open("w") as stream:
        try:status=subprocess.run([str(exe),str(fixture),str(symbols),option+str(manifest)],
                                  cwd=folder,stdout=stream,stderr=subprocess.STDOUT,timeout=600,pass_fds=(lock.fileno(),)).returncode
        except subprocess.TimeoutExpired:status="timeout"
    lines=log.read_text(errors="replace").splitlines()
    print("\n".join(x for x in lines if x.startswith("PRESENTATION ")),flush=True)
    print(f"{folder.name}: {status}; {log}",flush=True)
    # Do not retain a full copied ROM for each group. Evidence and test save stay.
    fixture.unlink(missing_ok=True)
    receipts={}
    receipt_error=False
    for line in lines:
        if line.startswith("PRESENTATION species="):
            fields=line.split()
            try:
                kv=dict(field.split("=",1) for field in fields[1:-1])
                species=int(kv["species"])
                if species in receipts or fields[-1] not in ("PASS","UNOBSERVED") or (a.aquatic and (kv.get("medium")!="water" or kv.get("layer")!=a.layer)):
                    receipt_error=True
                receipts[species]=dict(kv,result=fields[-1])
            except (ValueError, KeyError):
                receipt_error=True
    expected={b[0] for b in batch}
    if status in (0,3) and (receipt_error or receipts.keys()!=expected):
        status="invalid receipts"
    if status==0 and any(row["result"]!="PASS" for row in receipts.values()):
        status="conflicting receipt"
    if status==3 and all(row["result"]=="PASS" for row in receipts.values()):
        status="conflicting receipt"
    return dict(batch=folder.name,status=status,receipts=receipts)
with concurrent.futures.ThreadPoolExecutor(max_workers=a.jobs) as pool:
    results=list(pool.map(run,groups))
    retries=[]
    if a.retry_unobserved and a.batch_size>1:
        missing={species for r in results if r["status"]==3 for species,receipt in r["receipts"].items() if receipt["result"]=="UNOBSERVED"}
        retries=list(pool.map(run,[[row] for row in rows if row[0] in missing]))
all_results=results+retries
qualified={species for r in all_results if r["status"] in (0,3) for species,receipt in r["receipts"].items() if receipt["result"]=="PASS"}
wanted={r[0] for group in groups for r in group}
hard=[r for r in all_results if r["status"] not in (0,3)]
report=dict(rom_sha256=rom_hash,elf_sha256=elf_hash,harness_sha256=harness_hash,
            catalog=str(catalog),catalog_sha256=catalog_hash,habitat_policy="controlled-legacy-pool-substitution",medium="water" if a.aquatic else "land",layer=a.layer,alternate_route=a.alternate_route,
            requested=sorted(wanted),qualified=sorted(qualified),unobserved=sorted(wanted-qualified),
            hard_failures=[r["batch"] for r in hard],results=all_results)
(out/"qualification.json").write_text(json.dumps(report,indent=2)+"\n")
print(f"QUALIFICATION {len(qualified & wanted)}/{len(wanted)}; {len(hard)} hard failures; {out/'qualification.json'}",flush=True)
if hard:raise SystemExit(1)
if wanted-qualified:raise SystemExit(3)
