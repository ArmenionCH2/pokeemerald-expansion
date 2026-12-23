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
    puts("PASS visible/detached water meals share stock; wrong layer, species, inaccessible depth, live remote and exact recovery guarded");
    return 0;
}
