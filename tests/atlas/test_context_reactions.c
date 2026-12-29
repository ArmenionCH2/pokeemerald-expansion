/* Exercise the field adapter, not a model of what its answers ought to be.
 * Terrain, exact starting vitals and NPC placement are controlled inputs. */
#include "behavior_fixture.h"

static void Reset(void)
{
    AtlasBehavior_LeaveLayer(NULL); AtlasBehavior_ResetFarm(); AtlasDuel_Reset();
    memset(&roster,0,sizeof(roster)); memset(gObjectEvents,0,sizeof(gObjectEvents));
    memset(gSprites,0,sizeof(gSprites)); memset(emote,0,sizeof(emote));
    wall=closed=localWeather=staleRay=submerged=0; openField=1; opticOverride=-1;
    longitude=17; gObjectEvents[0].currentCoords.x=17; gObjectEvents[0].currentCoords.y=10;
}

static void Actor(unsigned i,int x,int y,int face)
{
    struct AtlasActorAdmissionSlot *s=&roster.slots[i];
    *s=(struct AtlasActorAdmissionSlot){.generation=i+1,.localId=100+i,.state=ATLAS_ACTOR_LIVE,
                         .bound=TRUE,.binding={.objectEventId=i+1,.spriteId=i+1}};
    assert(AtlasActor_MakeSpawnKey(&s->key,0,x,y,SPECIES_PIKACHU,34));
    gObjectEvents[i+1]=(struct ObjectEvent){.active=1,.localId=100+i,.spriteId=i+1,
                    .currentCoords={x,y},.previousCoords={x,y},.facingDirection=face};
    gSprites[i+1].inUse=TRUE; gSprites[i+1].data[0]=i+1; sWild.brains[i].generation=s->generation;
}

static void SetHP(unsigned i,unsigned hp)
{
    if (hp<ATLAS_FIELD_MAX_HP) assert(AtlasDuel_Hit(&roster.slots[i].key,ATLAS_FIELD_MAX_HP-hp));
}

static void Senses(void)
{
    Reset(); Actor(0,17,16,DIR_WEST); Actor(1,18,16,DIR_EAST); Actor(2,9,16,DIR_EAST);
    SetHP(0,0); AtlasField_InjuryCue(0,1,ATLAS_ACTOR_ROSTER_CAPACITY,FALSE);
    assert(sDanger.age && !sDanger.voiced);
    opticOverrideX=17; opticOverrideY=16;
    unsigned comparisons=0;
    for (unsigned cover=0;cover<2;cover++)
    {
        opticOverride=cover?ATLAS_OPTIC_COVER:ATLAS_OPTIC_OPEN;
        for (int dx=-12;dx<=12;dx++) for (int dy=-12;dy<=12;dy++)
        {
            unsigned d=Distance(dx,dy);
            if (!d || d>12) continue;
            for (unsigned face=DIR_SOUTH;face<=DIR_EAST;face++)
            {
                struct PeerObserver o={17-dx,16-dy,face,ATLAS_LAYER_SURFACE,0};
                struct PeerCue peer={0};
                SamplePeer(&peer,&o,17,16,FALSE,0);
                struct PeerCue wound=SenseDanger(&o,&roster.slots[2].key,o.x,o.y,0);
                assert((wound.kind==DANGER_SIGHT)==(peer.kind==PEER_SEEN));
                comparisons++;
            }
        }
    }
    assert(comparisons==2496);
    struct ObjectEvent *a=&gObjectEvents[3], *victim=&gObjectEvents[1];
    // A death or pose is not an actual step. A moving, conscious victim can be seen.
    victim->singleMovementActive=1; victim->previousCoords.x=16;
    assert(!DangerNative(2,a,9,16) && !sDanger.relayed);
    AtlasDuel_Reset(); ClearDanger(); SetHP(0,5); AtlasField_InjuryCue(0,1,ATLAS_ACTOR_ROSTER_CAPACITY,TRUE);
    assert(DangerNative(2,a,9,16) && sDangerNative[2].cue==DANGER_SIGHT && sDanger.relayed);
    // The same victim stationary is a voice, not a known identity.
    victim->previousCoords=victim->currentCoords; sDangerNative[2]=(struct DangerMind){0};
    assert(DangerNative(2,a,9,16) && sDangerNative[2].cue==DANGER_CRY);
    for (int dist=1;dist<=5;dist++) for (int at=0;at<=dist;at++)
    {
        a->currentCoords.x=17-dist; opticOverrideX=17-dist+at; opticOverride=ATLAS_OPTIC_UNKNOWN;
        struct PeerObserver o={a->currentCoords.x,16,DIR_EAST,0,0}; struct PeerCue peer={0};
        SamplePeer(&peer,&o,17,16,TRUE,2);
        assert(!peer.kind && !HearNativeStep(a,dist,0,TRUE));
        sWild.brains[2].sight=sWild.brains[2].fear=sForage.actor[2].evidence=0;
        for (unsigned k=0;k<4;k++) Think(&sWild.brains[2],a,dist,0,17,16);
        assert(!sWild.brains[2].sight);
        if (at) {
            opticOverride=ATLAS_OPTIC_SOLID;
            assert(HearNativeStep(a,dist,0,TRUE)==(dist<5));
        }
    }
}

