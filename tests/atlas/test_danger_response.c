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

static bool8 Allow(const struct AtlasTrack *t,s32 x,s32 y,bool8 trail,void *v){return !closed;}
static void Incident(void)
{
    ClearDanger(); AtlasField_InjuryCue(0,1,ATLAS_ACTOR_ROSTER_CAPACITY,TRUE);assert(!sDanger.age); // no wounded actor, no cue
    assert(AtlasDuel_Hit(&roster.slots[0].key,3));AtlasField_InjuryCue(0,1,ATLAS_ACTOR_ROSTER_CAPACITY,TRUE);assert(!sDanger.age);
    assert(AtlasDuel_Hit(&roster.slots[0].key,4));AtlasField_InjuryCue(0,1,ATLAS_ACTOR_ROSTER_CAPACITY,TRUE);assert(sDanger.age==DANGER_WINDOW);
}
int main(void)
{
    longitude=10;gObjectEvents[0].currentCoords.x=10;gObjectEvents[0].currentCoords.y=10;
    openField=1;
    BindAt(0,12,10,DIR_WEST); BindAt(1,13,10,DIR_EAST); BindAt(2,7,10,DIR_EAST);
    Incident();
    struct ObjectEvent *a=&gObjectEvents[3];struct Brain *b=&sWild.brains[2];
    b->temper=AR_TIMID;
    assert(DangerNative(2,a,7,10));assert(sDangerNative[2].cue==DANGER_SIGHT && sDangerNative[2].reaction==DANGER_GIVE_ROOM);
    assert(b->intent.direction==DIR_WEST && b->intent.walk && sDanger.relayed && sDanger.relayX==7);
    assert(!DangerNative(2,a,7,10));assert(!AtlasField_Encounter(2) && AtlasDuel_Health(&roster.slots[2].key).hp==12);
    unsigned age=sDanger.age;AtlasField_InjuryCue(0,1,ATLAS_ACTOR_ROSTER_CAPACITY,TRUE);assert(sDanger.age==age && sDangerNative[2].cue==DANGER_SIGHT);
    a->facingDirection=DIR_WEST;sDangerNative[2]=(struct DangerMind){0};b->intent=(struct AtlasIntent){0};b->temper=AR_BOLD;
    assert(DangerNative(2,a,7,10));assert(sDangerNative[2].cue==DANGER_CRY && sDangerNative[2].reaction==DANGER_WATCH && !b->intent.walk);
    sDangerNative[2]=(struct DangerMind){0};b->intent=(struct AtlasIntent){0};a->facingDirection=DIR_EAST;b->temper=AR_TIMID;closed=1;
    assert(DangerNative(2,a,7,10));assert(sDangerNative[2].reaction==DANGER_BRACE && !b->intent.walk);closed=0;
    sDangerNative[2]=(struct DangerMind){0};b->intent=(struct AtlasIntent){0};wall=1;assert(DangerNative(2,a,7,10) && sDangerNative[2].cue==DANGER_CRY);wall=0;
    sDangerNative[2]=(struct DangerMind){0};b->intent=(struct AtlasIntent){0};staleRay=1;assert(!DangerNative(2,a,7,10));staleRay=0;
    // An injured stranger is never recognized after the native slot is reused.
    roster.slots[0].generation++;a->facingDirection=DIR_EAST;assert(DangerNative(2,a,7,10) && sDangerNative[2].cue==DANGER_CRY);
    roster.slots[0].generation--;sDangerNative[2]=(struct DangerMind){0};b->intent=(struct AtlasIntent){0};
    // An earned bond can change the decision for a steady witness who actually
    // sees a familiar injured resident. The very same close stranger gives room.
    a->currentCoords.x=8;a->facingDirection=DIR_EAST;b->temper=AR_STEADY;
    sDangerNative[2]=(struct DangerMind){0};b->intent=(struct AtlasIntent){0};
    assert(DangerNative(2,a,8,10) && sDangerNative[2].reaction==DANGER_GIVE_ROOM);
    AtlasRelations_Write(&sRelations,2,0)->calm=FAMILIAR;
    sDangerNative[2]=(struct DangerMind){0};b->intent=(struct AtlasIntent){0};
    assert(DangerNative(2,a,8,10) && sDangerNative[2].reaction==DANGER_WATCH && !b->intent.walk);
    // A previous bond does not override current wariness in either simulation tier.
    AtlasRelations_Write(&sRelations,2,0)->wary=MEMORY_TURNS;
    sDangerNative[2]=(struct DangerMind){0};b->intent=(struct AtlasIntent){0};
    assert(DangerNative(2,a,8,10) && sDangerNative[2].reaction==DANGER_GIVE_ROOM);
    AtlasRelations_Write(&sRelations,2,0)->wary=0;
    a->currentCoords.x=7;
    // An actorless steady observer retrieves the same earned relationship
    // from its bounded directed cache; a stale or absent bond cannot help.
    struct AtlasRoam bonded={.version=34};struct AtlasTrack *patient=Put(&bonded,12,10,0);patient->live=TRUE;
    int fx=0,fy=0;struct AtlasActorSpawnKey bk;
    for(int yy=8;yy<=12 && !fx;yy++)for(int xx=9;xx<=11;xx++){
        assert(AtlasActor_MakeSpawnKey(&bk,0,xx,yy,SPECIES_PIKACHU,34));
        if (Distance(xx-12,yy-10)<=4 && ResidentTemper(&bk,ResidentHash(&bk))==AR_STEADY){fx=xx;fy=yy;break;}
    }
    assert(fx);
    struct AtlasTrack *friend=Put(&bonded,fx,fy,0);AtlasBehavior_RecordFacing(2,DIR_EAST);
    struct AtlasBonds history={.bound={1,0,0}};
    assert(DangerDetached(&bonded,friend,fx,fy,&history,Allow,NULL) && (friend->x!=fx || friend->y!=fy));
    sFieldMind[1].danger=0;friend->x=fx;friend->y=fy;AtlasBehavior_RecordFacing(2,DIR_EAST);
    for(unsigned j=0;j<FAMILIAR;j++)AtlasBonds_Observe(&history,2,1);
    assert(DangerDetached(&bonded,friend,fx,fy,&history,Allow,NULL) && friend->x==fx && friend->y==fy);
    // A physically accepted danger step is exertion; merely turning or
    // bracing in the very same scene is not. Keep the wound for both checks.
    for(unsigned j=0;j<ATLAS_BOND_LIMIT;j++)
        if(history.entries[j].observer==2 && history.entries[j].peer==1) history.entries[j].memory.wary=MEMORY_TURNS;
    assert(AtlasDuel_Hit(&bk,3)); AtlasDuel_Second(); // consume damage's own busy second
    unsigned progress=AtlasDuel_Health(&bk).progress;
    for(unsigned blocked=0;blocked<=1;blocked++) {
        closed=blocked; sFieldMind[1].danger=0; friend->x=fx; friend->y=fy; friend->wait=0;
        AtlasBehavior_RecordFacing(2,DIR_EAST);
        AtlasBehavior_Offscreen(&bonded,friend,&history,fx,fy,Allow,NULL);
        assert(sFieldMind[1].danger==DANGER_SIGHT);
        assert((friend->x!=fx || friend->y!=fy)==!blocked);
        AtlasDuel_Second(); assert(AtlasDuel_Health(&bk).progress==progress+blocked);
    }
    closed=0;
    AtlasBehavior_NewResident(2);
    // A crowd of independent residents: occluded or behind observers hear only
    // a bearing; some observe firsthand, others stay out of it. No trainer cue.
    struct AtlasRoam pool={.seed=0,.version=34};
    unsigned positions[][3]={{6,9,DIR_EAST},{9,11,DIR_EAST},{7,12,DIR_WEST},{15,12,DIR_EAST},{22,15,DIR_EAST},
     {31,11,DIR_EAST},{8,8,DIR_EAST},{11,12,DIR_WEST},{5,12,DIR_WEST},{3,12,DIR_EAST},{13,14,DIR_NORTH}};
    unsigned seen=0,heard=0,walked=0,untouched=0,healthy=0;
    for(unsigned i=0;i<11;i++){Put(&pool,positions[i][0],positions[i][1],ATLAS_LAYER_SURFACE);AtlasBehavior_RecordFacing(i+1,positions[i][2]);}
    for(unsigned i=0;i<11;i++)
    {
        struct AtlasTrack *t=&pool.tracks[i];s32 x=t->x,y=t->y;struct AtlasActorSpawnKey key=AtlasRoam_Key(&pool,t);
        AtlasBehavior_Offscreen(&pool,t,NULL,x,y,Allow,NULL);
        seen+=sFieldMind[i].danger==DANGER_SIGHT;heard+=sFieldMind[i].danger==DANGER_CRY;
        walked+=sFieldMind[i].danger && (t->x!=x || t->y!=y);untouched+=!sFieldMind[i].danger;
        healthy+=AtlasDuel_Health(&key).hp==ATLAS_FIELD_MAX_HP;assert(Distance(t->x-x,t->y-y)<=1);
    }
    assert(seen && heard && walked && untouched && healthy==11);
    struct AtlasTrack *t=Put(&pool,1,10,ATLAS_LAYER_SURFACE);unsigned id=t-pool.tracks;
    AtlasBehavior_RecordFacing(id+1,DIR_WEST);
    sDanger.age=DANGER_WINDOW-DANGER_CALL_WINDOW;assert(sDanger.relayAge);
    assert(DangerDetached(&pool,t,1,10,NULL,Allow,NULL));assert(sFieldMind[id].danger==DANGER_RELAY && t->x==1 && t->y==10);
    assert((sFieldMind[id].flags&7)==DIR_EAST && sDanger.relayX==7);
    // Place the listener between the caller and casualty: it orients WEST
    // to the caller at x7, not EAST to the unseen victim at x12.
    struct AtlasTrack *mid=Put(&pool,9,10,ATLAS_LAYER_SURFACE);
    unsigned im=mid-pool.tracks;AtlasBehavior_RecordFacing(im+1,DIR_WEST);
    assert(DangerDetached(&pool,mid,9,10,NULL,Allow,NULL) && sFieldMind[im].danger==DANGER_RELAY);
    assert((sFieldMind[im].flags&7)==DIR_WEST && sDanger.relayX==7);
    struct PeerObserver far={32,32,DIR_SOUTH,ATLAS_LAYER_SURFACE,0};
    struct AtlasActorSpawnKey self=AtlasRoam_Key(&pool,t);assert(!SenseDanger(&far,&self,32,32,0).kind);
    struct PeerObserver submergedObserver={8,11,DIR_EAST,ATLAS_LAYER_UNDERWATER,0};assert(!SenseDanger(&submergedObserver,&self,8,11,0).kind);
    while(sDanger.age) AgeDanger();
    assert(!sDanger.relayAge && !sFieldMind[id].danger && !sDangerNative[2].cue);
    assert(!AtlasField_Encounter(2));
    assert(AtlasDuel_Hit(&roster.slots[0].key,40));AtlasField_InjuryCue(0,1,ATLAS_ACTOR_ROSTER_CAPACITY,FALSE);
    struct PeerObserver behind={7,10,DIR_WEST,ATLAS_LAYER_SURFACE,0};
    assert(!SenseDanger(&behind,&self,7,10,0).kind);behind.face=DIR_EAST;assert(SenseDanger(&behind,&self,7,10,0).kind==DANGER_SIGHT);
    ClearDanger();AtlasField_InjuryCue(0,1,2,FALSE);
    behind.face=DIR_EAST;assert(!SenseDanger(&behind,&roster.slots[2].key,7,10,0).kind); // previous helper is not a bystander
    AtlasBehavior_LeaveLayer(NULL);assert(!sDanger.age);
    printf("PASS: 11 healthy detached residents: %u saw, %u heard a cry, %u gave room, %u had no evidence; collision, layers, silence, stranger identity, one-hop alarm and expiry checked.\n",seen,heard,walked,untouched);
}
