#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_geo.h"
#include "atlas_biome_fringe54.h"
#include "atlas_climb.h"
#include "atlas_cave.h"
#include "atlas_tiles.h"
#include "atlas_vegetation.h"
#include "constants/metatile_labels.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Reproduce the ordinary dry classifier solely to test the interpolation
 * around its real label boundaries. Never substitute it for game logic. */
static u8 Classify(u8 t,u8 m)
{
    if(t<45)return ATLAS_TUNDRA;
    if(t<85)return ATLAS_TAIGA;
    if(t>160 && m<98)return ATLAS_DESERT;
    if(t>175 && m>155)return ATLAS_JUNGLE;
    if(m>132)return ATLAS_FOREST;
    if(t>150 && m<125)return ATLAS_SAVANNA;
    return ATLAS_GRASSLAND;
}
static struct AtlasCell Cell(u8 t,u8 m)
{
    return (struct AtlasCell){.temperature=t,.moisture=m,.biome=Classify(t,m),
        .elevation=145,.landform=ATLAS_PLAIN,.waterform=ATLAS_DRY,.valley=255};
}
static unsigned Delta(s32 a,s32 b){return a>b?a-b:b-a;}
static void TestArithmetic(void)
{
    unsigned n=0,between=0,shrubs=0;
    for(unsigned t=45;t<=255;t++)for(unsigned m=0;m<=255;m++)
    {
        struct AtlasCell c=Cell(t,m);
        s32 threshold;
        if(!AtlasBiomeFringe54_TallThreshold(&c,&threshold))
        {
            assert(c.biome==ATLAS_DESERT
               || (c.biome==ATLAS_GRASSLAND && c.moisture<116));
            continue;
        }
        assert(threshold>=125 && threshold<=210);
        for(unsigned d=0;d<2;d++)
        {
            if((!d&&t==255)||(d&&m==255))continue;
            struct AtlasCell neighbor=Cell(t+!d,m+d);
            s32 adjacent;
            if(AtlasBiomeFringe54_TallThreshold(&neighbor,&adjacent))
            {
                assert(Delta(threshold,adjacent)<=4);
                between+=c.biome!=neighbor.biome;
            }
        }
        unsigned s;
        if(AtlasBiomeFringe54_ShrubThreshold(&c,145,&s))
        {
            assert(s<=4);
            if(c.biome==ATLAS_GRASSLAND){assert(s<=1);shrubs+=s!=0;}
        }
        // Real special terrain and blocked world systems retain precedence.
        struct AtlasCell blocked=c;
        blocked.waterform=ATLAS_RIVER;
        assert(!AtlasBiomeFringe54_TallThreshold(&blocked,&threshold));
        assert(!AtlasBiomeFringe54_ShrubThreshold(&blocked,145,&s));
        blocked=c;blocked.landform=ATLAS_COAST;
        assert(!AtlasBiomeFringe54_TallThreshold(&blocked,&threshold));
        blocked=c;blocked.landform=ATLAS_HILL;
        assert(!AtlasBiomeFringe54_TallThreshold(&blocked,&threshold));
        blocked=c;blocked.valley=0;
        assert(!AtlasBiomeFringe54_TallThreshold(&blocked,&threshold));
        n++;
    }
    assert(n>30000 && between>100 && shrubs>100);
    printf("PASS biome fringe 54 climate combinations %u, continuous biome transitions %u, grass fringe shrub profiles %u\n",n,between,shrubs);
}

/* Same coordinates and physically valid climate pairs straddling the
 * actual classifier's savanna/grass and grass/forest boundaries. Ignore
 * complete-crown proposals in forest; they own physical space separately.
 * The measured native grass transition must become less discontinuous. */
