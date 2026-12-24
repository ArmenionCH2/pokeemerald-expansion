#include "global.h"
#include "atlas_transport_terrain.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_cave.h"
#include "atlas_climb.h"
#include "atlas_swim.h"
#include "atlas_ford.h"
#include "atlas_tile_rules.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>

static u16 map[35*34],copy[35*34];
static bool8 DuneRole(u16 entry,u16 semantic)
{
    unsigned tier=(semantic>>4)&7,id=entry&1023;
    return (tier==4 || tier==5) && (semantic&15)==4
        && (entry&0xFC00)==PACK_ELEVATION(3)
        && ((id>=435 && id<=481) || (id>=892 && id<=895));
}

static void CheckDuneGrades(void)
{
    const u16 ridge=PACK_ELEVATION(3)|ATLAS_DUNE_EDGE_FIRST;
    const u16 sand=PACK_ELEVATION(3)|ATLAS_NATURE_SAND_FIRST;
    const u16 trough=(142<<8)|0x44,crest=(143<<8)|0x54;
    // Legacy behavior was quantized on regular sand floors; ridge faces
    // were unclassified. Keep exactly that for saved worlds.
    assert(AtlasWorld_SetGeneration(35));
    assert(!AtlasClimb_Grade(sand,ridge,trough,crest,0));
    assert(!AtlasClimb_GradeKnown(sand,ridge,trough,crest,0));
    assert(!AtlasClimb_Grade(sand,sand,trough,crest,0));
    assert(AtlasWorld_SetGeneration(36));
    unsigned cases=0;
    for (unsigned id=0;id<1024;id++)
        for (unsigned tier=0;tier<8;tier++)
            for (unsigned format=0;format<3;format++)
            {
                u16 entry=id|(format==0?PACK_ELEVATION(3):
                              format==1?PACK_ELEVATION(3)|PACK_COLLISION(1):PACK_ELEVATION(1));
                for (unsigned material=0;material<4;material++)
                    for (unsigned water=0;water<4;water++)
                        for (int delta=-1;delta<=1;delta++)
                        {
                            u16 next=((143+delta)<<8)|(tier<<4)|(material<<2)|water;
                            bool8 known=DuneRole(entry,next);
                            s8 grade=AtlasClimb_Grade(ridge,entry,crest,next,0);
                            assert(grade==(known?delta:0));
                            assert(AtlasClimb_Grade(entry,ridge,next,crest,0)==-grade);
                            assert(AtlasClimb_Grade(ridge,entry,crest,next,1)==grade);
                            assert(AtlasClimb_GradeKnown(ridge,entry,crest,next,grade)==known);
                            cases++;
                        }
            }
    // Art tier is not the floor height: arbitrary cross-tier ordering
    // never overrides the native semantic height, including exact equality.
    assert(AtlasClimb_Grade(sand,ridge,trough,crest-256,0)==0);
    assert(AtlasClimb_Grade(sand,ridge,trough,crest-512,0)==-1);
    assert(AtlasClimb_Grade(sand,ridge,trough,crest,0)==1);

    // Every generated mixed pair-notch and cardinal ground-border role
    // keeps underlying ordinary slope arithmetic and its own material.
    const u16 grass=PACK_ELEVATION(3)|ATLAS_NATURE_GRASS_FIRST;
    const unsigned pairFirst[]={ATLAS_ROCK_SAND_EDGE_FIRST,ATLAS_ROCK_SNOW_EDGE_FIRST,ATLAS_SNOW_SAND_EDGE_FIRST};
    for(unsigned pair=0;pair<3;pair++)
        for(unsigned i=0;i<ATLAS_GROUND_NOTCH_COUNT+15;i++)
        {
            unsigned owner=pair==2?3:2;
            unsigned id=i<ATLAS_GROUND_NOTCH_COUNT
                ?gAtlasPairNotch[pair*ATLAS_GROUND_NOTCH_COUNT+i]
                :pairFirst[pair]+i-ATLAS_GROUND_NOTCH_COUNT;
            u16 border=PACK_ELEVATION(3)|id,a=(143<<8),b=(144<<8)|(owner<<2);
            assert(AtlasClimb_Grade(grass,border,a,b,0)==1);
            assert(AtlasClimb_Grade(border,grass,b,a,0)==-1);
            assert(AtlasClimb_GradeKnown(grass,border,a,b,1));
            assert(!AtlasClimb_GradeKnown(grass,border|PACK_COLLISION(1),a,b,0));
            assert(!AtlasClimb_GradeKnown(grass,border,a,b^4,0));
            assert(!AtlasClimb_GradeKnown(grass,border,a,b|0x60,0));
        }
    // A cliff, cave, special terrace or vegetation is never promoted
    // into the newly recognized ordinary floor-border domain.
    for(unsigned id=0;id<1024;id++)
        for(unsigned material=0;material<4;material++)
        {
            u16 tile=PACK_ELEVATION(3)|id,sem=(144<<8)|(material<<2);
            if(AtlasTiles_IsCliff(id) || AtlasRules_Placement(tile)==ATLAS_CAVE_ONLY
                || AtlasRules_Placement(tile)==ATLAS_WATER_SURFACE
                || AtlasRules_Placement(tile)==ATLAS_PORTAL
                || AtlasRules_Placement(tile)==ATLAS_CROWN
                || AtlasRules_Placement(tile)==ATLAS_REED)
                assert(!AtlasClimb_GradeKnown(grass,tile,(143<<8),sem,0));
        }
    // A terrace still needs the preexisting explicit pass/ramp contract.
    u16 rock=PACK_ELEVATION(3)|ATLAS_ROCK_FLOOR_FIRST;
    assert(!AtlasClimb_GradeKnown(grass,rock,143<<8,(145<<8)|0x28,0));
    assert(AtlasClimb_Grade(grass,rock,143<<8,(145<<8)|0xA8,0)==1);
    assert(AtlasWorld_SetGeneration(35));
    assert(!AtlasClimb_Grade(grass,rock,143<<8,(144<<8)|8,0));
    assert(!AtlasClimb_GradeKnown(grass,rock,143<<8,(144<<8)|8,0));
    assert(AtlasWorld_SetGeneration(36));

    assert(AtlasPlan_Begin(2928217779u));
    while(!AtlasPlan_Step(256)) {}
    int rise=0,fall=0,level=0,crossTier=0,edge=0,rejected=0;
    const s32 wx=8766086,wy=-2341302; // surveyed real dunes site #23
    assert(AtlasStream_Load(map,AtlasTerrain_FloorDiv(wx,20),AtlasTerrain_FloorDiv(wy,20)));
    for(s32 y=7;y<27;y++) for(s32 x=7;x<27;x++)
        for(unsigned axis=0;axis<2;axis++)
        {
            s32 nx=x+(axis==0),ny=y+(axis==1);
            u16 a,b,from,to;
            assert(AtlasStream_ReadLocalSemantics(map,x,y,&from,&a));
            assert(AtlasStream_ReadLocalSemantics(map,nx,ny,&to,&b));
            if(!AtlasClimb_DuneTier(a) && !AtlasClimb_DuneTier(b)) continue;
            struct AtlasTransportReadout forward,reverse;
            assert(AtlasTransportTerrain_Sample(map,FALSE,x,y,nx,ny,&forward));
            assert(AtlasTransportTerrain_Sample(map,FALSE,nx,ny,x,y,&reverse));
            s8 grade=AtlasStream_Grade(map,x,y,nx,ny);
            assert(grade==-AtlasStream_Grade(map,nx,ny,x,y));
            if(!DuneRole(from,a) || !DuneRole(to,b))
            {
                rejected++;
                assert(!grade && !(forward.flags&ATLAS_TRANSPORT_READ_GRADE_KNOWN)
                    && !(reverse.flags&ATLAS_TRANSPORT_READ_GRADE_KNOWN));
                continue;
            }
            s8 expected=(b>>8)>(a>>8)?1:(b>>8)<(a>>8)?-1:0;
            assert(grade==expected);
            assert(forward.flags&ATLAS_TRANSPORT_READ_GRADE_KNOWN);
            assert(reverse.flags&ATLAS_TRANSPORT_READ_GRADE_KNOWN);
            assert(forward.grade==grade && reverse.grade==-grade);
            rise+=grade>0 || reverse.grade>0;
            fall+=grade<0 || reverse.grade<0;
            level+=!grade;
            crossTier+=!!((a^b)&0x70);
            edge+=((from&1023)>=435 && (from&1023)<=481)
                || ((to&1023)>=435 && (to&1023)<=481);
        }
    fprintf(stderr,"Generation36 native dune readout: %u exhaustive synthetic cases; actual site %d rises, %d falls, %d level, %d trough/crest contacts, %d ridge-art contacts, %d unsupported.\n",cases,rise,fall,level,crossTier,edge,rejected);
    assert(rise && fall && level && crossTier && edge);
    AtlasStream_Reset();

    // Revisit the surveyed rock/sand margin with the actual generation36
    // material selector, ready ring, native entries and transport readout.
    assert(AtlasPlan_Begin(1704718496u));
    while(!AtlasPlan_Step(256)) {}
    int contacts=0,grades=0;
    assert(AtlasStream_Load(map,AtlasTerrain_FloorDiv(34230729,20),AtlasTerrain_FloorDiv(641458,20)));
    for(s32 y=7;y<27;y++) for(s32 x=7;x<27;x++)
        for(unsigned axis=0;axis<2;axis++)
        {
            s32 nx=x+(axis==0),ny=y+(axis==1);
            u16 a,b,from,to;
            assert(AtlasStream_ReadLocalSemantics(map,x,y,&from,&a));
            assert(AtlasStream_ReadLocalSemantics(map,nx,ny,&to,&b));
            if(!((a^b)&12) || !AtlasClimb_OrdinaryCell(from,a)
                || !AtlasClimb_OrdinaryCell(to,b)) continue;
            s8 grade=AtlasStream_Grade(map,x,y,nx,ny);
            assert(grade==-AtlasStream_Grade(map,nx,ny,x,y));
            struct AtlasTransportReadout read;
            assert(AtlasTransportTerrain_Sample(map,FALSE,x,y,nx,ny,&read));
            assert(read.grade==grade);
            if(!((a^b)&0x70))
            {
                assert(read.flags&ATLAS_TRANSPORT_READ_GRADE_KNOWN);
                assert(grade==((b>>10)>(a>>10)?1:(b>>10)<(a>>10)?-1:0));
            }
            if(grade) grades++;
            contacts++;
        }
    printf("Generation36 rock/sand margin: %d verified cross-material contacts, %d graded.\n",contacts,grades);
    assert(contacts);
    AtlasStream_Reset();
}

