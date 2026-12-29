#include "behavior_fixture.h"

static bool8 NoStep(const struct AtlasTrack*t,s32 x,s32 y,bool8 trail,void*c){return FALSE;}
static unsigned Remaining(void)
{
    for(unsigned i=0;i<ATLAS_WATER_FOOD_SITES;i++)
        if(sWaterFood.sites[i].x==10&&sWaterFood.sites[i].y==11)return sWaterFood.sites[i].remaining;
    return 0;
}
static unsigned Poll(struct AtlasRoam *p,struct AtlasTrack*t,struct AtlasBonds*h)
{
    t->wait=0;
    AtlasBehavior_Offscreen(p,t,h,t->x,t->y,NoStep,NULL);
    return sOrchard.hunger[t-p->tracks];
}
// Use real WaterForage, not a synthetic diet check, on a deterministic
// compatible environmental resource for each newly reviewed swimmer.
static void ExpansionMeals(void)
{
    const struct {u16 species;u8 diet;} additions[]={
#define ATLAS_WATER_DIET(species, mask, favorite) {SPECIES_##species, mask},
#include "atlas_water_diet_expansion.def"
#undef ATLAS_WATER_DIET
    };
    for(unsigned i=0;i<sizeof additions/sizeof additions[0];i++)
    {
        unsigned y=0, kind=0;
        memset(&sWaterFood,0,sizeof sWaterFood);
        for(unsigned seed=1;seed<=64 && !kind;seed++)
        {
            AtlasWaterFood_SetWorld(&sWaterFood,seed,34);
            for(y=2;y<31;y++)
            {
                kind=AtlasWaterFood_Kind(&sWaterFood,10,y,ATLAS_LAYER_UNDERWATER,3)&additions[i].diet;
                if(kind) break;
            }
        }
        assert(kind && y<31);
        struct AtlasActorSpawnKey key;
        assert(AtlasActor_MakeSpawnKeyLayer(&key,sWaterFood.seed,10,y,additions[i].species,34,ATLAS_LAYER_UNDERWATER));
        roster.slots[0].key=key;
        gObjectEvents[1].currentCoords.x=10;
        gObjectEvents[1].currentCoords.y=y;
        sForage.actor[0].appetite=900;
        assert(AtlasWaterFood_Available(&sWaterFood,10,y,key.layer,3,additions[i].diet,FALSE));
        submerged=FALSE;
        assert(!WaterForage(&sWild.brains[0],&gObjectEvents[1],15,25-y,25,25));
        submerged=TRUE;
        assert(WaterForage(&sWild.brains[0],&gObjectEvents[1],15,25-y,25,25));
        assert(sForage.actor[0].appetite==0);
        assert(!AtlasWaterFood_Available(&sWaterFood,10,y,key.layer,3,additions[i].diet,FALSE));

        // A detached individual follows the same diet and cannot feed on
        // an already depleted site. Restore its own compatible site after
        // renewal, retaining normal layer and identity validation.
        struct AtlasRoam pool={0};
        struct AtlasBonds history={0};
        struct AtlasTrack *track=AtlasRoam_Attach(&pool,&key,10,y);
        assert(track);
        track->live=FALSE;
        sOrchard.hunger[0]=1201;
        AtlasWaterFood_Tick(&sWaterFood,900);
        assert(AtlasWaterFood_Available(&sWaterFood,10,y,key.layer,3,additions[i].diet,TRUE));
        assert(Poll(&pool,track,&history)==1);
        assert(!AtlasWaterFood_Available(&sWaterFood,10,y,key.layer,3,additions[i].diet,TRUE));
    }
}
// The actual field adapters must share the new surface resource; merely
// adding a surface candidate in the pure pool leaves both previous gates.
static void SurfaceMeals(void)
{
    AtlasBehavior_LeaveLayer(NULL);
    AtlasBehavior_ResetFarm();
    AtlasDuel_Reset();
    memset(&roster,0,sizeof(roster));
    memset(gObjectEvents,0,sizeof(gObjectEvents));
    memset(gSprites,0,sizeof(gSprites));
    waterColumn=10; submerged=FALSE; openField=1; wall=0;
    unsigned y=0,kind=0;
    u8 diet=AtlasDiet_AquaticResourceMask(SPECIES_MAGIKARP);
    for(unsigned seed=1;seed<=128 && !kind;seed++)
    {
        AtlasWaterFood_SetWorld(&sWaterFood,seed,54);
        for(y=5;y<28;y++)
        {
            kind=AtlasWaterFood_Kind(&sWaterFood,10,y,ATLAS_LAYER_SURFACE,3)&diet;
            if(!kind)continue;
            for(int delta=-3;delta<=3;delta++) if(delta &&
               (AtlasWaterFood_Kind(&sWaterFood,10,y+delta,ATLAS_LAYER_SURFACE,3)&diet))kind=0;
            if(kind)break;
        }
    }
    assert(kind && y<28); // isolated, compatible floating food cell
    struct AtlasActorSpawnKey key;
    assert(AtlasActor_MakeSpawnKeyLayer(&key,sWaterFood.seed,10,y,SPECIES_MAGIKARP,54,ATLAS_LAYER_SURFACE));
    roster.slots[0]=(struct AtlasActorAdmissionSlot){.key=key,.generation=1,.state=ATLAS_ACTOR_LIVE,
                      .localId=100,.bound=TRUE,.binding={.objectEventId=1,.spriteId=1}};
    gObjectEvents[0]=(struct ObjectEvent){.active=1,.isPlayer=1,.currentCoords={25,25}};
    gObjectEvents[1]=(struct ObjectEvent){.active=1,.localId=100,.spriteId=1,.currentCoords={10,y},.facingDirection=DIR_SOUTH};
    gSprites[1].inUse=TRUE;gSprites[1].data[0]=1;
    sWild.brains[0].generation=1;sForage.actor[0].appetite=900;
    assert(AtlasWaterFood_Available(&sWaterFood,10,y,key.layer,3,diet,FALSE));
    unsigned actualNative=WaterForage(&sWild.brains[0],&gObjectEvents[1],15,25-y,25,25);
    unsigned nativeAppetite=sForage.actor[0].appetite;
    // Independently qualify detached feeding on a renewed resource.
    AtlasWaterFood_Tick(&sWaterFood,900);
    struct AtlasRoam pool={0};struct AtlasBonds history={0};
    struct AtlasActorSpawnKey detachedKey;
    assert(AtlasActor_MakeSpawnKeyLayer(&detachedKey,sWaterFood.seed,10,y+1,SPECIES_MAGIKARP,54,ATLAS_LAYER_SURFACE));
    struct AtlasTrack *track=AtlasRoam_Attach(&pool,&detachedKey,10,y+1); assert(track);
    track->live=FALSE; sOrchard.hunger[0]=1201;
    unsigned remoteAppetite=Poll(&pool,track,&history);
    fprintf(stderr,"Surface feeding on identical verified floating stock: native=%u appetite=%u, detached=%u\n",
            actualNative,nativeAppetite,remoteAppetite);
    assert(actualNative && nativeAppetite==0 && remoteAppetite==1);
    assert(foodCues[ATLAS_CUE_SURFACE_AQUATIC] && lastFoodSlot==0 && lastFoodX==10 && lastFoodY==(s32)y);
    assert(!AtlasWaterFood_Available(&sWaterFood,10,y,key.layer,3,diet,FALSE));
    sForage.actor[0].appetite=900;
    assert(!WaterForage(&sWild.brains[0],&gObjectEvents[1],15,25-y,25,25));
    sOrchard.hunger[0]=1201;assert(Poll(&pool,track,&history)==1201);
    AtlasWaterFood_Tick(&sWaterFood,900);
    submerged=TRUE;assert(!WaterForage(&sWild.brains[0],&gObjectEvents[1],15,25-y,25,25));
    assert(Poll(&pool,track,&history)==1201);
    submerged=FALSE;wall=1;
    assert(!WaterForage(&sWild.brains[0],&gObjectEvents[1],15,25-y,25,25));
    assert(Poll(&pool,track,&history)==1201);
    wall=0;waterColumn=11; // dry source, despite adjacent water
    assert(!WaterForage(&sWild.brains[0],&gObjectEvents[1],15,25-y,25,25));
    assert(Poll(&pool,track,&history)==1201);
    waterColumn=10;staleWater=TRUE; // unready stream center
    assert(!WaterForage(&sWild.brains[0],&gObjectEvents[1],15,25-y,25,25));
    assert(Poll(&pool,track,&history)==1201);
    staleWater=FALSE;surfaceFord=TRUE; // passable water art, no verified wet resource
    assert(!WaterForage(&sWild.brains[0],&gObjectEvents[1],15,25-y,25,25));
    assert(Poll(&pool,track,&history)==1201);
    surfaceFord=FALSE;
    roster.slots[0].key.species=SPECIES_PIKACHU;track->species=SPECIES_PIKACHU;
    assert(!WaterForage(&sWild.brains[0],&gObjectEvents[1],15,25-y,25,25));
    assert(Poll(&pool,track,&history)==1201);
    roster.slots[0].key.species=SPECIES_MAGIKARP;track->species=SPECIES_MAGIKARP;
    sWild.brains[0].fear=1;
    assert(!WaterForage(&sWild.brains[0],&gObjectEvents[1],15,25-y,25,25));
    sWild.brains[0].fear=0;sForage.actor[0].appetite=599;
    assert(!WaterForage(&sWild.brains[0],&gObjectEvents[1],15,25-y,25,25));
    // A visible distant floating resource across a dry gap cannot lure a
    // fish down an incomplete water lane, even if its first stride is legal.
    sForage.actor[0].appetite=900;
    gObjectEvents[1].currentCoords.y=y-3;
    waterHoleY=y-1;
    AtlasIntent_Cancel(&sWild.brains[0].intent);
    assert(AtlasField_Legal(&gObjectEvents[1],DIR_SOUTH));
    assert(!WaterForage(&sWild.brains[0],&gObjectEvents[1],15,28-y,25,25));
    waterHoleY=-1;
    assert(WaterForage(&sWild.brains[0],&gObjectEvents[1],15,28-y,25,25));
    assert(sWild.brains[0].intent.walk && sWild.brains[0].intent.direction==DIR_SOUTH && sForage.actor[0].appetite==900);
    AtlasIntent_Cancel(&sWild.brains[0].intent);
    gObjectEvents[1].currentCoords.y=y;
    assert(WaterForage(&sWild.brains[0],&gObjectEvents[1],15,25-y,25,25));
    assert(Poll(&pool,track,&history)==1201); // no duplicate harvest by detached resident
}

