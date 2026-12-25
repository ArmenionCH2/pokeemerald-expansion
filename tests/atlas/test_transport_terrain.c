#include "global.h"
#include "atlas_transport_terrain.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_cave.h"
#include "atlas_climb.h"
#include "atlas_swim.h"
#include "atlas_ford.h"
#include "atlas_tile_rules.h"
#include "atlas_geo.h"
#include "atlas_hydraulic.h"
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

struct WetCounts {unsigned verified,narrow,wide,shallow,deep,dryBlocked,fordBlocked,hydraulicBlocked,stale;};

static u16 MinDepth(u16 a,u16 b){return a<b?a:b;}

static void CheckWetWindow(s32 wx,s32 wy,struct WetCounts *counts)
{
    AtlasStream_Reset();
    assert(AtlasStream_Load(map,AtlasTerrain_FloorDiv(wx,20),AtlasTerrain_FloorDiv(wy,20)));
    memcpy(copy,map,sizeof(map));
    unsigned hits=gAtlasCacheHits,misses=gAtlasCacheMisses,waits=gAtlasStreamWaits;
    bool8 staleTest=FALSE;
    for (s32 y=2;y<31;y++) for(s32 x=2;x<32;x++) for(unsigned axis=0;axis<2;axis++)
    {
        s32 nx=x+(axis==0),ny=y+(axis==1);
        s32 dx=ny-y,dy=x-nx;
        struct AtlasTransportReadout f,r;
        assert(AtlasTransportTerrain_Sample(map,FALSE,x,y,nx,ny,&f));
        assert(AtlasTransportTerrain_Sample(map,FALSE,nx,ny,x,y,&r));
        u16 a=AtlasStream_Depth(map,x,y),b=AtlasStream_Depth(map,nx,ny);
        assert(!!(f.flags&ATLAS_TRANSPORT_READ_WATER_EDGE_KNOWN)==!!(a&&b));
        assert(!!(r.flags&ATLAS_TRANSPORT_READ_WATER_EDGE_KNOWN)==!!(a&&b));
        assert(!!(f.flags&ATLAS_TRANSPORT_READ_BLOCKED)==!!(map[ny*35+nx]&0xC00));
        if(a&&b)
        {
            counts->verified++;
            assert(a==r.depthMeters && b==f.depthMeters);
            assert(a==f.sourceDepthMeters && b==r.sourceDepthMeters);
            u16 left=MinDepth(AtlasStream_Depth(map,x-dx,y-dy),AtlasStream_Depth(map,nx-dx,ny-dy));
            u16 right=MinDepth(AtlasStream_Depth(map,x+dx,y+dy),AtlasStream_Depth(map,nx+dx,ny+dy));
            assert(f.leftDepthMeters==left && f.rightDepthMeters==right);
            assert(r.leftDepthMeters==right && r.rightDepthMeters==left);
            counts->narrow+=(!left || !right);
            counts->wide+=(left>=2 && right>=2);
            counts->shallow+=(a==1 || b==1);
            counts->deep+=(a>=3 && b>=3);
            if (!staleTest)
            {
                // Wrong map binding, same-coordinate/diagonal or missing
                // source and side evidence must never grant a water edge.
                assert(!AtlasTransportTerrain_Sample(copy,FALSE,x,y,nx,ny,&f));
                assert(!f.flags);
                assert(AtlasTransportTerrain_Sample(map,FALSE,nx,ny,nx,ny,&f));
                assert(!(f.flags&ATLAS_TRANSPORT_READ_WATER_EDGE_KNOWN));
                assert(AtlasTransportTerrain_Sample(map,FALSE,x-dx,y-dy,nx,ny,&f));
                assert(!(f.flags&ATLAS_TRANSPORT_READ_WATER_EDGE_KNOWN));
                const s32 sx[]={x,x-dx,nx-dx,x+dx,nx+dx};
                const s32 sy[]={y,y-dy,ny-dy,y+dy,ny+dy};
                for(unsigned i=0;i<5;i++)
                {
                    unsigned off=35*sy[i]+sx[i];
                    u16 saved=map[off];
                    map[off]^=0x400;
                    assert(AtlasTransportTerrain_Sample(map,FALSE,x,y,nx,ny,&f));
                    assert(!(f.flags&ATLAS_TRANSPORT_READ_WATER_EDGE_KNOWN));
                    assert(!f.sourceDepthMeters && !f.leftDepthMeters && !f.rightDepthMeters);
                    map[off]=saved;
                    counts->stale++;
                }
                staleTest=TRUE;
            }
        }
        else
        {
            assert(!f.sourceDepthMeters && !f.leftDepthMeters && !f.rightDepthMeters);
            assert(!r.sourceDepthMeters && !r.leftDepthMeters && !r.rightDepthMeters);
            if(a || b)
            {
                s32 tx=a?nx:x,ty=a?ny:y;
                u16 e,sem;
                assert(AtlasStream_ReadLocalSemantics(map,tx,ty,&e,&sem));
                if(!(sem&3))counts->dryBlocked++;
                if(AtlasStream_Ford(map,tx,ty,NULL))counts->fordBlocked++;
                if(AtlasHydraulic_Hazard(sem))counts->hydraulicBlocked++;
            }
        }
    }
    assert(!memcmp(copy,map,sizeof(map)));
    assert(hits==gAtlasCacheHits && misses==gAtlasCacheMisses && waits==gAtlasStreamWaits);
}

