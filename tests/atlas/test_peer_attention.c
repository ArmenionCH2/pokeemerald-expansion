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

/* Hunger normally wins over a passing silhouette or ambiguous argument.
 * A timid, healthy animal that actually sees nearby combat should first
 * give one tile of room instead of spending its fresh cue on eating. */
static void ClashMeal(void)
{
    unsigned cases=0;
    for (unsigned temper=AR_TIMID;temper<=AR_BOLD;temper++)
    for (unsigned cue=0;cue<6;cue++)
    {
        AtlasBehavior_LeaveLayer(NULL);AtlasBehavior_ResetFarm();AtlasDuel_Reset();
        memset(&roster,0,sizeof(roster));memset(gObjectEvents,0,sizeof(gObjectEvents));
        memset(gSprites,0,sizeof(gSprites));memset(emote,0,sizeof(emote));
        openField=flower=1;wall=staleRay=closed=0;localWeather=WEATHER_SUNNY;opticOverride=-1;
        BindAt(0,8,10,cue==1?DIR_WEST:DIR_EAST);
        BindAt(1,cue==2?14:cue==5?13:12,10,DIR_WEST);
        BindAt(2,cue==2?15:cue==5?14:13,10,DIR_EAST);
        struct Brain *b=&sWild.brains[0];struct ObjectEvent *a=&gObjectEvents[1];
        b->temper=temper;sForage.actor[0].appetite=900;
        /* An already known real flower, still in stock. Behind-facing
         * observer can remember the flower without seeing the fighters. */
        sForage.x=11;sForage.y=10;sForage.active=TRUE;sForage.idle=240;
        sForage.actor[0].interest=72;
        AtlasCombat_Begin(&sDuel[0],1,2,12,10);
        if (cue==3) sDuel[0].action[0].phase=sDuel[0].action[1].phase=DUEL_IDLE;
        if (cue==4) {opticOverride=ATLAS_OPTIC_UNKNOWN;opticOverrideX=12;opticOverrideY=10;}
        Think(b,a,-8,10,0,20);
        bool urgent=temper==AR_TIMID && (cue==0 || cue==5);
        fprintf(stderr,"clash meal: temper=%u cue=%u notice=%u range=%u intent=%u dir=%u walk=%u hunger=%u interest=%u\n",
                temper,cue,sNearMind[0].kind,sNearMind[0].distance,b->intent.priority,b->intent.direction,b->intent.walk,
                sForage.actor[0].appetite,sForage.actor[0].interest);
        assert(sNearMind[0].kind==(cue==4?PEER_NONE:cue==1?PEER_HEARD_CLASH:cue==3?PEER_SEEN:PEER_SEEN_CLASH));
        assert(sForage.actor[0].appetite==900 && AtlasOrchard_Stock(&sOrchard,11,10));
        assert(!b->fear && !AtlasField_Encounter(0) && !sDuel[0].support.active);
        assert(b->intent.walk);
        if (urgent)
        {
            assert(b->intent.priority==INTENT_ALERT && b->intent.direction==DIR_WEST);
            assert(!sForage.actor[0].interest && emote[0]==FOLLOWER_EMOTION_SURPRISE+1);
            // Actual one-tile change in the host fixture, then next free
            // decision after warning ends; no forced long-lived flee state.
            a->currentCoords.x=a->previousCoords.x=7;
            a->facingDirection=DIR_EAST;
            AtlasCombat_End(&sDuel[0]);
            Think(b,a,-7,10,0,20);
            assert(b->intent.priority==INTENT_FORAGE && b->intent.direction==DIR_EAST && b->intent.walk);
        }
        else assert(b->intent.priority==INTENT_FORAGE && b->intent.direction==DIR_EAST);
        cases++;
    }
    assert(cases==18);
    AtlasBehavior_LeaveLayer(NULL);AtlasBehavior_ResetFarm();AtlasDuel_Reset();
    memset(&roster,0,sizeof(roster));memset(gObjectEvents,0,sizeof(gObjectEvents));memset(gSprites,0,sizeof(gSprites));
    flower=0;opticOverride=-1;

    /* An immediate environmental meal must likewise remain available when
     * a timid resident gives a beat to a real clash. It cannot walk here;
     * brace instead of clipping through terrain, and eat once the conflict
     * has gone. This controlled blocked step is separate from native motion. */
    BindAt(0,10,10,DIR_EAST);BindAt(1,12,10,DIR_WEST);BindAt(2,13,10,DIR_EAST);
    landCover=landCoverY=10;closed=1;
    unsigned seed=1;
    for (;seed<1024;seed++) {
        AtlasLandFood_SetWorld(&sLandFood,seed,34);
        if (AtlasLandFood_Kind(&sLandFood,10,10,0,6)==ATLAS_LAND_FOOD_LEAF) break;
    }
    assert(seed<1024 && AtlasActor_MakeSpawnKey(&roster.slots[0].key,seed,10,10,SPECIES_CATERPIE,34));
    sWild.brains[0].temper=AR_TIMID;sForage.actor[0].appetite=900;
    memset(foodCues,0,sizeof(foodCues));
    AtlasCombat_Begin(&sDuel[0],1,2,12,10);
    Think(&sWild.brains[0],&gObjectEvents[1],-10,10,0,20);
    assert(sNearMind[0].kind==PEER_SEEN_CLASH && sWild.brains[0].intent.direction==DIR_EAST
        && !sWild.brains[0].intent.walk && sWild.brains[0].intent.priority==INTENT_ALERT);
    assert(sForage.actor[0].appetite==900 && !foodCues[ATLAS_CUE_LEAF] && !sLandFood.sites[0].remaining);
    AtlasCombat_End(&sDuel[0]);closed=0;
    Think(&sWild.brains[0],&gObjectEvents[1],-10,10,0,20);
    assert(!sForage.actor[0].appetite && foodCues[ATLAS_CUE_LEAF]==1 && sLandFood.sites[0].remaining==600);
    Think(&sWild.brains[0],&gObjectEvents[1],-10,10,0,20);
    assert(foodCues[ATLAS_CUE_LEAF]==1 && sLandFood.sites[0].remaining==600);
    puts("PASS 18 clash/meal priority controls; blocked step braces and leaves leaf stock, one meal after conflict");
}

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
    ClashMeal();
    puts("PASS peer awareness: 30-tile reciprocal sight, 31 rejected; live/actorless, mixed layers, cover, stale and directional sound");
    return 0;
}
