/* Geometry and camera art are separate. Synthetic stencil checks and genuine
 * procedural mouth witnesses, with no new portal or native map writes. */
#include "../../src/atlas_stream.c"
#include "atlas_cave_art.h"
#include "atlas_cave.h"
#include "atlas_geo.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>

static u16 map[35*34],snapshot[35*34],oldInterior[35*34],newInterior[35*34];
static u16 entryBackup[SIDE*SIDE],semBackup[SIDE*SIDE];
static u8 accentBackup[sizeof(sAccent)];
static unsigned roles[4];

static void AllMasks(void)
{
    static const unsigned around[]={1,5,7,3,2,8,6,0};
    unsigned valid=0,invalid=0;
    assert(AtlasWorld_SetGeneration(35));
    for(unsigned tier=1;tier<=3;tier++)for(unsigned material=0;material<4;material++)
    for(unsigned mask=0;mask<256;mask++)
    {
        u16 cells[9],actual=0xffff;
        cells[4]=(200<<8)|(tier<<4)|(material<<2);
        for(unsigned i=0;i<8;i++)
            cells[around[i]]=(200<<8)|(((mask&(1u<<i))?tier:tier-1)<<4)|(material<<2);
        bool8 allowed=(mask&1) && !(mask&4);
        assert(AtlasCaveArt_Cliff(cells,&actual)==allowed);
        if(!allowed){invalid++;assert(actual==0xffff);continue;}
        valid++;
        unsigned first=material==2?ATLAS_ROCK_CLIFF_FIRST
            :ATLAS_NATURE_MOUNTAIN_FIRST+(material==3?47:0);
        assert(actual==first+gAtlasNatureMaskIndex[mask]);
        assert(AtlasTiles_IsCliff(actual));
        // Removing the dedicated mouth marker produces the same physically
        // blocking cliff; adding it selects only the genuine portal role.
        u16 old=AtlasTiles_Render(0x3000|ATLAS_NATURE_GRASS_FIRST,cells);
        assert(old==(0x3400|actual));
        u16 mouth=AtlasTiles_Render(0x3800|ATLAS_NATURE_GRASS_FIRST,cells);
        assert(mouth==(0x3400|ATLAS_CAVE_MOUTH));
        for(unsigned n=0;n<9;n++)for(unsigned form=1;form<=3;form++)
        {
            u16 save=cells[n];cells[n]|=form;actual=0xffff;
            assert(!AtlasCaveArt_Cliff(cells,&actual)&&actual==0xffff);
            cells[n]=save;
        }
        cells[4]|=0x80;actual=0xffff;
        assert(!AtlasCaveArt_Cliff(cells,&actual)&&actual==0xffff);
        cells[4]&=~0x80;
        cells[4]&=~0x70;assert(!AtlasCaveArt_Cliff(cells,&actual));
        cells[4]|=0x40;assert(!AtlasCaveArt_Cliff(cells,&actual));
    }
    u16 cells[9]={0},out=0xabcd;
    assert(!AtlasCaveArt_Cliff(NULL,&out)&&out==0xabcd);
    assert(!AtlasCaveArt_Cliff(cells,NULL));
    // Positive north/dry/south predicate but lower diagonal invalidates approach.
    for(unsigned i=0;i<9;i++)cells[i]=(200<<8)|0x20;
    cells[7]=(190<<8)|0x10;cells[6]=(180<<8);
    assert(!AtlasCaveArt_Cliff(cells,&out));
    cells[6]=cells[7];cells[8]=(180<<8);
    assert(!AtlasCaveArt_Cliff(cells,&out));
    printf("PASS cave art all 256 topology masks x 3 tiers x 4 materials, %u genuine cliff bases, %u non-mouth stencils; water/pass/approach refusal\n",valid,invalid);
}

static void CaveStepIntent(void)
{
    // A held north across the entry/exit must not oscillate between maps.
    bool8 latch=TRUE;
    for(unsigned i=0;i<128;i++)assert(!AtlasCave_StepIntent(&latch,TRUE,TRUE)&&latch);
    assert(!AtlasCave_StepIntent(&latch,FALSE,FALSE)&&!latch);
    assert(!AtlasCave_StepIntent(&latch,TRUE,FALSE)&&!latch);
    assert(AtlasCave_StepIntent(&latch,TRUE,TRUE)&&!latch);
    latch=TRUE;
    assert(!AtlasCave_StepIntent(&latch,FALSE,TRUE)&&!latch);
    assert(AtlasCave_StepIntent(&latch,TRUE,TRUE));
    puts("PASS released north gesture arms next step; a held north after portal arrival cannot immediately exit");
}