static unsigned sDiveEdges,sDiveNarrow,sDiveSolid,sDiveDeep;
static void CheckDiveWindow(s32 wx,s32 wy)
{
    AtlasStream_Reset();
    assert(AtlasStream_Load(map,AtlasTerrain_FloorDiv(wx,20),AtlasTerrain_FloorDiv(wy,20)));
    memcpy(copy,map,sizeof(map));
    unsigned hits=gAtlasCacheHits,misses=gAtlasCacheMisses,waits=gAtlasStreamWaits;
    bool8 stale=FALSE;
    for(s32 y=2;y<31;y++) for(s32 x=2;x<32;x++) for(unsigned axis=0;axis<2;axis++)
    {
        s32 nx=x+(axis==0),ny=y+(axis==1),dx=ny-y,dy=x-nx;
        struct AtlasTransportReadout f,r;
        bool8 valid=AtlasStream_SubmergedPassable(map,x,y)&&AtlasStream_SubmergedPassable(map,nx,ny);
        assert(AtlasTransportTerrain_SampleDive(map,x,y,nx,ny,&f)==valid);
        assert(AtlasTransportTerrain_SampleDive(map,nx,ny,x,y,&r)==valid);
        if (!valid)
        {
            assert(!f.flags && !r.flags);
            sDiveSolid+=AtlasStream_BedSolid(map,x,y)||AtlasStream_BedSolid(map,nx,ny);
            continue;
        }
        sDiveEdges++;
        assert((f.flags&ATLAS_TRANSPORT_READ_DIVE_EDGE_KNOWN) && !(f.flags&ATLAS_TRANSPORT_READ_WATER_EDGE_KNOWN));
        assert(f.depthMeters==AtlasStream_Depth(map,nx,ny) && f.sourceDepthMeters==AtlasStream_Depth(map,x,y));
        assert(f.depthMeters==r.sourceDepthMeters && f.sourceDepthMeters==r.depthMeters);
        assert(!!(f.flags&ATLAS_TRANSPORT_READ_BLOCKED)==!!(map[ny*35+nx]&0xC00));
        for(int side=-1;side<=1;side+=2)
        {
            s32 ax=x+side*dx,ay=y+side*dy,bx=nx+side*dx,by=ny+side*dy;
            u16 a=AtlasStream_SubmergedPassable(map,ax,ay)?AtlasStream_Depth(map,ax,ay):0;
            u16 b=AtlasStream_SubmergedPassable(map,bx,by)?AtlasStream_Depth(map,bx,by):0;
            u16 low=a<b?a:b,high=low?(a>b?a:b):0;
            assert((side<0?f.leftDepthMeters:f.rightDepthMeters)==low);
            assert((side<0?f.leftMaxDepthMeters:f.rightMaxDepthMeters)==high);
            assert((side<0?r.rightDepthMeters:r.leftDepthMeters)==low);
            assert((side<0?r.rightMaxDepthMeters:r.leftMaxDepthMeters)==high);
            sDiveNarrow+=!low;
        }
        sDiveDeep+=f.depthMeters>60 || f.sourceDepthMeters>60;
        if (!stale)
        {
            assert(!AtlasTransportTerrain_SampleDive(copy,x,y,nx,ny,&f));
            assert(!AtlasTransportTerrain_SampleDive(map,x,y,x,y,&f));
            u16 saved=map[(y-dy)*35+x-dx];
            map[(y-dy)*35+x-dx]^=0x400;
            assert(!AtlasTransportTerrain_SampleDive(map,x,y,nx,ny,&f));
            assert(!f.flags);
            map[(y-dy)*35+x-dx]=saved;
            stale=TRUE;
        }
    }
    assert(!memcmp(map,copy,sizeof(map)));
    assert(gAtlasCacheHits==hits && gAtlasCacheMisses==misses && gAtlasStreamWaits==waits);
}