static void TestNativeCover(void)
{
    unsigned disagreement[2][2]={{0}},cover[2][2]={{0}};
    for(unsigned version=0;version<2;version++)
    {
        assert(AtlasWorld_SetGeneration(53+version));
        for(unsigned seed=0;seed<3;seed++)
        {
            AtlasTerrain_SetSeed(seed*4220706268u);
            for(unsigned p=0;p<2;p++)
            {
                struct AtlasCell a=p?Cell(140,132):Cell(155,124);
                struct AtlasCell b=p?Cell(140,133):Cell(155,125);
                for(s32 y=-32;y<32;y++)for(s32 x=0;x<64;x++)
                {
                    u16 xTile=AtlasTerrain_BaseTile(x,y,&a,FALSE);
                    u16 yTile=AtlasTerrain_BaseTile(x,y,&b,FALSE);
                    if(AtlasVegetation_IsTree(xTile) || AtlasVegetation_IsTree(yTile))continue;
                    bool8 aa=(xTile&1023)==METATILE_General_TallGrass;
                    bool8 bb=(yTile&1023)==METATILE_General_TallGrass;
                    disagreement[version][p]+=aa!=bb;
                    cover[version][p]+=aa+bb;
                    assert((xTile&0xfc00)==0x3000 && (yTile&0xfc00)==0x3000);
                    assert((AtlasTerrain_BaseTile(x,y,&a,TRUE)&1023)!=METATILE_General_TallGrass);
                    assert((AtlasTerrain_BaseTile(x,y,&b,TRUE)&1023)!=METATILE_General_TallGrass);
                }
            }
        }
    }
    for(unsigned p=0;p<2;p++)
    {
        printf("Native fringe %u: contrasting grass decisions %u -> %u, Gen54 cover %u\n",
            p,disagreement[0][p],disagreement[1][p],cover[1][p]);
        assert(disagreement[0][p]>0 && disagreement[1][p]*4<disagreement[0][p]
            && cover[1][p]>0);
    }
}

/* Survey actual neighboring land cells in two directions. Large stable
 * samples nominate candidates, then binary reduction locates the exact
 * adjacent climate-label edge. At each candidate require real plain
 * land and no huge one-cell climate jump. */
static bool8 Pair(u8 a,u8 b)
{
    return (a==ATLAS_GRASSLAND && b==ATLAS_FOREST)
        || (b==ATLAS_GRASSLAND && a==ATLAS_FOREST)
        || (a==ATLAS_SAVANNA && b==ATLAS_GRASSLAND)
        || (b==ATLAS_SAVANNA && a==ATLAS_GRASSLAND);
}
struct Witness {s32 x,y;u8 dx,dy;struct AtlasCell a,b;};
static bool8 FindEdge(s32 x,s32 y,s32 distance,u8 dx,u8 dy,struct Witness *out)
{
    struct AtlasCell a,b;
    AtlasTerrain_Sample(x,y,&a);
    AtlasTerrain_Sample(x+dx*distance,y+dy*distance,&b);
    if(!AtlasBiomeFringe54_Eligible(&a) || !AtlasBiomeFringe54_Eligible(&b)
        || !Pair(a.biome,b.biome))return FALSE;
    while(distance>1)
    {
        s32 mid=distance/2;
        struct AtlasCell c;
        AtlasTerrain_Sample(x+dx*mid,y+dy*mid,&c);
        if(c.biome==a.biome)
        {
            x+=dx*mid;y+=dy*mid;distance-=mid;a=c;
        }
        else {distance=mid;b=c;}
    }
    if(!AtlasBiomeFringe54_Eligible(&a) || !AtlasBiomeFringe54_Eligible(&b)
        || !Pair(a.biome,b.biome) || Delta(a.temperature,b.temperature)>1
        || Delta(a.moisture,b.moisture)>1)return FALSE;
    *out=(struct Witness){x,y,dx,dy,a,b};return TRUE;
}
static u16 map[35*34];
static unsigned CheckNatural(u32 seed)
{
    assert(AtlasPlan_Begin(seed));while(!AtlasPlan_Step(256)){}
    unsigned found=0;
    for(s32 y=-ATLAS_WORLD_HALF_HEIGHT+200000;y<ATLAS_WORLD_HALF_HEIGHT-200000;y+=300000)
    {
        for(s32 x=200000;x<ATLAS_WORLD_WIDTH-400000;x+=500000)
        {
            struct Witness w;
            if(!FindEdge(x,y,500000,1,0,&w)
                && !FindEdge(x,y,300000,0,1,&w))continue;
            unsigned category=w.a.biome==ATLAS_FOREST||w.b.biome==ATLAS_FOREST?1:2;
            if(found&category)continue;
            s32 a,b;
            if(!AtlasBiomeFringe54_TallThreshold(&w.a,&a))continue;
            if(!AtlasBiomeFringe54_TallThreshold(&w.b,&b))continue;
            assert(Delta(a,b)<=8);
            s32 cx=AtlasTerrain_FloorDiv(w.x,20),cy=AtlasTerrain_FloorDiv(w.y,20);
            assert(AtlasStream_Load(map,cx,cy));
            unsigned tall=0,plain=0;
            for(s32 j=7;j<27;j++)
                for(s32 i=7;i<27;i++)
                {
                    s32 tx=cx*20+i-7,ty=cy*20+j-7;
                    u16 tile=AtlasTerrain_Tile(tx,ty);
                    assert(tile==map[j*35+i]);
                    if(tile&0xc00)continue;
                    if((tile&1023)==METATILE_General_TallGrass)tall++;
                    if((tile&1023)>=ATLAS_NATURE_GRASS_FIRST && (tile&1023)<ATLAS_NATURE_GRASS_FIRST+4)plain++;
                }
            printf("Natural biome fringe seed=%u x=%d y=%d step=%u,%u biomes=%u,%u thresholds=%d,%d tall=%u plain=%u\n",seed,w.x,w.y,w.dx,w.dy,w.a.biome,w.b.biome,a,b,tall,plain);
            AtlasStream_Reset();
            if(tall && plain){found|=category;if(found==3)return found;}
        }
    }
    return found;
}

