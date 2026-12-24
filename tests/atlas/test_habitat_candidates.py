#!/usr/bin/env python3
"""Compile isolated historical and staged land pools, and qualify selector coverage."""
from collections import Counter
import csv
import hashlib
import re
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "dev_scripts"))
import atlas_habitats
from atlas_candidate_audit import audit_catalog
import atlas_water_habitats

subprocess.run([sys.executable, "dev_scripts/atlas_water_habitats.py", "--check"], cwd=ROOT, check=True)
legacy_aquatic = atlas_water_habitats.legacy_rows()
assert len(legacy_aquatic) == len({r["species"] for r in legacy_aquatic}) == 24
aquatic = atlas_water_habitats.rows(legacy=True)
assert len(aquatic) == len({r["species"] for r in aquatic}) == 48
for h in atlas_water_habitats.HABITATS:
    assert Counter(r["rarity"] for r in aquatic if r["habitat"] == h) == dict.fromkeys(atlas_water_habitats.TIERS, 2)

assert len(audit_catalog(atlas_habitats.EXPANSION_SOURCE)) == 62
records = audit_catalog(atlas_habitats.EXPANSION_300_SOURCE)
assert len(records) == 150
for habitat in atlas_habitats.HABITATS:
    members = [r for r in records if r["habitat"] == habitat]
    tiers = [r["rarity"] for r in members]
    assert len(tiers) == 15
    for start in range(0, 15, 5):
        assert all(int(r["milestone"]) == 200 + start * 10 for r in members[start:start+5])
        assert Counter(tiers[start:start+5]) == {"COMMON": 2, "UNCOMMON": 1, "RARE": 1, "VERY_RARE": 1}
records400 = audit_catalog(atlas_habitats.EXPANSION_400_SOURCE)
assert len(records400) == 76
assert all(int(r["milestone"]) == 400 for r in records400)
assert {r["habitat"] for r in records400} == set(atlas_habitats.HABITATS)
warm500 = audit_catalog(atlas_habitats.EXPANSION_500_WARM_SOURCE)
cool500 = audit_catalog(atlas_habitats.EXPANSION_500_COOL_SOURCE)
assert len(warm500) == 40 and len(cool500) == 36
assert {r["habitat"] for r in warm500} <= {"GRASSLAND", "JUNGLE", "SAVANNA", "DESERT", "COAST"}
assert {r["habitat"] for r in cool500} <= {"FOREST", "TAIGA", "TUNDRA", "WETLAND", "UPLAND"}
assert all(int(r["milestone"]) == 500 and r["reason"].strip() for r in warm500+cool500)
assert len({r["species_id"] for r in warm500+cool500}) == 76
print("PASS 76 additional dry-land native graphics chains; controlled presentation is a separate gate")

# Stable geographic family identities of all 400 previously published
# species, independent of the larger source generator. New source-family
# rows may interleave numerically, but old IDs and roots may not change.
old_names = {r["species"] for r in aquatic}
for path in atlas_habitats.BASELINE400_SOURCES:
    with path.open() as f:
        old_names.update(r["species"] for r in csv.DictReader(f))
family_rows = []
all_family_names = set()
for line in (ROOT/"include/atlas_range_families.def").read_text().splitlines():
    m = re.fullmatch(r"ATLAS_RANGE_FAMILY\((\w+), (\w+)\)", line)
    if m:
        all_family_names.add(m[1])
        if m[1] in old_names:
            family_rows.append(line+"\n")
assert len(old_names)==len(family_rows)==400
assert len(all_family_names)==500
assert hashlib.sha256("".join(family_rows).encode()).hexdigest() == "7d9146e2fef08177eaba0c1d3b3e555a2d6c114feff3ae3cfc0a877d3aa5735f"
print("PASS all 400 previous geographic family keys unchanged")

