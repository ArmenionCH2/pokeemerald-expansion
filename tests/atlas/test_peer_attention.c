/* Production field adapter with sparse terrain/objects mocked. Native combat
 * qualification is independent. These inputs never grant encounters or bonds. */
#include "behavior_fixture.h"

static void BindAt(unsigned i,int x,int y,u8 face)
{
    struct AtlasActorAdmissionSlot *s=&roster.slots[i];
    unsigned j=i+1;
    *s=(struct AtlasActorAdmissionSlot){.generation=i+1,.localId=100+i,.state=ATLAS_ACTOR_LIVE,
            .bound=TRUE,.binding={.objectEventId=j,.spriteId=j}};
    assert(AtlasActor_MakeSpawnKey(&s->key,0,x,y,SPECIES_PIKACHU,34));
    gObjectEvents[j]=(struct ObjectEvent){.active=1,.localId=100+i,.spriteId=j,
                         .currentCoords={x,y},.previousCoords={x,y},.facingDirection=face};
    gSprites[j].inUse=TRUE;gSprites[j].data[0]=j;
    sWild.brains[i].generation=s->generation;
}
static struct AtlasTrack *Put(struct AtlasRoam *p,int x,int y,unsigned layer)
{
    struct AtlasActorSpawnKey k;
    assert(AtlasActor_MakeSpawnKeyLayer(&k,0,x,y,SPECIES_PIKACHU,34,layer));
    struct AtlasTrack *t=AtlasRoam_Attach(p,&k,x,y);assert(t);t->live=FALSE;return t;
}
static bool8 Stop(const struct AtlasTrack *t,s32 x,s32 y,bool8 trail,void *v){return FALSE;}

int main(void)
{
    struct ObjectEvent *a=&gObjectEvents[1];
    BindAt(0,2,11,DIR_EAST);BindAt(1,32,11,DIR_WEST);
    openField=1;
    // Bi-directional, outside a whole 15-tile screen, and independent of player/camera.
    assert(NativeNoticed(0,a,2,11)==PEER_SEEN);
    assert(sNearMind[0].bearing==DIR_EAST && sNearMind[0].distance==30);
    assert(NativeNoticed(1,&gObjectEvents[2],32,11)==PEER_SEEN && sNearMind[1].distance==30);
    assert(!NativeNoticed(0,a,2,11)); // don't re-alert continuously
    struct Relation *r=AtlasRelations_Find(&sRelations,0,1);assert(!r || (!r->calm && !r->wary));
    assert(!AtlasField_Encounter(0) && !AtlasField_Encounter(1));
    // Beyond range, cover and unknown data are not evidence.
    sNearMind[0]=(struct PeerMind){0};gObjectEvents[2].currentCoords.x++;assert(!NativeNoticed(0,a,2,11));
    gObjectEvents[2].currentCoords.x--;wall=1;assert(!NativeNoticed(0,a,2,11));
    wall=0;staleRay=1;assert(!NativeNoticed(0,a,2,11));staleRay=0;
    localWeather=WEATHER_FOG_HORIZONTAL;assert(!NativeNoticed(0,a,2,11));localWeather=WEATHER_SUNNY;
    a->facingDirection=DIR_WEST;assert(!NativeNoticed(0,a,2,11));a->facingDirection=DIR_EAST;
    roster.slots[1].key.layer=ATLAS_LAYER_UNDERWATER;assert(!NativeNoticed(0,a,2,11));
    roster.slots[1].key.layer=ATLAS_LAYER_SURFACE;

    // During native warning, hear a source behind and through *some* cover,
    // then turn for an independent visible recognition; never leak heard range.
    gObjectEvents[2].currentCoords.x=14;
    BindAt(2,16,11,DIR_WEST);a->facingDirection=DIR_WEST;
    sDuel[0]=(struct AtlasDuel){.active=1,.pair={{.slot=1,.generation=2},{.slot=2,.generation=3}},
                  .action={{.phase=DUEL_WARNING,.remaining=30},{.phase=DUEL_IDLE}}};
    wall=1;assert(NativeNoticed(0,a,2,11)==PEER_HEARD_CLASH && !sNearMind[0].distance);
    assert(NoticeAction(0,a,PEER_HEARD_CLASH));
    assert(sWild.brains[0].intent.direction==DIR_EAST && !sWild.brains[0].intent.walk);
    a->facingDirection=DIR_EAST;assert(!NativeNoticed(0,a,2,11));
    wall=0;assert(NativeNoticed(0,a,2,11)==PEER_SEEN_CLASH && sNearMind[0].distance==12);
    assert(!AtlasCombat_Contains(sDuel,0) && !sDuel[0].support.active);
    memset(sNearMind,0,sizeof(sNearMind));staleRay=1;assert(!NativeNoticed(0,a,2,11));staleRay=0;
    sDuel[0]=(struct AtlasDuel){0};

    // Native notices an actorless resident. Same surface resident notices a
    // different actorless resident at 30 even with ZERO native sprites.
    struct AtlasRoam pool={0};
    struct AtlasTrack *b=Put(&pool,32,11,ATLAS_LAYER_SURFACE);
    struct AtlasTrack *c=Put(&pool,2,11,ATLAS_LAYER_SURFACE);
    roster.slots[1].state=roster.slots[2].state=ATLAS_ACTOR_EMPTY;sSensingPool=&pool;
    assert(NativeNoticed(0,a,2,11)==PEER_SEEN && sNearMind[0].distance==30);
    roster.slots[0].state=ATLAS_ACTOR_EMPTY;sSensingPool=NULL;
    AtlasBehavior_RecordFacing(1,DIR_WEST);AtlasBehavior_RecordFacing(2,DIR_EAST);
    AtlasBehavior_Offscreen(&pool,b,NULL,32,11,Stop,NULL);
    AtlasBehavior_Offscreen(&pool,c,NULL,2,11,Stop,NULL);
    assert(((sFieldMind[0].flags>>3)&3)==PEER_SEEN && (sFieldMind[0].flags&7)==DIR_WEST);
    assert(((sFieldMind[1].flags>>3)&3)==PEER_SEEN && (sFieldMind[1].flags&7)==DIR_EAST);
    // Leaving the ready window never freezes the attention clock indefinitely.
    for(unsigned i=0;i<4;i++)AtlasBehavior_Offscreen(&pool,c,NULL,-100,11,Stop,NULL);
    assert(!((sFieldMind[1].flags>>3)&3));
    AtlasBehavior_NewResident(1);AtlasBehavior_NewResident(2);AtlasBehavior_RecordFacing(2,DIR_EAST);
    b->layer=ATLAS_LAYER_UNDERWATER;AtlasBehavior_Offscreen(&pool,c,NULL,2,11,Stop,NULL);
    assert(!((sFieldMind[1].flags>>3)&3));b->layer=ATLAS_LAYER_SURFACE;
    wall=1;AtlasBehavior_Offscreen(&pool,c,NULL,2,11,Stop,NULL);assert(!((sFieldMind[1].flags>>3)&3));wall=0;
    // Attached vs detached is bookkeeping, not a new species or a fake memory.
    AtlasBehavior_LeaveLayer(NULL);assert(!sFieldMind[1].flags && !sNearMind[0].ttl);
    assert(!AtlasSight_InRange(31,0) && !AtlasSight_InRange(22,22) && AtlasSight_InRange(21,21));
    puts("PASS peer awareness: 30-tile reciprocal sight, 31 rejected; live/actorless, mixed layers, cover, stale and directional sound");
    return 0;
}