static void CheckBoulderEnvelope(void)
{
    const s32 sites[][2]={{16697795,1489312},{38405137,4043085},{3548302,-7292784}};
    u16 baseline[3][17*17];
    unsigned count=0;
    assert(AtlasWorld_SetGeneration(53));
    assert(AtlasPlan_Begin(2928217779u));while(!AtlasPlan_Step(256)){}
    for(unsigned z=0;z<3;z++)for(s32 j=-8;j<=8;j++)for(s32 i=-8;i<=8;i++)
    {
        u16 entry=AtlasTerrain_Tile(sites[z][0]+i,sites[z][1]+j);
        baseline[z][(j+8)*17+i+8]=entry;
        count+=AtlasVegetation_IsBoulder(entry);
    }
    const s32 wx=21289844,wy=212784;
    struct AtlasCell oldClimate,newClimate;
    AtlasTerrain_Sample(wx,wy,&oldClimate);
    u16 oldFringe=AtlasTerrain_Tile(wx,wy);
    assert(oldFringe==0x3378);
    assert(AtlasWorld_SetGeneration(54));
    assert(AtlasPlan_Begin(2928217779u));while(!AtlasPlan_Step(256)){}
    for(unsigned z=0;z<3;z++)for(s32 j=-8;j<=8;j++)for(s32 i=-8;i<=8;i++)
    {
        u16 entry=AtlasTerrain_Tile(sites[z][0]+i,sites[z][1]+j);
        u16 old=baseline[z][(j+8)*17+i+8];
        if(AtlasVegetation_IsBoulder(entry)||AtlasVegetation_IsBoulder(old))assert(entry==old);
    }
    assert(count>0);
    printf("PASS preserved actual collision/elevation and position of %u Gen53 boulders\n",count);

    // Exact native-reachable stock GEO Land witness from fixed RTC seed.
    AtlasTerrain_Sample(wx,wy,&newClimate);
    assert(!memcmp(&oldClimate,&newClimate,sizeof(newClimate)));
    assert(newClimate.biome==ATLAS_GRASSLAND && newClimate.moisture==131);
    u16 fringe=AtlasTerrain_Tile(wx,wy);
    assert(fringe==0x3170 && !(fringe&0xc00));
    AtlasGeo_Begin(ATLAS_GEO_LAND);
    unsigned steps=0;
    while(!AtlasGeo_Step())assert(++steps<ATLAS_GEO_SEARCH_STEPS);
    assert(gAtlasGeoStatus==1 && gAtlasGeoResult.x==21289843 && gAtlasGeoResult.y==212780);
    s32 cx=AtlasTerrain_FloorDiv(gAtlasGeoResult.x,20),cy=AtlasTerrain_FloorDiv(gAtlasGeoResult.y,20);
    AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
    u16 actual,sem;
    assert(AtlasStream_ReadLocalSemantics(map,wx-cx*20+7,wy-cy*20+7,&actual,&sem));
    assert(fringe==actual && !(sem&3));
    AtlasStream_Reset();
    printf("PASS stock GEO Land fringe seed=2928217779 (%d,%d): %04x -> %04x, unchanged climate and walkability\n",wx,wy,oldFringe,fringe);
}