// A familiar call may reach a listener who is facing away. Distance is a
// maximum, not a substitute for the availability of the intervening terrain.
static void VoiceAcoustics(void)
{
    unsigned mismatch[5]={0},cases=0,positive=0;
    for (int kind=ATLAS_CALL_ALARM;kind<=ATLAS_CALL_FOOD;kind++)
    for (int dist=1;dist<=6;dist++)
    for (int face=DIR_SOUTH;face<=DIR_EAST;face++)
    for (int terrain=0;terrain<5;terrain++)
    {
        Reset(); Actor(0,12,12,DIR_WEST); Actor(1,12+dist,12,face);
        AtlasRelations_Write(&sRelations,1,0)->calm=FAMILIAR;
        enum {OPEN, WALL, UNKNOWN_MIDDLE, UNKNOWN_CALLER, UNKNOWN_LISTENER};
        opticOverride=terrain==OPEN?ATLAS_OPTIC_OPEN:terrain==WALL?ATLAS_OPTIC_SOLID:ATLAS_OPTIC_UNKNOWN;
        opticOverrideX=terrain==UNKNOWN_CALLER?12:terrain==UNKNOWN_LISTENER?12+dist:12+(dist+1)/2;
        opticOverrideY=12;
        AtlasField_CallPeers(0,kind,24);
        bool reached=AtlasCalls_Peek(&sCalls,AtlasField_Voice(0),AtlasField_Voice(1),kind)!=0;
        bool expected=dist<=5 && (terrain==OPEN || (terrain==WALL && dist<5));
        if (reached!=expected) mismatch[terrain]++;
        positive+=reached; cases++;
    }
    fprintf(stderr,"Voice emission: %u cases, %u audible; mismatches open=%u wall=%u unknown-middle=%u unknown-caller=%u unknown-listener=%u\n",
            cases,positive,mismatch[0],mismatch[1],mismatch[2],mismatch[3],mismatch[4]);
    assert(cases==600 && positive==180 && !(mismatch[0]+mismatch[1]+mismatch[2]+mismatch[3]+mismatch[4]));
    // Fixing the terrain after emission cannot resurrect an unheard prior
    // event. A *new* call can then be heard even when the listener faces away.
    Reset(); Actor(0,12,12,DIR_WEST); Actor(1,16,12,DIR_EAST);
    AtlasRelations_Write(&sRelations,1,0)->calm=FAMILIAR;
    opticOverrideX=14; opticOverrideY=12; opticOverride=ATLAS_OPTIC_UNKNOWN;
    AtlasField_CallPeers(0,ATLAS_CALL_ALARM,24);
    opticOverride=ATLAS_OPTIC_OPEN;
    assert(!HearAlarm(1,&gObjectEvents[2]));
    AtlasField_CallPeers(0,ATLAS_CALL_ALARM,24);
    assert(HearAlarm(1,&gObjectEvents[2]) && !HearAlarm(1,&gObjectEvents[2]));
}

/* One real tile step can switch a dominant bearing at the diagonal.
 * No new voice is emitted. Two listeners remember distinct directions. */