source = r'''
#include "global.h"
#include "atlas_pokemon.h"
#include "atlas_plan.h"
#include "constants/species.h"
#include "data/atlas_habitats.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    const u8 biomes[]={ATLAS_GRASSLAND,ATLAS_JUNGLE,ATLAS_FOREST,ATLAS_SAVANNA,ATLAS_DESERT,ATLAS_TAIGA,ATLAS_TUNDRA,ATLAS_WETLAND,ATLAS_GRASSLAND,ATLAS_GRASSLAND};
    bool8 seen[sizeof(sLandPools)/sizeof(*sLandPools)]={0};
    unsigned total=0, distinct=0;
    const u32 seeds[]={42,123};
    for(unsigned s=0;s<sizeof(seeds)/sizeof(*seeds);s++)
    for(unsigned h=0;h<10;h++)
    {
        struct AtlasCell c={.biome=biomes[h],.temperature=h==6?40:140,.moisture=140,.waterform=ATLAS_DRY,.landform=h==8?ATLAS_COAST:ATLAS_PLAIN,.elevation=h==9?210:130};
        for(s32 i=0;i<300000;i++)
        {
            struct AtlasPokemonSpawn result, alias;
            s32 x=i*107, y=-(i%10000);
            if(!AtlasPokemon_Select(x,y,seeds[s],&c,&result))continue;
            assert(AtlasPokemon_Select(x+ATLAS_WORLD_WIDTH,y,seeds[s],&c,&alias));
            assert(result.species==alias.species && result.rarity==alias.rarity);
            unsigned index=0;
            while(index<sizeof(seen) && sLandPools[index]!=result.species)index++;
            assert(index<sizeof(seen));
            seen[index]=TRUE;
            total++;
        }
    }
    for(unsigned i=0;i<sizeof(seen);i++) distinct+=seen[i];
    printf("Prospective selector: %u of %zu species; %u selections\n",distinct,sizeof(seen),total);
    assert(distinct==EXPECTED_LAND_COUNT && distinct==sizeof(seen));
}
'''
with tempfile.TemporaryDirectory() as td:
    work = Path(td)
    (work / "data").mkdir()
    (work / "data/atlas_water_habitats.h").write_text(atlas_water_habitats.render(baseline=True))
    shutil.copyfile(ROOT / "src/atlas_pokemon.c", work / "atlas_pokemon.c")
    (work / "candidate.c").write_text(source)
    common=[os.environ.get("CC","cc"),"-std=c99","-O1","-g","-Wall","-Wextra","-Werror",
            "-Wno-unused-parameter","-fsanitize=address,undefined","-fno-omit-frame-pointer",
            "-ffunction-sections","-fdata-sections","-Wl,--gc-sections","-Itests/atlas/mocks","-Iinclude",
            "-DATLAS_HABITAT_LEGACY"]
    for sources, per_habitat, count, baseline_water, land, full in (
        (atlas_habitats.BASELINE88_SOURCES,None,64,True,"0xa8572938u","0x35c35f26u"),
        (atlas_habitats.BASELINE150_SOURCES,None,126,True,"0xb32b6316u","0xf8238830u"),
        (atlas_habitats.BASELINE324_SOURCES,5,176,True,"0x0a600713u","0xd52ec06du"),
        (atlas_habitats.BASELINE324_SOURCES,10,226,True,"0x8272ec66u","0xce38b7a0u"),
        (atlas_habitats.BASELINE324_SOURCES,15,276,True,"0x68c2faadu","0x35909efbu"),
        (atlas_habitats.BASELINE324_SOURCES,None,276,False,"0x68c2faadu","0xd1369cc3u"),
        (atlas_habitats.BASELINE400_SOURCES,None,352,False,"0x5421074eu","0xedb79960u"),
    ):
        print(f"Checking {count+(24 if baseline_water else 48)} species",flush=True)
        (work / "data/atlas_water_habitats.h").write_text(atlas_water_habitats.render(baseline=baseline_water, legacy=True))
        (work/"data/atlas_habitats.h").write_text(atlas_habitats.render(sources, expansion_300_per_habitat=per_habitat))
        subprocess.run(common+[f"-DEXPECTED_LAND_COUNT={count}",
                              str(work/"atlas_pokemon.c"), str(work/"candidate.c"),
                              "-o",str(work/"candidate")],cwd=ROOT,check=True)
        subprocess.run([str(work/"candidate")],cwd=ROOT,check=True)
        subprocess.run(common+[f"-DATLAS_EXPECTED_LAND_FINGERPRINT={land}",
                              f"-DATLAS_EXPECTED_FULL_FINGERPRINT={full}",
                              str(work/"atlas_pokemon.c"),"tests/atlas/test_habitat_fingerprint.c",
                              "-o",str(work/"fingerprint")],cwd=ROOT,check=True)
        subprocess.run([str(work/"fingerprint")],cwd=ROOT,check=True)