static void CompareInterior(void)
{
    for(u32 seed=0;seed<1024;seed++)
    {
        s32 x=(u32)(seed*2654435761u)%ATLAS_WORLD_WIDTH;
        s32 y=(s32)seed*17000-9000000;
        assert(AtlasWorld_SetGeneration(30));AtlasCave_Fill(oldInterior,seed,x,y);
        assert(AtlasWorld_SetGeneration(34));AtlasCave_Fill(newInterior,seed,x,y);
        assert(!memcmp(oldInterior,newInterior,sizeof(oldInterior)));
        assert(AtlasWorld_SetGeneration(35));AtlasCave_Fill(newInterior,seed,x,y);
        assert(!memcmp(oldInterior,newInterior,sizeof(oldInterior)));
    }
    puts("PASS 1024 existing cave anchors retain exact complete old interiors, apron, collision and ladder across gen30/34/35");
}

static void CheckActualPortal(s32 wx,s32 wy)
{
    s32 cx=AtlasTerrain_FloorDiv(wx,20),cy=AtlasTerrain_FloorDiv(wy,20);
    int x=wx-cx*20+7,y=wy-cy*20+7;
    AtlasStream_Reset();
    assert(AtlasStream_Load(map,cx,cy));
    memcpy(snapshot,map,sizeof(map));
    memcpy(entryBackup,sEntries,sizeof(sEntries));memcpy(semBackup,sSemantics,sizeof(sSemantics));
    memcpy(accentBackup,sAccent,sizeof(sAccent));
    u32 hits=gAtlasCacheHits,misses=gAtlasCacheMisses,waits=gAtlasStreamWaits;
    u8 edge=sEdge;u16 at=sAt;
    u16 mouth=0x3400|ATLAS_CAVE_MOUTH;
    assert(mouth==map[y*35+x] && mouth==AtlasTerrain_Tile(wx,wy));
    assert(!(map[(y+1)*35+x]&0xC00));
    u16 cells[9],unused,base,expected;
    for(unsigned i=0;i<9;i++)cells[i]=AtlasTiles_Describe(wx+(s32)(i%3)-1,wy+(s32)(i/3)-1,&unused);
    assert(AtlasCaveArt_Cliff(cells,&expected));
    assert(AtlasStream_CaveArt(map,x,y,&base)&&base==expected);
    roles[(cells[4]>>2)&3]++;
    assert(AtlasRules_Placement(mouth)==ATLAS_PORTAL);
    assert(AtlasRules_Placement(base)==ATLAS_CONTOUR && AtlasTiles_IsCliff(base));
    assert(!AtlasStream_CaveArt(NULL,x,y,&unused));
    assert(!AtlasStream_CaveArt(map+1,x,y,&unused));
    assert(!AtlasStream_CaveArt(map,INT_MAX,INT_MIN,&unused));
    assert(!AtlasStream_CaveArt(map,x,y,NULL));
    assert(!AtlasStream_CaveArt(map,x,y+1,&unused));
    map[y*35+x]^=0x400;
    assert(!AtlasStream_CaveArt(map,x,y,&unused));
    map[y*35+x]^=0x400;
    s32 index=Index(sMapX+x,sMapY+y);
    sEntries[index]&=~READY;
    assert(!AtlasStream_CaveArt(map,x,y,&unused));
    sEntries[index]=entryBackup[index];
    index=Index(sMapX+x,sMapY+y-1);
    sEntries[index]&=~SAMPLED;
    assert(!AtlasStream_CaveArt(map,x,y,&unused));
    sEntries[index]=entryBackup[index];
    assert(AtlasStream_CaveArt(map,x,y,&base)&&base==expected);
    assert(!memcmp(snapshot,map,sizeof(map)) && !memcmp(entryBackup,sEntries,sizeof(sEntries))
        && !memcmp(semBackup,sSemantics,sizeof(sSemantics)) && !memcmp(accentBackup,sAccent,sizeof(sAccent)));
    assert(hits==gAtlasCacheHits && misses==gAtlasCacheMisses && waits==gAtlasStreamWaits && edge==sEdge && at==sAt);
    AtlasStream_Reset();assert(!AtlasStream_CaveArt(map,x,y,&base));
}

static void ActualMouths(void)
{
    unsigned receipts=0;
    // One old and one new world interpretation, actual stock geography
    // search, no scene fixtures or relocated portals.
    for(unsigned gen=34;gen<=35;gen++)
    {
        assert(AtlasWorld_SetGeneration(gen));
        assert(AtlasPlan_Begin(2928217779u));while(!AtlasPlan_Step(256)){}
        for(unsigned visit=0;visit<12;visit++)
        {
            AtlasGeo_Begin(ATLAS_GEO_CAVE);
            unsigned steps=0;while(!AtlasGeo_Step()){assert(++steps<ATLAS_GEO_SEARCH_STEPS);}
            if(gAtlasGeoStatus!=1)continue;
            CheckActualPortal(gAtlasGeoResult.x,gAtlasGeoResult.y-2);receipts++;
        }
    }
    assert(receipts>=12 && roles[0] && roles[2]);
    printf("PASS %u genuine old/new-world mouth bases, ready-ring no writes, dry approach, stale/pending refusal: grass=%u sand=%u rock=%u snow=%u\n",receipts,roles[0],roles[1],roles[2],roles[3]);
}

int main(void)
{
    AllMasks();CaveStepIntent();CompareInterior();ActualMouths();
}