struct SkyCounts {unsigned legal,refused,wet,blocked,tree,cliff,pads,narrow,raised,portal,stale;};
static struct SkyCounts sSky;

static void CheckSkyGrid(void)
{
    memcpy(copy,map,sizeof(map));
    unsigned hits=gAtlasCacheHits,misses=gAtlasCacheMisses,waits=gAtlasStreamWaits;
    bool8 testedStale=FALSE;
    // Reconstruct the six physical tile receipts without calling the
    // adapter. Every accepted edge must allow its exact reverse, including
    // over water, trees and cliffs. No map or stream mutation occurs.
    for(s32 y=2;y<31;y++)for(s32 x=2;x<32;x++)for(unsigned axis=0;axis<2;axis++)
    {
        s32 nx=x+(axis==0),ny=y+(axis==1),dx=ny-y,dy=x-nx;
        s32 xx[]={x,nx,x-dx,nx-dx,x+dx,nx+dx};
        s32 yy[]={y,ny,y-dy,ny-dy,y+dy,ny+dy};
        u16 native[6],sem[6];
        unsigned roles[6];
        bool8 air[6],pad[6];
        for(unsigned i=0;i<6;i++)
        {
            assert(AtlasStream_ReadLocalSemantics(map,xx[i],yy[i],&native[i],&sem[i]));
            roles[i]=AtlasRules_Placement(native[i]);
            air[i]=(native[i]&0xF000)==PACK_ELEVATION(3)
                && roles[i]!=ATLAS_UNASSIGNED && roles[i]!=ATLAS_PORTAL && roles[i]!=ATLAS_CAVE_ONLY;
            pad[i]=air[i] && !(native[i]&0xC00) && !(sem[i]&3)
                && roles[i]!=ATLAS_WATER_SURFACE && roles[i]!=ATLAS_CROWN
                && roles[i]!=ATLAS_BOULDER && !AtlasTiles_IsCliff(native[i]&1023);
        }
        struct AtlasTransportReadout f,r;
        bool8 valid=air[0]&&air[1];
        assert(AtlasTransportTerrain_SampleSky(map,x,y,nx,ny,&f)==valid);
        assert(AtlasTransportTerrain_SampleSky(map,nx,ny,x,y,&r)==valid);
        if(!valid)
        {
            sSky.refused++;
            sSky.portal+=roles[0]==ATLAS_PORTAL || roles[1]==ATLAS_PORTAL;
            assert(!f.flags&&!r.flags);
            continue;
        }
        sSky.legal++;
        unsigned width=1+(air[2]&&air[3])+(air[4]&&air[5]);
        assert(f.corridorWidth==width && r.corridorWidth==width);
        assert((f.flags&ATLAS_TRANSPORT_READ_AIR_EDGE_KNOWN)&&(r.flags&ATLAS_TRANSPORT_READ_AIR_EDGE_KNOWN));
        assert(f.entry==native[1]&&r.entry==native[0]);
        assert(!!(f.flags&ATLAS_TRANSPORT_READ_BLOCKED)==!!(native[1]&0xC00));
        assert(!!(r.flags&ATLAS_TRANSPORT_READ_BLOCKED)==!!(native[0]&0xC00));
        assert(!!(f.flags&ATLAS_TRANSPORT_READ_DRY)==pad[1]);
        assert(!!(r.flags&ATLAS_TRANSPORT_READ_DRY)==pad[0]);
        unsigned padWidth=0;
        if(pad[0]&&pad[1]&&!((sem[0]^sem[1])&0xFF70))
        {
            padWidth=1;
            for(unsigned i=2;i<6;i+=2)
                if(pad[i]&&pad[i+1]&&!((sem[i]^sem[0])&0xFF70)&&!((sem[i+1]^sem[0])&0xFF70))
                    padWidth++;
            sSky.pads++;
            sSky.narrow+=padWidth<width;
        }
        else sSky.raised+=pad[0]&&pad[1]&&((sem[0]^sem[1])&0xFF70);
        assert(f.skyPadWidth==padWidth && r.skyPadWidth==padWidth);
        assert(!!(f.flags&ATLAS_TRANSPORT_READ_SKY_PAD_KNOWN)==!!padWidth);
        assert(!!(r.flags&ATLAS_TRANSPORT_READ_SKY_PAD_KNOWN)==!!padWidth);
        sSky.wet+=(sem[0]&3)||(sem[1]&3);
        sSky.blocked+=(native[0]&0xC00)||(native[1]&0xC00);
        sSky.tree+=roles[0]==ATLAS_CROWN||roles[1]==ATLAS_CROWN;
        sSky.cliff+=AtlasTiles_IsCliff(native[0]&1023)||AtlasTiles_IsCliff(native[1]&1023);
        if(!testedStale)
        {
            assert(!AtlasTransportTerrain_SampleSky(copy,x,y,nx,ny,&f));
            assert(!f.flags);
            assert(!AtlasTransportTerrain_SampleSky(map,x,y,x,y,&f));
            assert(!AtlasTransportTerrain_SampleSky(map,x,y,x+1,y+1,&f));
            assert(!AtlasTransportTerrain_SampleSky(map,INT_MAX,INT_MIN,nx,ny,&f));
            assert(!AtlasTransportTerrain_SampleSky(map,x,y,nx,ny,NULL));
            for(unsigned i=0;i<6;i++)
            {
                unsigned at=yy[i]*35+xx[i];u16 saved=map[at];
                map[at]^=0x400;
                assert(!AtlasTransportTerrain_SampleSky(map,x,y,nx,ny,&f));
                assert(!f.flags&&!f.corridorWidth&&!f.skyPadWidth);
                map[at]=saved;
                sSky.stale++;
            }
            testedStale=TRUE;
        }
    }
    assert(!memcmp(map,copy,sizeof(map)));
    assert(hits==gAtlasCacheHits&&misses==gAtlasCacheMisses&&waits==gAtlasStreamWaits);
}