static void RememberedVoices(void)
{
    unsigned cases=0,bad=0;
    for(int kind=ATLAS_CALL_ALARM;kind<=ATLAS_CALL_FOOD;kind++)
    for(int face=DIR_SOUTH;face<=DIR_EAST;face++)
    {
        Reset();
        Actor(0,14,13,DIR_SOUTH); Actor(1,13,12,face); Actor(2,16,13,face);
        AtlasRelations_Write(&sRelations,1,0)->calm=FAMILIAR;
        AtlasRelations_Write(&sRelations,2,0)->calm=FAMILIAR;
        AtlasField_CallPeers(0,kind,36);
        // Listener one's pre-call bearing is south (diagonal); move the
        // speaker east one tile: its *current* bearing becomes east.
        gObjectEvents[1].currentCoords.x++;
        AtlasCalls_Tick(&sCalls);
        bool reacted=HearSignal(1,&gObjectEvents[2],kind);
        bool other=HearSignal(2,&gObjectEvents[3],kind);
        if(!reacted || !other || sWild.brains[1].intent.direction!=DIR_SOUTH
           || sWild.brains[2].intent.direction!=DIR_WEST
           || sWild.brains[1].intent.walk || sWild.brains[2].intent.walk)bad++;
        assert(!HearSignal(1,&gObjectEvents[2],kind));
        cases++;
    }
    fprintf(stderr,"Delayed familiar voice: %u one-tile changes, %u wrong reactions\n",cases,bad);
    assert(cases==20 && !bad);
    Reset(); Actor(0,14,13,DIR_EAST); Actor(1,13,12,DIR_WEST);
    AtlasRelations_Write(&sRelations,1,0)->calm=FAMILIAR;
    AtlasField_CallPeers(0,ATLAS_CALL_ALARM,36);
    gObjectEvents[1].currentCoords.x++;
    AtlasField_CallPeers(0,ATLAS_CALL_FOOD,36); // cannot overwrite an alarm
    assert(HearSignal(1,&gObjectEvents[2],ATLAS_CALL_ALARM));
    assert(sWild.brains[1].intent.direction==DIR_SOUTH);
    AtlasField_CallPeers(0,ATLAS_CALL_ALARM,36); // new real call at new place
    assert(HearSignal(1,&gObjectEvents[2],ATLAS_CALL_ALARM));
    assert(sWild.brains[1].intent.direction==DIR_EAST);
    AtlasField_CallPeers(0,ATLAS_CALL_ALARM,1);
    AtlasCalls_Tick(&sCalls);
    assert(!HearSignal(1,&gObjectEvents[2],ATLAS_CALL_ALARM));
    AtlasField_CallPeers(0,ATLAS_CALL_ALARM,36);
    roster.slots[1].generation++;
    sWild.brains[1].generation++;
    assert(!HearSignal(1,&gObjectEvents[2],ATLAS_CALL_ALARM));
    Reset(); Actor(0,13,12,DIR_EAST); Actor(1,13,17,DIR_SOUTH);
    AtlasRelations_Write(&sRelations,1,0)->calm=FAMILIAR;
    AtlasField_CallPeers(0,ATLAS_CALL_ALARM,36);
    gObjectEvents[1].currentCoords.y--; // out of earshot only AFTER hearing it
    assert(HearSignal(1,&gObjectEvents[2],ATLAS_CALL_ALARM));
    assert(sWild.brains[1].intent.direction==DIR_NORTH);
    AtlasField_CallPeers(0,ATLAS_CALL_ALARM,36); // a fresh distant voice cannot be heard
    assert(!HearSignal(1,&gObjectEvents[2],ATLAS_CALL_ALARM));
    Reset(); Actor(0,14,13,DIR_EAST); Actor(1,13,12,DIR_WEST);
    AtlasRelations_Write(&sRelations,1,0)->calm=FAMILIAR;
    AtlasField_CallPeers(0,ATLAS_CALL_ALARM,36);
    roster.slots[0].generation++;sWild.brains[0].generation++;
    assert(!HearSignal(1,&gObjectEvents[2],ATLAS_CALL_ALARM));
}

static void HelpBearing(void)
{
    Reset(); Actor(0,14,13,DIR_EAST); Actor(1,14,12,DIR_WEST); Actor(2,13,12,DIR_WEST);
    sWild.brains[2].temper=AR_STEADY;
    AtlasRelations_Write(&sRelations,2,0)->calm=FAMILIAR;
    struct AtlasDuel *duel=&sDuel[0];
    AtlasCombat_Begin(duel,0,1,14,13);
    duel->elapsed=ATLAS_WARNING;
    AtlasField_CallPeers(0,ATLAS_CALL_HELP,36);
    gObjectEvents[1].currentCoords.x++;
    struct ObjectEvent *pair[]={&gObjectEvents[1],&gObjectEvents[2]};
    assert(!Supporter(duel,&roster,pair));
    assert(sWild.brains[2].intent.direction==DIR_SOUTH && !sWild.brains[2].intent.walk);
    assert(!duel->support.active); // it heard help, not a target lock
    gObjectEvents[3].facingDirection=DIR_EAST;
    assert(Supporter(duel,&roster,pair)==&gObjectEvents[3] && duel->support.active);
}