static void CheckGradeRoles(void)
{
    const u16 roles[]={
        ATLAS_NATURE_GRASS_FIRST,ATLAS_NATURE_GRASS_FIRST+1,
        ATLAS_NATURE_GRASS_FIRST+2,ATLAS_NATURE_GRASS_FIRST+3,
        METATILE_General_TallGrass,ATLAS_UNDERGROWTH_FIRST,ATLAS_UNDERGROWTH_FIRST+1,
        ATLAS_NATURE_FLOWER_FIRST,ATLAS_NATURE_FLOWER_FIRST+1,
        ATLAS_WARM_FLOWER_FIRST,ATLAS_WARM_FLOWER_FIRST+1,
        ATLAS_WARM_FLOWER_FIRST+2,ATLAS_WARM_FLOWER_FIRST+3
    };
    const unsigned n=sizeof(roles)/sizeof(*roles);
    const u16 a=140<<8,b=139<<8;
    for(unsigned version=53;version<=54;version++)
    {
        assert(AtlasWorld_SetGeneration(version));
        for(unsigned i=0;i<n;i++)for(unsigned j=0;j<n;j++)
        {
            u16 from=PACK_ELEVATION(3)|roles[i],to=PACK_ELEVATION(3)|roles[j];
            bool8 ordinary=version==54 || (i<4 && j<4);
            s8 grade=AtlasClimb_Grade(from,to,a,b,1);
            assert(grade==(ordinary?-1:0));
            assert(AtlasClimb_Grade(to,from,b,a,-1)==-grade);
            assert(AtlasClimb_GradeKnown(from,to,a,b,grade)==ordinary);
            assert(AtlasClimb_Grade(from,to,a,141<<8,1)==0);
        }
    }
    // Not ordinary low green roles, even if handed spurious packed
    // passable flags. Genuine water, tree, boulder, elevated and special
    // groups never gain access through the decorative normalization.
    const u16 excluded[]={ATLAS_NATURE_TREE_FIRST,ATLAS_ALT_TREE_FIRST,
        ATLAS_NATURE_MOUNTAIN_FIRST,ATLAS_SOLID_ROCK_BOULDER,ATLAS_SOLID_GRASS_BOULDER,
        ATLAS_NATURE_MARSH_GRASS,ATLAS_MARSH_ROOT,ATLAS_CAVE_MOUTH,
        ATLAS_NATURE_WATER_FIRST,ATLAS_FALL_FIRST,ATLAS_NATURE_PASS_FIRST,
        ATLAS_ROCK_FLOOR_FIRST,ATLAS_NATURE_SAND_FIRST,ATLAS_NATURE_SNOW_FIRST,
        ATLAS_ICE_LAKE,ATLAS_ICE_SEA};
    for(unsigned i=0;i<sizeof(excluded)/sizeof(*excluded);i++)
    {
        u16 from=PACK_ELEVATION(3)|excluded[i],to=PACK_ELEVATION(3)|ATLAS_NATURE_GRASS_FIRST;
        assert(!AtlasClimb_OrdinaryCell(from,a));
        assert(!AtlasClimb_Grade(from,to,a,b,1));
    }
    for(unsigned i=4;i<n;i++)
    {
        u16 entry=PACK_ELEVATION(3)|roles[i];
        assert(!AtlasClimb_OrdinaryCell(entry|PACK_COLLISION(1),a));
        assert(!AtlasClimb_OrdinaryCell((entry&1023)|PACK_ELEVATION(2),a));
        assert(!AtlasClimb_OrdinaryCell(entry,a|ATLAS_RIVER));
        assert(!AtlasClimb_OrdinaryCell(entry,a|(1<<2)));
        assert(!AtlasClimb_OrdinaryCell(entry,a|(2<<2)));
        assert(!AtlasClimb_OrdinaryCell(entry,a|(3<<2)));
        assert(!AtlasClimb_OrdinaryCell(entry,a|0x10));
        assert(!AtlasClimb_OrdinaryCell(entry,a|0x80));
        assert(!AtlasClimb_OrdinaryCell(entry,120<<8));
        assert(!AtlasClimb_OrdinaryCell(entry,156<<8));
    }
    printf("PASS Gen54 reciprocal grade roles: %u paired directions, exact legacy Gen53 and excluded-role/semantic guards\n",2*n*n);
}