static void CheckWaterEdges(void)
{
    struct WetCounts counts={0};
    // Actual current coastal and open water sites from the prior geographic
    // source audit; no synthetic map changes except explicit stale veto tests.
    assert(AtlasWorld_SetGeneration(54));
    assert(AtlasPlan_Begin(2928217779u));while(!AtlasPlan_Step(256)) {}
    CheckWetWindow(25763878,1063970,&counts);
    CheckWetWindow(21540590,1489565,&counts);
    CheckWetWindow(2209543,5319920,&counts);
    CheckWetWindow(11408747,2340755,&counts);
    CheckWetWindow(12105989,2145778,&counts);
    assert(AtlasPlan_Begin(3833228140u));while(!AtlasPlan_Step(256)) {}
    CheckWetWindow(6731316,260424,&counts);
    CheckWetWindow(0,212940,&counts);
    CheckWetWindow(ATLAS_WORLD_WIDTH-1,212940,&counts);
    // Actual generated ford search, retaining the native collision exception
    // for the swimmer but refusing the mount edge in each direction.
    assert(AtlasWorld_SetGeneration(32));
    assert(AtlasPlan_Begin(0));while(!AtlasPlan_Step(256)) {}
    AtlasGeo_Begin(ATLAS_GEO_FORD);
    for(unsigned n=0;!AtlasGeo_Step();n++)assert(n<ATLAS_GEO_SEARCH_STEPS);
    assert(gAtlasGeoStatus==1);
    CheckWetWindow(gAtlasGeoResult.x-3,gAtlasGeoResult.y,&counts);
    // Known natural hydraulic sites. The generation-37 witnesses have both
    // ordinary native water and hazardous lip/face/foam/rapid cells, and
    // historical saves still use the same physical mounting adapter.
    assert(AtlasWorld_SetGeneration(37));
    assert(AtlasPlan_Begin(0));while(!AtlasPlan_Step(256)) {}
    CheckWetWindow(2500279,3404742,&counts);
    CheckWetWindow(37553153,5532717,&counts);
    for(unsigned type=ATLAS_GEO_WATERFALL;type<=ATLAS_GEO_RAPIDS;type++)
    {
        AtlasGeo_Begin(type);
        for(unsigned n=0;!AtlasGeo_Step();n++)assert(n<10000000);
        assert(gAtlasGeoStatus==1);
        CheckWetWindow(gAtlasGeoResult.x,gAtlasGeoResult.y,&counts);
    }
    printf("Surface edge receipts: %u verified, %u narrow, %u wide, %u shallow, %u deep; %u dry, %u ford, %u hydraulic refusals; %u stale stencil vetoes\n",
        counts.verified,counts.narrow,counts.wide,counts.shallow,counts.deep,counts.dryBlocked,
        counts.fordBlocked,counts.hydraulicBlocked,counts.stale);
    assert(counts.verified && counts.narrow && counts.wide && counts.shallow && counts.deep
        && counts.dryBlocked && counts.fordBlocked && counts.hydraulicBlocked && counts.stale);
    AtlasStream_Reset();
}

