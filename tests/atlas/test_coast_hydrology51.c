/* Generation51 coastal edge sculpting must not refit the macro drainage
 * plan or the receiver shore used by the water fitter. Freeze actual
 * Gen50 natural estuary and ordinary mouth witnesses, then compare Gen51
 * at the same world coordinates and cached geometry. */
#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_geo.h"
#include "atlas_tiles.h"
#include "atlas_swim.h"
#include <assert.h>
#include <stdio.h>

enum { MOUTHS51=3, SAMPLES51=2048 };
struct Mouth51 {u16 node; s32 x,y,dx,dy;};
struct Receipt51 {
    s32 x,y;
    u8 ground, near, weight;
    struct AtlasPlanSample detail;
    struct AtlasCell cell;
};
static struct AtlasPlanNode oldNodes[ATLAS_PLAN_COUNT];
static struct Receipt51 old[SAMPLES51];
static u16 map[35*34];
struct Physical51 {u16 entry,semantic,depth;u8 wet,dive,solid,submerged;};
static struct Physical51 oldPhysical[MOUTHS51+1][400];
static unsigned count,nearCount,riverCount,seaCount,landCount;
static u32 fingerprint;

static void Hash(u32 value)
{
    for(unsigned i=0;i<4;i++){fingerprint^=value&255;fingerprint*=16777619u;value>>=8;}
}
static void Generate(u32 seed,u8 generation)
{
    assert(AtlasWorld_SetGeneration(generation) && AtlasPlan_Begin(seed));
    while(!AtlasPlan_Step(256)){}
}

static bool8 Mouth(u16 node, struct Mouth51 *m)
{
    unsigned steps=0,status;
    m->node=node;
    do {
        status=AtlasWater_MouthStep(node,&m->x,&m->y,&m->dx,&m->dy);
        assert(++steps<1024);
    } while(!status);
    return status==1;
}
static struct Receipt51 Read(s32 x,s32 y)
{
    struct Receipt51 r={0};
    r.x=x;r.y=y;
    r.ground=AtlasTerrain_GroundHeight(x,y,&r.detail);
    AtlasTerrain_Sample(x,y,&r.cell);
    /* Sample prepares its own natural water bucket before returning; ask
     * readiness-dependent RiverNear only *after* Sample. This is also how
     * the proposed post-water morphology gate is used in production. */
    r.near=AtlasWater_RiverNear(x,y,80);
    r.weight=AtlasWater_CoastWarpWeight(x,y);
    assert(r.weight<=16&&(!r.near||r.weight==0));
    assert(r.weight==AtlasWater_CoastWarpWeight(x+ATLAS_WORLD_WIDTH,y));
    return r;
}
static void Save(s32 x,s32 y)
{
    assert(count<SAMPLES51);struct Receipt51 r=Read(x,y);
    old[count++]=r;
    Hash(x);Hash(y);Hash(r.ground);Hash(r.near);
    const u8 *b=(const u8 *)&r.detail;
    for(unsigned i=0;i<sizeof(r.detail);i++)Hash(b[i]);
    b=(const u8 *)&r.cell;
    for(unsigned i=0;i<sizeof(r.cell);i++)Hash(b[i]);
    if(r.near){nearCount++;riverCount+=r.cell.waterform==ATLAS_RIVER;
        seaCount+=r.cell.waterform==ATLAS_SEA;landCount+=r.cell.waterform==ATLAS_DRY;}
}
static void SaveMouth(const struct Mouth51 *m)
{
    unsigned wet=0,sea=0;
    /* Centerline descends across the actual receiver. Use fine sampling
     * at the mouth, then a sparse long approach across bucket edges. */
    for(s32 d=-48;d<=96;d++){
        s32 x=m->x-(s64)m->dx*d/512, y=m->y-(s64)m->dy*d/512;
        Save(x,y);
        const struct AtlasCell *c=&old[count-1].cell;
        wet+=c->waterform!=ATLAS_DRY;sea+=c->waterform==ATLAS_SEA;
    }
    assert(wet && sea);
    for(s32 d=104;d<=3000;d+=16)
        Save(m->x-(s64)m->dx*d/512,m->y-(s64)m->dy*d/512);
    /* Cross-sections of wide flared mouths (actual capsule ownership) and
     * protected ordinary banks. Beyond the guard, sculpting may be legal. */
    for(s32 d=-24;d<=120;d+=48)
        for(s32 side=-160;side<=160;side+=8)
            Save(m->x-(s64)m->dx*d/512+(s64)m->dy*side/512,
                 m->y-(s64)m->dy*d/512-(s64)m->dx*side/512);
}
static void CheckMouth(const struct Mouth51 *m)
{
    struct Mouth51 current={0};assert(Mouth(m->node,&current));
    assert(current.node==m->node&&current.x==m->x&&current.y==m->y
        &&current.dx==m->dx&&current.dy==m->dy);
}
static void Physical(s32 wx,s32 wy,unsigned site,bool8 verify)
{
    s32 cx=AtlasTerrain_FloorDiv(wx,20),cy=AtlasTerrain_FloorDiv(wy,20);
    AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
    unsigned wet=0,deep=0;
    for(unsigned i=0;i<400;i++){
        s32 x=7+i%20,y=7+i/20;
        struct Physical51 r={0};
        assert(AtlasStream_ReadLocalSemantics(map,x,y,&r.entry,&r.semantic));
        assert(r.entry==AtlasTerrain_Tile(cx*20+x-7,cy*20+y-7));
        r.depth=AtlasStream_Depth(map,x,y);
        r.wet=AtlasStream_Swimmable(map,x,y);
        r.dive=AtlasStream_Diveable(map,x,y);
        r.solid=AtlasStream_BedSolid(map,x,y);
        r.submerged=AtlasStream_SubmergedPassable(map,x,y);
        assert(r.wet==!!r.depth && r.dive==(r.depth>=ATLAS_DIVE_MIN_METERS));
        assert(!r.solid || (r.dive && !r.submerged));
        assert(r.submerged== (r.dive && !r.solid));
        if(verify)assert(!memcmp(&r,&oldPhysical[site][i],sizeof(r)));
        else oldPhysical[site][i]=r;
        wet+=r.wet;deep+=r.dive;
    }
    assert(site==MOUTHS51 || (wet&&deep));
    printf("Gen%u native protected site%u (%d,%d) depth receipts: wet=%u diveable=%u\n",
        verify?51:50,site,wx,wy,wet,deep);
}
/* These fixed flank coordinates are actual old shoreline intersections
 * with the outer river guard, independently surveyed at nine natural
 * outlets before the taper. Strictly require wet/dry connectedness and
 * no abrupt newly displaced pixel beside a protected 80-cell neighbor. */
