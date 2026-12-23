#!/usr/bin/env python3
"""Compile prospective land pools in a temporary directory, never enable them."""
import csv
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "dev_scripts"))
import atlas_habitats
from atlas_candidate_audit import audit

candidate = ROOT / "data/atlas/habitat_expansion_150.csv"
with candidate.open() as f:
    records = audit(list(csv.DictReader(f)))
assert len(records) == 62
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
    for(unsigned h=0;h<10;h++)
    {
        struct AtlasCell c={.biome=biomes[h],.temperature=h==6?40:140,.moisture=140,.waterform=ATLAS_DRY,.landform=h==8?ATLAS_COAST:ATLAS_PLAIN,.elevation=h==9?210:130};
        for(s32 i=0;i<300000;i++)
        {
            struct AtlasPokemonSpawn result, alias;
            s32 x=i*107, y=-(i%10000);
            if(!AtlasPokemon_Select(x,y,42,&c,&result))continue;
            assert(AtlasPokemon_Select(x+ATLAS_WORLD_WIDTH,y,42,&c,&alias));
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
    assert(distinct==126 && distinct==sizeof(seen));
}
'''
with tempfile.TemporaryDirectory() as td:
    work = Path(td)
    (work / "data").mkdir()
    (work / "data/atlas_habitats.h").write_text(atlas_habitats.render((atlas_habitats.SOURCE, candidate)))
    shutil.copyfile(ROOT / "src/atlas_pokemon.c", work / "atlas_pokemon.c")
    (work / "candidate.c").write_text(source)
    subprocess.run([os.environ.get("CC", "cc"), "-std=c99", "-O1", "-g", "-Wall", "-Wextra", "-Werror",
                    "-Wno-unused-parameter", "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
                    "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections",
                    "-Itests/atlas/mocks", "-Iinclude", str(work/"atlas_pokemon.c"), str(work/"candidate.c"),
                    "-o", str(work/"candidate")], cwd=ROOT, check=True)
    subprocess.run([str(work/"candidate")], cwd=ROOT, check=True)

    common=[os.environ.get("CC","cc"),"-std=c99","-O1","-g","-Wall","-Wextra","-Werror",
            "-Wno-unused-parameter","-fsanitize=address,undefined","-fno-omit-frame-pointer",
            "-ffunction-sections","-fdata-sections","-Wl,--gc-sections","-Itests/atlas/mocks","-Iinclude"]
    for sources,land,full in (
        ((atlas_habitats.SOURCE,candidate),"0xb32b6316u","0xf8238830u"),
        ((atlas_habitats.SOURCE,),"0xa8572938u","0x35c35f26u"),
    ):
        (work/"data/atlas_habitats.h").write_text(atlas_habitats.render(sources))
        subprocess.run(common+[f"-DATLAS_EXPECTED_LAND_FINGERPRINT={land}",
                              f"-DATLAS_EXPECTED_FULL_FINGERPRINT={full}",
                              str(work/"atlas_pokemon.c"),"tests/atlas/test_habitat_fingerprint.c",
                              "-o",str(work/"fingerprint")],cwd=ROOT,check=True)
        subprocess.run([str(work/"fingerprint")],cwd=ROOT,check=True)