static void Affiliation(void)
{
    const unsigned health[]={0,1,12},range[]={2,4,5};
    unsigned cases=0;
    for (unsigned a=0;a<3;a++) for (unsigned b=0;b<3;b++)
    for (unsigned d=0;d<3;d++) for (unsigned block=0;block<2;block++)
    for (unsigned freeze=0;freeze<2;freeze++) for (unsigned mood=0;mood<3;mood++)
    {
        Reset(); Actor(0,10,10,DIR_EAST); Actor(1,10+range[d],10,DIR_WEST);
        wall=block; gObjectEvents[2].frozen=freeze; sWild.brains[0].temper=sWild.brains[1].temper=mood;
        SetHP(0,health[a]); SetHP(1,health[b]);
        for (unsigned n=0;n<FAMILIAR;n++) { ObservePeers(0,&gObjectEvents[1]); ObservePeers(1,&gObjectEvents[2]); }
        bool can=health[a]>ATLAS_FIELD_INJURY && health[b]>ATLAS_FIELD_INJURY && range[d]<=4 && !block && !freeze;
        assert((AtlasField_Calm(0,1)==FAMILIAR)==can && (AtlasField_Calm(1,0)==FAMILIAR)==can);
        PeerAction(&sWild.brains[0],&gObjectEvents[1],FALSE);
        assert((emote[0]==FOLLOWER_EMOTION_MUSIC+1)==can);
        cases++;
    }
    assert(cases==324);
    for (int x=10;x<=12;x++) {
        Reset(); Actor(0,10,10,DIR_EAST); Actor(1,12,10,DIR_WEST);
        opticOverride=ATLAS_OPTIC_UNKNOWN; opticOverrideX=x; opticOverrideY=10;
        for (unsigned n=0;n<FAMILIAR;n++) ObservePeers(0,&gObjectEvents[1]);
        assert(!AtlasField_Calm(0,1)); // no learning through an unknown path
        struct Relation *known=AtlasRelations_Write(&sRelations,0,1);
        known->calm=FAMILIAR; known->greet=1;
        assert(!PeerAction(&sWild.brains[0],&gObjectEvents[1],FALSE));
        assert(known->calm==FAMILIAR && known->greet && !emote[0]);
    }
    Reset(); Actor(0,10,10,DIR_EAST); Actor(1,12,10,DIR_WEST);
    struct Relation *bond=AtlasRelations_Write(&sRelations,0,1);
    bond->calm=FAMILIAR; bond->greet=1;
    sRetreat[1].remaining=18;
    assert(!PeerAction(&sWild.brains[0],&gObjectEvents[1],FALSE));
    sRetreat[1].remaining=0; SetHP(1,0); ObservePeers(0,&gObjectEvents[1]);
    assert(!PeerAction(&sWild.brains[0],&gObjectEvents[1],FALSE) && !emote[0] && bond->calm==FAMILIAR && bond->greet);
}

static bool8 Permit(const struct AtlasTrack *t,s32 x,s32 y,bool8 trail,void *context)
{ return *(const bool8 *)context; }

static void Recovery(bool8 moving)
{
    Reset();
    struct AtlasRoam pool={0}; struct AtlasActorSpawnKey k;
    assert(AtlasActor_MakeSpawnKeyLayer(&k,0,14,14,SPECIES_PIKACHU,34,ATLAS_LAYER_SURFACE));
    struct AtlasTrack *resident=AtlasRoam_Attach(&pool,&k,14,14); assert(resident); resident->live=0;
    struct AtlasActorSpawnKey key=AtlasRoam_Key(&pool,resident);
    assert(AtlasDuel_Hit(&key,7)); unsigned first=0,moves=0,steps=0;
    for (unsigned frame=1;frame<=1200;frame++)
    {
        struct AtlasTrack *t=AtlasRoam_Next(&pool);
        if (t && !t->live) {
            s32 x=t->x,y=t->y;
            AtlasBehavior_Offscreen(&pool,t,NULL,15,14,Permit,&moving);
            if (t->x!=x || t->y!=y) { steps++; moves++; }
        }
        if (frame%60==0) {
            struct AtlasVitals before=AtlasDuel_Health(&key);
            AtlasDuel_Second(); struct AtlasVitals after=AtlasDuel_Health(&key);
            if (steps) assert(before.hp==after.hp && before.progress==after.progress);
            if (!first && after.hp>5) first=frame;
            steps=0;
        }
    }
    assert(moves==(moving?6u:0u) && first==(moving?480u:360u) && AtlasDuel_Health(&key).hp==(moving?7:8));
}

int main(void)
{
    Senses(); VoiceAcoustics(); RememberedVoices(); HelpBearing(); Affiliation(); Recovery(FALSE); Recovery(TRUE);
    puts("PASS: 2,496 stationary sight comparisons; real movement/distress, streamed path/source/origin, 324 social contexts, earned memory and 20-second detached recovery controls.");
}