/* Independently reported audit location. Confirm the newly bare floor
 * and its older decorative identity now share a canonical grade in Gen54,
 * while the same Gen53 coordinates preserve historical unsupported grade. */
static void CheckAuditGrade(void)
{
    static const s8 dx[]={0,1,0,-1},dy[]={-1,0,1,0};
    const s32 x=7931452,y=1489514;
    u16 entry[2][5],sem[2][5],floor;
    s8 grade[2][4];
    for(unsigned version=0;version<2;version++)
    {
        assert(AtlasWorld_SetGeneration(53+version));
        assert(AtlasPlan_Begin(3833228140u));while(!AtlasPlan_Step(256)){}
        entry[version][0]=AtlasTerrain_Tile(x,y);
        sem[version][0]=AtlasTiles_Describe(x,y,&floor);
        s32 cx=AtlasTerrain_FloorDiv(x,20),cy=AtlasTerrain_FloorDiv(y,20);
        AtlasStream_Reset();assert(AtlasStream_Load(map,cx,cy));
        s32 lx=x-cx*20+7,ly=y-cy*20+7;
        for(unsigned k=0;k<4;k++)
        {
            entry[version][k+1]=AtlasTerrain_Tile(x+dx[k],y+dy[k]);
            sem[version][k+1]=AtlasTiles_Describe(x+dx[k],y+dy[k],&floor);
            grade[version][k]=AtlasClimb_Grade(entry[version][0],entry[version][k+1],
                sem[version][0],sem[version][k+1],dy[k]);
            assert(AtlasStream_Grade(map,lx,ly,lx+dx[k],ly+dy[k])==grade[version][k]);
            assert(AtlasStream_Grade(map,lx+dx[k],ly+dy[k],lx,ly)==-grade[version][k]);
        }
        AtlasStream_Reset();
    }
    assert(entry[0][0]==0x316f && entry[1][0]==0x3378);
    assert(!memcmp(sem[0],sem[1],sizeof(sem[0])));
    unsigned changed=0;
    for(unsigned k=0;k<4;k++)
    {
        assert(AtlasClimb_Grade(entry[0][0],entry[1][k+1],sem[1][0],sem[1][k+1],dy[k])
            ==grade[1][k]);
        if(grade[0][k]==grade[1][k])continue;
        assert(!grade[0][k] && grade[1][k]);
        printf("PASS natural grade at (%d,%d)->(%d,%d): %d->%d, old/new cover identities agree in Gen54\n",
            x,y,x+dx[k],y+dy[k],grade[0][k],grade[1][k]);
        changed++;
    }
    assert(changed>0);
}

int main(void)
{
    setbuf(stdout,NULL);
    TestArithmetic();
    CheckGradeRoles();
    CheckAuditGrade();
    TestNativeCover();
    CheckBoulderEnvelope();
    assert(AtlasWorld_SetGeneration(54));
    unsigned found=CheckNatural(42)|CheckNatural(2928217779u);
    assert(found==3);
    puts("PASS actual forest/grass and grass/savanna mixed native fringe locations, exact stream/direct agreement");
}