int main(void)
{
    CheckDuneGrades();
    assert(AtlasWorld_SetGeneration(34));
    assert(AtlasPlan_Begin(4138067915u));
    while (!AtlasPlan_Step(256)) {}
    s32 x,y;
    assert(AtlasTerrain_FindNewGameSpawn(&x,&y));
    s32 cx=AtlasTerrain_FloorDiv(x,20),cy=AtlasTerrain_FloorDiv(y,20);
    assert(AtlasStream_Load(map,cx,cy));
    memcpy(copy,map,sizeof(map));
    struct AtlasTransportReadout r;
    int dry=0,swim=0,known=0,unknown=0,level=0,corridor=0;
    for(int py=7;py<27;py++) for(int px=7;px<27;px++)
    {
        assert(AtlasTransportTerrain_Sample(map,FALSE,px-1,py,px,py,&r));
        assert(r.entry==map[py*35+px]);
        assert(r.flags&ATLAS_TRANSPORT_READ_VALID);
        assert(!!(r.flags&ATLAS_TRANSPORT_READ_BLOCKED)==!!(r.entry&0xC00));
        if(r.flags&ATLAS_TRANSPORT_READ_SWIM)
        {
            swim++;
            assert(r.flags&ATLAS_TRANSPORT_READ_DEPTH_KNOWN);
            assert(!(r.flags&ATLAS_TRANSPORT_READ_FLOOR_KNOWN));
            assert(r.depthMeters==AtlasStream_Depth(map,px,py));
            assert(!!(r.flags&ATLAS_TRANSPORT_READ_FORD)==AtlasStream_Ford(map,px,py,NULL));
        }
        if(r.flags&ATLAS_TRANSPORT_READ_DRY)
        {
            dry++;
            assert(r.flags&ATLAS_TRANSPORT_READ_FLOOR_KNOWN);
            assert(!(r.flags&ATLAS_TRANSPORT_READ_BLOCKED));
            if(r.flags&ATLAS_TRANSPORT_READ_GRADE_KNOWN)
            {
                known++;
                assert(r.grade==AtlasStream_Grade(map,px-1,py,px,py));
            }
            else unknown++;
            if(r.flags&ATLAS_TRANSPORT_READ_LEVEL_MODEL) level++;
            if(r.flags&ATLAS_TRANSPORT_READ_CORRIDOR_KNOWN)
            {
                u16 north,northSem,south,southSem;
                assert(AtlasStream_ReadLocalSemantics(map,px,py-1,&north,&northSem));
                assert(AtlasStream_ReadLocalSemantics(map,px,py+1,&south,&southSem));
                assert(r.corridorWidth==1+(!(north&0xC00) && !(northSem&3))+(!(south&0xC00) && !(southSem&3)));
                corridor++;
            }
        }
    }
    assert(dry && known && unknown && level && corridor);
    assert(!memcmp(map,copy,sizeof(map)));
    assert(!AtlasTransportTerrain_Sample(copy,FALSE,10,10,11,10,&r));
    assert(!r.flags);
    u16 backup=map[10*35+11];
    map[10*35+11]^=0x400;
    assert(!AtlasTransportTerrain_Sample(map,FALSE,10,10,11,10,&r));
    map[10*35+11]=backup;
    assert(!AtlasTransportTerrain_Sample(map,FALSE,0,0,INT_MAX,INT_MIN,&r));
    assert(AtlasTransportTerrain_Sample(map,FALSE,10,10,10,10,&r));
    assert(!(r.flags&ATLAS_TRANSPORT_READ_GRADE_KNOWN));
    assert(AtlasTransportTerrain_Sample(map,FALSE,INT_MAX,INT_MIN,10,10,&r));
    assert(!(r.flags&ATLAS_TRANSPORT_READ_GRADE_KNOWN));
    assert(!AtlasTransportTerrain_Sample(map,FALSE,10,10,10,10,NULL));
    AtlasStream_Reset();
    assert(!AtlasTransportTerrain_Sample(map,FALSE,10,10,10,10,&r));
    assert(AtlasPlan_Begin(3833228140u));
    while (!AtlasPlan_Step(256)) {}
    assert(AtlasStream_Load(map,AtlasTerrain_FloorDiv(6731316,20),AtlasTerrain_FloorDiv(260424,20)));
    for(int py=7;py<27;py++) for(int px=7;px<27;px++)
    {
        assert(AtlasTransportTerrain_Sample(map,FALSE,px-1,py,px,py,&r));
        if(!AtlasStream_Swimmable(map,px,py)) continue;
        swim++;
        assert(r.flags&ATLAS_TRANSPORT_READ_SWIM);
        assert(r.flags&ATLAS_TRANSPORT_READ_DEPTH_KNOWN);
        assert(!(r.flags&ATLAS_TRANSPORT_READ_FLOOR_KNOWN));
        assert(r.depthMeters==AtlasStream_Depth(map,px,py));
    }
    assert(swim);
    // A real rugged ascent witness from the existing generation-34 tests.
    assert(AtlasPlan_Begin(0));
    while (!AtlasPlan_Step(256)) {}
    assert(AtlasStream_Load(map,AtlasTerrain_FloorDiv(32978489,20),AtlasTerrain_FloorDiv(3617412,20)));
    int climbs=0,faces=0;
    for(int py=7;py<27;py++) for(int px=7;px<27;px++)
    {
        assert(AtlasTransportTerrain_Sample(map,FALSE,px-1,py,px,py,&r));
        if(AtlasTiles_IsCliff(r.entry&1023))
        {
            faces++;
            assert(r.flags&ATLAS_TRANSPORT_READ_BLOCKED);
            assert(!(r.flags&ATLAS_TRANSPORT_READ_DRY));
        }
        s8 grade=AtlasStream_Grade(map,px-1,py,px,py);
        if(!grade) continue;
        climbs++;
        assert(r.flags&ATLAS_TRANSPORT_READ_GRADE_KNOWN);
        assert(r.grade==grade);
        assert(!(r.flags&ATLAS_TRANSPORT_READ_LEVEL_MODEL));
        assert(AtlasTransportTerrain_Sample(map,FALSE,px,py,px-1,py,&r));
        assert((r.flags&ATLAS_TRANSPORT_READ_GRADE_KNOWN) && r.grade==-grade);
    }
    assert(climbs && faces);
    // Ring apron outside valid pole latitude is not a physical destination.
    assert(AtlasStream_Load(map,0,-ATLAS_WORLD_HALF_HEIGHT/20));
    assert(!AtlasTransportTerrain_Sample(map,FALSE,8,7,8,6,&r));
    AtlasStream_Reset();
    struct AtlasCave cave;
    AtlasCave_Generate(&cave,42,x,y);
    AtlasCave_Fill(map,42,x,y);
    int open=0,blocked=0,narrow=0,wide=0;
    for(int py=0;py<20;py++) for(int px=0;px<20;px++)
    {
        assert(AtlasTransportTerrain_Sample(map,TRUE,px+6,py+7,px+7,py+7,&r));
        bool8 walk=AtlasCave_Open(&cave,px,py);
        assert(!!(r.flags&ATLAS_TRANSPORT_READ_DRY)==!!walk);
        assert(r.flags&ATLAS_TRANSPORT_READ_CAVE);
        assert(!(r.flags&(ATLAS_TRANSPORT_READ_DEPTH_KNOWN|ATLAS_TRANSPORT_READ_FLOOR_KNOWN|ATLAS_TRANSPORT_READ_GRADE_KNOWN)));
        if(walk)
        {
            open++;
            if(AtlasCave_Open(&cave,px-1,py))
            {
                assert(r.flags&ATLAS_TRANSPORT_READ_CORRIDOR_KNOWN);
                assert(r.corridorWidth==1+!!AtlasCave_Open(&cave,px,py-1)+!!AtlasCave_Open(&cave,px,py+1));
                narrow+=r.corridorWidth==1;
                wide+=r.corridorWidth==3;
            }
        }
        else {blocked++;assert(r.flags&ATLAS_TRANSPORT_READ_BLOCKED);}
    }
    assert(open && blocked && narrow && wide);
    assert(!AtlasTransportTerrain_Sample(map,TRUE,0,0,35,0,&r));
    map[10*35+11]=0x3401;
    assert(!AtlasTransportTerrain_Sample(map,TRUE,10,10,11,10,&r));
    printf("Native terrain readout: %d dry, %d swim, %d known/%d unknown grade; %d equal model floor/%d corridors; %d reversible grades, %d cliffs; cave %d open, %d blocked, %d narrow/%d wide.\n",dry,swim,known,unknown,level,corridor,climbs,faces,open,blocked,narrow,wide);
}