int main(void)
{
    struct AtlasRoam p={0};struct AtlasBonds h={0};struct AtlasActorSpawnKey k;
    gAtlasWorldSeed=17;sForage.seed=17;waterColumn=10;submerged=TRUE;openField=1;
    assert(AtlasActor_MakeSpawnKeyLayer(&k,17,10,10,SPECIES_MAGIKARP,34,ATLAS_LAYER_UNDERWATER));
    struct AtlasTrack*first=AtlasRoam_Attach(&p,&k,10,10);assert(first&&first->live);
    roster.slots[0]=(struct AtlasActorAdmissionSlot){.key=k,.generation=1,.state=ATLAS_ACTOR_LIVE,.localId=100,.bound=TRUE,.binding={.objectEventId=1,.spriteId=1}};
    gObjectEvents[0]=(struct ObjectEvent){.active=1,.isPlayer=1,.currentCoords={25,25}};
    gObjectEvents[1]=(struct ObjectEvent){.active=1,.localId=100,.spriteId=1,.currentCoords={10,10},.facingDirection=DIR_SOUTH};
    gSprites[1].inUse=1;gSprites[1].data[0]=1;
    sWild.brains[0].generation=1;sForage.actor[0].appetite=900;sOrchard.hunger[0]=901;
    u8 ids[ATLAS_ACTOR_ROSTER_CAPACITY]={1,0,0};
    AtlasWaterFood_SetWorld(&sWaterFood,17,34);
    assert(AtlasWaterFood_Kind(&sWaterFood,10,11,ATLAS_LAYER_UNDERWATER,3)==ATLAS_WATER_FOOD_ALGAE);
    assert(AtlasDiet_AquaticResourceMask(SPECIES_MAGIKARP)&ATLAS_WATER_FOOD_ALGAE);
    submerged=FALSE;assert(!WaterForage(&sWild.brains[0],&gObjectEvents[1],15,15,25,25));
    submerged=TRUE;wall=1;assert(!WaterForage(&sWild.brains[0],&gObjectEvents[1],15,15,25,25));wall=0;
    assert(!Remaining()&&sForage.actor[0].appetite==900);
    roster.slots[0].key.species=SPECIES_GOLDEEN;
    assert(!WaterForage(&sWild.brains[0],&gObjectEvents[1],15,15,25,25));
    assert(!Remaining()&&sForage.actor[0].appetite==900);
    roster.slots[0].key.species=SPECIES_MAGIKARP;
    AtlasBehavior_Tick(&roster,25,25,&h,ids);
    assert(sForage.actor[0].appetite==0&&sOrchard.hunger[0]==1&&Remaining()==600&&sWild.brains[0].rest==144);
    assert(emote[0]==FOLLOWER_EMOTION_HAPPY+1);
    assert(AtlasActor_MakeSpawnKeyLayer(&k,17,10,12,SPECIES_MAGIKARP,34,ATLAS_LAYER_UNDERWATER));
    struct AtlasTrack*second=AtlasRoam_Attach(&p,&k,10,12);assert(second);second->live=FALSE;sOrchard.hunger[1]=1201;
    assert(Poll(&p,second,&h)==1201&&Remaining()==600);
    AtlasWaterFood_Tick(&sWaterFood,599);assert(Poll(&p,second,&h)==1201&&Remaining()==1);
    AtlasWaterFood_Tick(&sWaterFood,1);submerged=FALSE;assert(Poll(&p,second,&h)==1201&&!Remaining());
    submerged=TRUE;wall=1;assert(Poll(&p,second,&h)==1201&&!Remaining());wall=0;
    second->live=TRUE;assert(Poll(&p,second,&h)==1201&&!Remaining());second->live=FALSE;
    second->species=SPECIES_GOLDEEN;
    assert(Poll(&p,second,&h)==1201&&!Remaining());
    second->species=SPECIES_MAGIKARP;
    assert(Poll(&p,second,&h)==1&&Remaining()==600&&second->wait==150);
    sForage.actor[0].appetite=900;
    assert(!WaterForage(&sWild.brains[0],&gObjectEvents[1],15,15,25,25));
    assert(sForage.actor[0].appetite==900&&Remaining()==600);
    assert(foodCues[ATLAS_CUE_AQUATIC] && !foodCues[ATLAS_CUE_LEAF] && !foodCues[ATLAS_CUE_BERRY]);
    ExpansionMeals();
    SurfaceMeals();
    puts("PASS visible/detached water meals share stock; wrong layer, species, inaccessible depth, live remote and exact recovery guarded");
    return 0;
}
