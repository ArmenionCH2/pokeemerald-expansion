#!/usr/bin/env python3
"""Run and aggregate controlled native presentation for only the 100 new species.

The existing observer verifies real native actor lifetimes, sprite/OAM,
palette and movement; here all four catalog/layer runs must identify the
same ROM/ELF and exact candidate catalog hashes. Controlled tests do not
prove natural geographic admission.
"""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import sys

from atlas_candidate_audit import audit_catalog, audit_aquatic_catalog
import atlas_habitats as land
import atlas_water_habitats as water

ROOT = land.ROOT


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom", type=Path, default=ROOT/"pokeemerald.gba")
    parser.add_argument("--elf", type=Path, default=ROOT/"pokeemerald.elf")
    parser.add_argument("--jobs", type=int, choices=range(1,7), default=6)
    parser.add_argument("--batch-size", type=int, choices=(1,2,3), default=3)
    args = parser.parse_args()
    rom, elf = args.rom.resolve(), args.elf.resolve()
    rom_hash, elf_hash = sha(rom), sha(elf)
    specs = [
        ("warm-land", land.EXPANSION_500_WARM_SOURCE, False, "surface", 40),
        ("cool-land", land.EXPANSION_500_COOL_SOURCE, False, "surface", 36),
        ("water-surface", water.EXPANSION_500_SOURCE, True, "surface", 24),
        ("water-underwater", water.EXPANSION_500_SOURCE, True, "underwater", 24),
    ]
    folder = ROOT/"build/atlas-presentation"/rom_hash[:12]
    results, unique = {}, set()
    for label, catalog, aquatic, layer, count in specs:
        audit = audit_aquatic_catalog if aquatic else audit_catalog
        candidate_names = {r["species_id"]:r["species"] for r in audit(catalog)}
        wanted = set(candidate_names)
        if len(wanted) != count:
            raise ValueError(f"{label}: expected {count} distinct additions")
        if not aquatic or layer == "surface":
            if wanted & unique:
                raise ValueError(f"duplicate additions: {label}")
            unique |= wanted
        def run(wanted_ids, alternate=False):
            # Fresh receipt only: an old receipt (even for the exact ROM)
            # cannot be mistaken for a newly executed qualification.
            prior = set(folder.glob("run-*/qualification.json"))
            command = [
                sys.executable, str(ROOT/"dev_scripts/test_atlas_presentation.py"),
                "--rom", str(rom), "--elf", str(elf), "--catalog", str(catalog),
                "--jobs",str(args.jobs),"--batch-size",str(args.batch_size),"--retry-unobserved",
            ]
            if aquatic:
                command += ["--aquatic","--layer",layer]
            if alternate:
                command += ["--alternate-route","--batch-size","1"]
            if wanted_ids!=wanted:
                command += [candidate_names[i] for i in sorted(wanted_ids)]
            status = subprocess.run(command,cwd=ROOT,check=False).returncode
            matches=[]
            for path in set(folder.glob("run-*/qualification.json"))-prior:
                report=json.loads(path.read_text())
                if (report.get("rom_sha256")==rom_hash
                    and report.get("elf_sha256")==elf_hash
                    and report.get("catalog_sha256")==sha(catalog)
                    and report.get("habitat_policy")=="controlled-legacy-pool-substitution"
                    and report.get("medium")==("water" if aquatic else "land")
                    and report.get("layer")==layer
                    and report.get("alternate_route")==alternate
                    and set(report.get("requested",[]))==wanted_ids):
                    matches.append((path,report))
            if len(matches)!=1:
                return dict(status=status,error="missing or ambiguous fresh matching native receipt",
                            requested=sorted(wanted_ids),qualified=[],unobserved=sorted(wanted_ids))
            path,report=matches[0]
            qualified=set(report["qualified"])
            unobserved=set(report["unobserved"])
            if qualified-wanted_ids or unobserved!=wanted_ids-qualified:
                raise ValueError(f"{label}: contradictory candidate receipts")
            return dict(status=status,receipt=str(path.relative_to(ROOT)),
                        requested=sorted(wanted_ids),qualified=sorted(qualified),
                        unobserved=sorted(unobserved),hard_failures=report["hard_failures"])
        print(f"START {label}: {count} requested native presentations",flush=True)
        attempts=[run(wanted)]
        # For ordinary unobserved (exit 3) aquatic candidates only, use the
        # alternate native route. Never retry or hide crashes/invalid receipts.
        if aquatic and attempts[0]["status"]==3 and not attempts[0].get("error") and not attempts[0].get("hard_failures"):
            missing=set(attempts[0]["unobserved"])
            if missing:
                print(f"ALTERNATE native {label} route: {len(missing)} previously unobserved",flush=True)
                attempts.append(run(missing,alternate=True))
        qualified={i for attempt in attempts for i in attempt["qualified"]}
        blocked=any(attempt.get("hard_failures") or attempt.get("error") or attempt["status"] not in (0,3)
                    for attempt in attempts)
        results[label]=dict(status=1 if blocked else 3 if wanted-qualified else 0,
                            requested=sorted(wanted),qualified=sorted(qualified),
                            unobserved=sorted(wanted-qualified),attempts=attempts)
    if len(unique)!=100:
        raise ValueError("expected exactly 100 new species, independent of layer duplication")
    successful = sum(len(r["qualified"]) for r in results.values())
    complete = successful==124 and all(r["status"]==0 and not r.get("hard_failures") and not r.get("error") for r in results.values())
    if sha(rom)!=rom_hash or sha(elf)!=elf_hash:
        raise ValueError("ROM or ELF changed during native qualification")
    folder.mkdir(parents=True,exist_ok=True)
    path=folder/"roster500-summary.json"
    path.write_text(json.dumps(dict(rom_sha256=rom_hash,elf_sha256=elf_hash,
        policy="controlled presentation only; no claim of natural habitat discovery",
        distinct_additions=len(unique),observations_qualified=successful,observations_requested=124,
        complete=complete,runs=results),indent=2)+"\n")
    print(f"ROSTER 500 NATIVE PRESENTATION: {successful}/124 qualified; {path}",flush=True)
    return 0 if complete else 1


if __name__ == "__main__":
    raise SystemExit(main())