int main(void)
{
    CheckDuneGrades();
    CheckWaterEdges();
    assert(AtlasWorld_SetGeneration(54));
    assert(AtlasPlan_Begin(2928217779u));
    while(!AtlasPlan_Step(256)) {}
    CheckDiveWindow(25763878,1063970);
    CheckSkyGrid();
    CheckDiveWindow(21540590,1489565);
    CheckSkyGrid();
    CheckDiveWindow(2209543,5319920);
    CheckDiveWindow(11408747,2340755);
    CheckDiveWindow(12105989,2145778);
    CheckSkyGrid();
    CheckDiveWindow(21916164,626017);
    AtlasStream_Reset();
    AtlasGeo_Begin(ATLAS_GEO_CAVE);
    for(unsigned n=0;!AtlasGeo_Step();n++)assert(n<ATLAS_GEO_SEARCH_STEPS);
    assert(gAtlasGeoStatus==1);
    assert(AtlasStream_Load(map,AtlasTerrain_FloorDiv(gAtlasGeoResult.x,20),
                                AtlasTerrain_FloorDiv(gAtlasGeoResult.y,20)));
    CheckSkyGrid();
    AtlasStream_Reset();
    AtlasGeo_Begin(ATLAS_GEO_GROVE);
    for(unsigned n=0;!AtlasGeo_Step();n++)assert(n<ATLAS_GEO_SEARCH_STEPS);
    assert(gAtlasGeoStatus==1);
    assert(AtlasStream_Load(map,AtlasTerrain_FloorDiv(gAtlasGeoResult.x,20),
                                AtlasTerrain_FloorDiv(gAtlasGeoResult.y,20)));
    CheckSkyGrid();
    assert(AtlasPlan_Begin(3833228140u));
    while(!AtlasPlan_Step(256)) {}
    CheckDiveWindow(2850000,0); // surveyed warm shelf
    CheckDiveWindow(33650000,-8400000); // surveyed cold shelf, 78m
    CheckDiveWindow(15650000,0); // surveyed deep basin
    fprintf(stderr,"Submerged native terrain: %u edges, %u rejected side lanes, %u solid contacts, %u deep edges.\n",sDiveEdges,sDiveNarrow,sDiveSolid,sDiveDeep);
    assert(sDiveEdges && sDiveNarrow && sDiveSolid && sDiveDeep);
    AtlasStream_Reset();
    assert(AtlasWorld_SetGeneration(34));
    assert(AtlasPlan_Begin(4138067915u));
    while (!AtlasPlan_Step(256)) {}
    s32 x,y;
    assert(AtlasTerrain_FindNewGameSpawn(&x,&y));
    s32 cx=AtlasTerrain_FloorDiv(x,20),cy=AtlasTerrain_FloorDiv(y,20);
    assert(AtlasStream_Load(map,cx,cy));
    memcpy(copy,map,sizeof(map));
    struct AtlasTransportReadout r;
    CheckSkyGrid();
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
    CheckSkyGrid();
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
    assert(!AtlasTransportTerrain_SampleSky(map,10,10,11,10,&r));
    printf("Outdoor sky: %u reversible air edges, %u refused incl %u portal; %u wet, %u walk-blocked, %u crowns, %u cliffs; %u level pads (%u narrower than sky), %u unequal-height dry edges; %u stale cell vetoes\n",
           sSky.legal,sSky.refused,sSky.portal,sSky.wet,sSky.blocked,sSky.tree,sSky.cliff,
           sSky.pads,sSky.narrow,sSky.raised,sSky.stale);
    assert(sSky.legal&&sSky.refused&&sSky.portal&&sSky.wet&&sSky.blocked&&sSky.tree&&sSky.cliff
        &&sSky.pads&&sSky.narrow&&sSky.raised&&sSky.stale);
    map[10*35+11]=0x3401;
    assert(!AtlasTransportTerrain_Sample(map,TRUE,10,10,11,10,&r));
    printf("Native terrain readout: %d dry, %d swim, %d known/%d unknown grade; %d equal model floor/%d corridors; %d reversible grades, %d cliffs; cave %d open, %d blocked, %d narrow/%d wide.\n",dry,swim,known,unknown,level,corridor,climbs,faces,open,blocked,narrow,wide);
}