#define FLANK_SIDE 65
#define FLANK_AREA (FLANK_SIDE*FLANK_SIDE)
static const s32 flanks[][2][2]={
    {{6432566,-4483206},{12114373,-5932249}},
    {{22083971,-5741132},{25875256,-2432744}},
    {{29215564,-4740474},{11275100,-2569101}}
};
static u8 oldForm[2][FLANK_AREA],oldNear[2][FLANK_AREA],oldWeight[2][FLANK_AREA];
static u8 currentForm[FLANK_AREA],visited[FLANK_AREA];
static u16 queue[FLANK_AREA];

static unsigned InternalComponents(const u8 *forms)
{
    memset(visited,0,sizeof(visited));unsigned isolated=0;
    for(unsigned i=0;i<FLANK_AREA;i++){
        if(visited[i])continue;
        unsigned head=0,tail=0;bool8 touchesEdge=FALSE;u8 wet=!!forms[i];
        queue[tail++]=i;visited[i]=1;
        while(head<tail)
        {
            unsigned at=queue[head++],x=at%FLANK_SIDE,y=at/FLANK_SIDE;
            if(!x||!y||x==FLANK_SIDE-1||y==FLANK_SIDE-1)touchesEdge=TRUE;
            unsigned next[]={at-1,at+1,at-FLANK_SIDE,at+FLANK_SIDE};
            bool8 valid[]={x>0,x<FLANK_SIDE-1,y>0,y<FLANK_SIDE-1};
            for(unsigned n=0;n<4;n++)
                if(valid[n]&&!visited[next[n]]&&!!forms[next[n]]==wet)
                {visited[next[n]]=1;queue[tail++]=next[n];}
        }
        isolated+=!touchesEdge;
    }
    return isolated;
}
static void Flanks(unsigned seed,bool8 verify)
{
    for(unsigned site=0;site<2;site++){
        unsigned changed=0,guard=0,wet=0,taper=0;
        for(unsigned i=0;i<FLANK_AREA;i++){
            s32 x=flanks[seed][site][0]+(s32)(i%FLANK_SIDE)-FLANK_SIDE/2;
            s32 y=flanks[seed][site][1]+(s32)(i/FLANK_SIDE)-FLANK_SIDE/2;
            struct Receipt51 r=Read(x,y);
            guard+=r.near;wet+=!!r.cell.waterform;
            taper+=r.weight>0&&r.weight<16;
            if(!verify){
                oldForm[site][i]=r.cell.waterform;oldNear[site][i]=r.near;oldWeight[site][i]=r.weight;
            }
            else {
                assert(r.near==oldNear[site][i]&&r.weight==oldWeight[site][i]);
                currentForm[i]=r.cell.waterform;
                if(!r.weight)assert(currentForm[i]==oldForm[site][i]);
                if(currentForm[i]!=oldForm[site][i]){
                    changed++;
                    if(i%FLANK_SIDE)assert(!oldNear[site][i-1]);
                    if(i%FLANK_SIDE+1<FLANK_SIDE)assert(!oldNear[site][i+1]);
                    if(i/FLANK_SIDE)assert(!oldNear[site][i-FLANK_SIDE]);
                    if(i/FLANK_SIDE+1<FLANK_SIDE)assert(!oldNear[site][i+FLANK_SIDE]);
                }
            }
        }
        assert(guard&&guard<FLANK_AREA&&taper&&wet&&wet<FLANK_AREA);
        assert(!InternalComponents(verify?currentForm:oldForm[site]));
        if(verify)printf("PASS natural guard flank seed%u site%u (%d,%d): %u changed, %u tapered, %u protected, no separated land/water patches or abrupt guard seam\n",
            seed,site,flanks[seed][site][0],flanks[seed][site][1],changed,taper,guard);
    }
}
int main(void)
{
    setbuf(stdout,NULL);
    const u32 seeds[]={2928217779u,1571784640u,3833228140u};
    static const u32 expected[]={0x94260f9eu,0xbdc414bbu,0xcf1e5b12u};
    for(unsigned seed=0;seed<sizeof(seeds)/sizeof(*seeds);seed++){
        struct Mouth51 mouths[MOUTHS51]={0};unsigned found=0,eligible=0;
        Generate(seeds[seed],50);memcpy(oldNodes,gAtlasPlan,sizeof(oldNodes));
        AtlasWater_Reset();assert(!AtlasWater_CoastWarpWeight(flanks[seed][0][0],flanks[seed][0][1]));
        u32 macro=gAtlasPlanStats.checksum, habitat=gAtlasPlanStats.habitatChecksum;
        fingerprint=2166136261u;count=nearCount=riverCount=seaCount=landCount=0;
        Hash(macro);Hash(habitat);
        for(unsigned phase=0;phase<2;phase++)
            for(u16 id=0;id<ATLAS_PLAN_COUNT;id++){
                bool8 estuary=AtlasWater_IsEstuary(id);
                if((phase==0 && !estuary)||(phase==1 && estuary))continue;
                const struct AtlasPlanNode *node=&gAtlasPlan[id];
                if(node->height<ATLAS_PLAN_SEA || node->runoff<600 || node->parent>=ATLAS_PLAN_COUNT
                    || node->parent==id || gAtlasPlan[node->parent].height>=ATLAS_PLAN_SEA)continue;
                eligible++;
                if((phase==0&&found>=2)||(phase==1&&found>=MOUTHS51))continue;
                if(!Mouth(id,&mouths[found]))continue;
                const struct Mouth51 *m=&mouths[found];
                printf("Gen50 seed%u mouth%u node=%u (%d,%d) heading=(%d,%d) estuary=%u\n",seeds[seed],found,id,m->x,m->y,m->dx,m->dy,estuary);
                Hash(id);Hash(m->x);Hash(m->y);Hash(m->dx);Hash(m->dy);
                SaveMouth(m);found++;
            }
        assert(found==MOUTHS51 && nearCount && riverCount && seaCount);
        printf("Gen50 seed%u frozen hydrology %u mouths/%u eligible, %u receipts/%u near (%u river,%u sea,%u land), fingerprint=%08x\n",
            seeds[seed],found,eligible,count,nearCount,riverCount,seaCount,landCount,fingerprint);
        assert(fingerprint==expected[seed]);
        for(unsigned i=0;i<found;i++)Physical(mouths[i].x,mouths[i].y,i,FALSE);

        AtlasGeo_Begin(ATLAS_GEO_LAKE);unsigned steps=0;
        while(!AtlasGeo_Step())assert(++steps<ATLAS_GEO_SEARCH_STEPS);
        assert(gAtlasGeoStatus==1);
        s32 lx=gAtlasGeoResult.x,ly=gAtlasGeoResult.y;
        u16 lakeId=AtlasPlan_LakeId(lx,ly);assert(lakeId);
        // The normal GEO landing can be farther than a chunk from its
        // water. Use that lake's actual macro-owned wet interior for the
        // independent depth contract, not an artificial water fixture.
        bool8 interior=FALSE;
        for(unsigned id=0;id<ATLAS_PLAN_COUNT;id++){
            if(!(gAtlasPlan[id].basin&ATLAS_LAKE_FLAG)||gAtlasPlan[id].water<=gAtlasPlan[id].height+2)continue;
            s32 x=((u32)(id%ATLAS_PLAN_WIDTH)*ATLAS_WORLD_WIDTH+ATLAS_PLAN_WIDTH-1)/ATLAS_PLAN_WIDTH;
            s32 y=((u32)(id/ATLAS_PLAN_WIDTH)*(2*ATLAS_WORLD_HALF_HEIGHT)+ATLAS_PLAN_HEIGHT-2)/(ATLAS_PLAN_HEIGHT-1)-ATLAS_WORLD_HALF_HEIGHT;
            if(y>=ATLAS_WORLD_HALF_HEIGHT)y=ATLAS_WORLD_HALF_HEIGHT-1;
            if(AtlasPlan_LakeId(x,y)!=lakeId)continue;
            struct AtlasCell c;AtlasTerrain_Sample(x,y,&c);
            if(c.waterform!=ATLAS_LAKE)continue;
            lx=x;ly=y;interior=TRUE;break;
        }
        assert(interior);
        unsigned lakeCount=0;bool8 lakeWet=FALSE;
        s32 lakeX=lx,lakeY=ly;
        for(s32 dy=-10;dy<10;dy++)for(s32 dx=-10;dx<10;dx++){
            Save(lx+dx,ly+dy);
            if(old[count-1].cell.waterform==ATLAS_LAKE){
                if(!lakeCount){lakeX=lx+dx;lakeY=ly+dy;}
                lakeCount++;
                if(!lakeWet && AtlasSwim_Water(AtlasTerrain_Tile(lx+dx,ly+dy))){
                    lakeWet=TRUE;lakeX=lx+dx;lakeY=ly+dy;
                }
            }
        }
        assert(lakeCount);
        printf("Actual lake%u center (%d,%d): %u lake cells, swimmable=%u\n",lakeId,lakeX,lakeY,lakeCount,lakeWet);
        Physical(lakeX,lakeY,MOUTHS51,FALSE);
        Flanks(seed,FALSE);
#ifndef ATLAS_HYDROLOGY51_BASELINE
        Generate(seeds[seed],51);
        assert(!memcmp(oldNodes,gAtlasPlan,sizeof(oldNodes)));
        assert(gAtlasPlanStats.checksum==macro&&gAtlasPlanStats.habitatChecksum==habitat);
        for(unsigned i=0;i<found;i++){
            CheckMouth(&mouths[i]);Physical(mouths[i].x,mouths[i].y,i,TRUE);
        }
        assert(AtlasPlan_LakeId(lx,ly)==lakeId);Physical(lakeX,lakeY,MOUTHS51,TRUE);
        Flanks(seed,TRUE);
        unsigned protectedCount=0,near=0,lakeProtected=0;
        for(unsigned i=0;i<count;i++){
            struct Receipt51 *r=&old[i],current=Read(r->x,r->y);
            assert(r->ground==current.ground&&!memcmp(&r->detail,&current.detail,sizeof(r->detail)));
            assert(current.near==r->near&&current.weight==r->weight);
            /* Current river corridor, lake and its original wetness or
             * protected sea receiver must not be carved or raised. */
            if(!r->weight || r->detail.lake || r->cell.waterform==ATLAS_RIVER || r->cell.waterform==ATLAS_LAKE){
                if(memcmp(&r->cell,&current.cell,sizeof(r->cell)))
                    fprintf(stderr,"Protected water mismatch seed%u at (%d,%d), near=%u form%u->%u elev%u->%u\n",
                        seeds[seed],r->x,r->y,r->near,r->cell.waterform,current.cell.waterform,r->cell.elevation,current.cell.elevation);
                assert(!memcmp(&r->cell,&current.cell,sizeof(r->cell)));
                protectedCount++;near+=r->near;
                if(i>=count-400)lakeProtected+=r->cell.waterform==ATLAS_LAKE;
            }
        }
        assert(near==nearCount&&lakeProtected==lakeCount);
        printf("PASS Gen51 seed%u all %u preground/macro/receiver receipts, %u protected cells unchanged\n",
            seeds[seed],count,protectedCount);
#endif
    }
    return 0;
}
