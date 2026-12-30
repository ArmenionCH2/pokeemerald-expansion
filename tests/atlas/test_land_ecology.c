#include "behavior_fixture.h"
static bool8 NoStep(const struct AtlasTrack*t,s32 x,s32 y,bool8 trail,void*c){return FALSE;}
int main(void)
{
    struct AtlasRoam p={0};struct AtlasBonds h={0};struct AtlasActorSpawnKey key;
    openField=1;landCover=10;landCoverY=10;
    u32 seed=1;
    for(;seed<1024;seed++)
    {
        AtlasLandFood_SetWorld(&sLandFood,seed,34);
        if(AtlasLandFood_Kind(&sLandFood,10,10,0,6)==ATLAS_LAND_FOOD_LEAF)break;
    }
    assert(seed<1024);gAtlasWorldSeed=seed;sForage.seed=seed;
    assert(AtlasActor_MakeSpawnKeyLayer(&key,seed,10,10,SPECIES_CATERPIE,34,ATLAS_LAYER_SURFACE));
    struct AtlasTrack *first=AtlasRoam_Attach(&p,&key,10,10);assert(first);
    roster.slots[0]=(struct AtlasActorAdmissionSlot){.key=key,.generation=1,.state=ATLAS_ACTOR_LIVE,.localId=100,.bound=TRUE,.binding={.objectEventId=1,.spriteId=1}};
    gObjectEvents[0]=(struct ObjectEvent){.active=1,.isPlayer=1,.currentCoords={25,25}};
    gObjectEvents[1]=(struct ObjectEvent){.active=1,.localId=100,.spriteId=1,.currentCoords={10,10},.facingDirection=DIR_SOUTH};
    gSprites[1].inUse=1;gSprites[1].data[0]=1;
    sWild.brains[0].generation=1;sForage.actor[0].appetite=900;sOrchard.hunger[0]=901;
    u8 ids[ATLAS_ACTOR_ROSTER_CAPACITY]={1,0,0};
    submerged=TRUE;assert(!LandForage(&sWild.brains[0],&gObjectEvents[1],15,15,25,25));submerged=FALSE;
    sForage.actor[0].interest=1;assert(!LandForage(&sWild.brains[0],&gObjectEvents[1],15,15,25,25));sForage.actor[0].interest=0;
    roster.slots[0].key.species=SPECIES_LITLEO;assert(!LandForage(&sWild.brains[0],&gObjectEvents[1],15,15,25,25));roster.slots[0].key.species=SPECIES_CATERPIE;
    assert(!foodCues[ATLAS_CUE_LEAF] && !foodCues[ATLAS_CUE_LITTER]);
    AtlasBehavior_WorldTick(&roster,25,25,&h,ids,&p);
    AtlasRoam_Next(&p);
    assert(first->mealRest && AtlasRoam_MealRemaining(&p,first)==144);
    assert(sForage.actor[0].appetite==0&&sOrchard.hunger[0]==1&&sLandFood.sites[0].remaining==600);
    assert(foodCues[ATLAS_CUE_LEAF]==1 && !lastFoodSlot && lastFoodX==10 && lastFoodY==10);
    assert(emote[0]==FOLLOWER_EMOTION_HAPPY+1 && sWild.brains[0].rest==144);
    assert(AtlasActor_MakeSpawnKeyLayer(&key,seed,10,11,SPECIES_CATERPIE,34,ATLAS_LAYER_SURFACE));
    struct AtlasTrack *second=AtlasRoam_Attach(&p,&key,10,11);assert(second);second->live=FALSE;sOrchard.hunger[1]=1201;second->wait=0;
    AtlasBehavior_Offscreen(&p,second,&h,10,11,NoStep,NULL);
    assert(sOrchard.hunger[1]==1201&&sLandFood.sites[0].remaining==600);
    AtlasLandFood_Tick(&sLandFood,600);second->wait=0;
    submerged=TRUE;AtlasBehavior_Offscreen(&p,second,&h,10,11,NoStep,NULL);
    assert(sOrchard.hunger[1]==1201&&!sLandFood.sites[0].remaining);submerged=FALSE;second->wait=0;
    AtlasBehavior_Offscreen(&p,second,&h,10,11,NoStep,NULL);
    assert(sOrchard.hunger[1]==1&&sLandFood.sites[0].remaining==600&&second->wait==150);
    assert(foodCues[ATLAS_CUE_LEAF]==1 && !foodCues[ATLAS_CUE_LITTER]); // no detached phantom bite
    puts("PASS actual visible/detached terrestrial adapters, legacy claim priority, species/layer refusal and shared depletion");
}
