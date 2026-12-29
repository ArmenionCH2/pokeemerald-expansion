#include "global.h"
#include "atlas_aquatic.h"
#include "atlas_actor_runtime.h"
#include "atlas_behavior.h"
#include "atlas_duel.h"
#include "atlas_combat_motion.h"
#include "atlas_dodge_motion.h"
#include "atlas_calls.h"
#include "atlas_field_repertoire.h"
#include "atlas_plan.h"
#include "data.h"
#include "follower_helper.h"
#include "atlas_climb.h"
#include "atlas_sight.h"
#include "atlas_swim.h"
#include "event_object_movement.h"
#include "fieldmap.h"
#include "script.h"
#include "sprite.h"
#include "constants/species.h"
#include "constants/event_object_movement.h"
#include "atlas_field_internal.h"
#include "../tools/atlas-rules/rules.h"

bool AtlasCombat_Contains(struct AtlasDuel *duel, unsigned i)
{
    if (!duel->active || i>=ATLAS_ACTOR_ROSTER_CAPACITY) return FALSE;
    unsigned k=duel->pair[1].slot==i;
    return duel->pair[k].slot==i && duel->pair[k].generation==AtlasField_Brain(i)->generation;
}

bool AtlasCombat_Supporting(struct AtlasDuel *duel, unsigned i)
{
    return duel->active && duel->support.active && duel->support.owner.slot==i
        && duel->support.owner.generation==AtlasField_Brain(i)->generation;
}

bool AtlasCombat_CanWithdraw(struct ObjectEvent *a, int dx, int dy)
{
    for (unsigned dir=1; dir<=4; dir++)
        if ((sX[dir]!=dx || sY[dir]!=dy) && AtlasField_Legal(a,dir)) return TRUE;
    return FALSE;
}

void AtlasCombat_BeginContext(struct AtlasDuel *duel, enum AtlasEncounterKind kind, unsigned defender, unsigned challenger, int x, int y)
{
    struct AtlasActorAdmissionRoster *r = AtlasActorRuntime_PeekRoster();
    if (kind>ENCOUNTER_BOUNDARY || !r || defender>=ATLAS_ACTOR_ROSTER_CAPACITY || challenger>=ATLAS_ACTOR_ROSTER_CAPACITY
     || defender==challenger || r->slots[defender].key.layer!=r->slots[challenger].key.layer
     || !AtlasField_Bound(&r->slots[defender]) || !AtlasField_Bound(&r->slots[challenger])) return;
    unsigned slots[2] = {defender,challenger};
    *duel = (struct AtlasDuel){.active=TRUE,.kind=kind};
    // The claimant initiates. A bold challenger answers sooner.
    duel->action[0]=(struct AtlasAction){.phase=DUEL_WARNING,.remaining=ATLAS_WARNING};
    duel->action[1]=(struct AtlasAction){.phase=DUEL_WARNING,
        .remaining=ATLAS_WARNING+(AtlasField_Brain(challenger)->temper==AR_BOLD ? 12 : 24)};
    for (unsigned k=0; k<2; k++)
    {
        unsigned i = slots[k];
        struct ObjectEvent *a = AtlasField_Bound(&r->slots[i]);
        duel->pair[k] = (struct AtlasActorHandle){.slot=i,.generation=r->slots[i].generation};
        duel->learnedPair|=AtlasField_LearnedMoves(r->slots[i].key.species)<<(4*k);
        duel->x[k] = a->currentCoords.x-x;
        duel->y[k] = a->currentCoords.y-y;
        AtlasIntent_Cancel(&AtlasField_Brain(i)->intent);
        if (kind==ENCOUNTER_FOOD) AtlasField_CallPeers(i,ATLAS_CALL_HELP,96);
    }
}

// Preserve the native five-argument food API used by existing game/debug callers.
void AtlasCombat_Begin(struct AtlasDuel *duel,unsigned left,unsigned right,int x,int y)
{
    AtlasCombat_BeginContext(duel,ENCOUNTER_FOOD,left,right,x,y);
}

void AtlasCombat_ReleaseSupport(struct AtlasDuel *duel)
{
    struct AtlasSupport *s=&duel->support;
    if (!s->active) return;
    struct ObjectEvent *a=AtlasBehavior_Owner(s->owner.slot,s->owner.generation);
    if (a)
    {
        AtlasField_Offset(a,0,0);
        AtlasIntent_Cancel(&AtlasField_Brain(s->owner.slot)->intent);
    }
    s->active=FALSE;
    s->lost=TRUE;
}

void AtlasCombat_End(struct AtlasDuel *duel)
{
    for (unsigned k=0; k<2; k++)
    {
        struct AtlasActorHandle h = duel->pair[k];
        struct ObjectEvent *a = AtlasBehavior_Owner(h.slot,h.generation);
        if (!a) continue;
        AtlasField_Offset(a,0,0);
        AtlasIntent_Cancel(&AtlasField_Brain(h.slot)->intent);
        AtlasField_Brain(h.slot)->rest = 60;
    }
    struct AtlasSupport *s=&duel->support;
    if (s->active)
        s->escort=AtlasCalls_Receive(AtlasField_Calls(),duel->pair[s->side],s->owner,ATLAS_CALL_RETREAT);
    for (unsigned k=0;k<2;k++)
    {
        AtlasCalls_Cancel(AtlasField_Calls(),duel->pair[k],ATLAS_CALL_HELP);
        AtlasCalls_Cancel(AtlasField_Calls(),duel->pair[k],ATLAS_CALL_STRIKE);
        AtlasCalls_Cancel(AtlasField_Calls(),duel->pair[k],ATLAS_CALL_RETREAT);
    }
    AtlasCombat_ReleaseSupport(duel);
    duel->active = DUEL_IDLE;
}

static enum AtlasStyle Style(u16 species)
{
    if (AtlasAquatic_Species(species)) return STYLE_WATER;
    switch (species)
    {
    case SPECIES_AZURILL:
    case SPECIES_AZUMARILL:
    case SPECIES_WINGULL:
    case SPECIES_WOOPER:
    case SPECIES_WAILORD:
    case SPECIES_QUAGSIRE:
    case SPECIES_PELIPPER:
    case SPECIES_CORSOLA:
        return STYLE_WATER;
    case SPECIES_GEODUDE:
    case SPECIES_ARON:
    case SPECIES_ROGGENROLA:
    case SPECIES_NOSEPASS:
    case SPECIES_DWEBBLE:
        return STYLE_ROCK;
    default:
        return STYLE_CLOSE;
    }
}

// Quick, healthy native contact fighters retain their running approach. They
// may still cast if a ranged opening survives the usual movement arbitration.
static enum AtlasStyle BattleStyle(unsigned learned,u16 species,u16 rival,
                                   unsigned distance,unsigned hp,bool locomotion)
{
    enum AtlasStyle base=Style(species);
    if (!learned || (locomotion && hp>=10 && GetSpeciesBaseSpeed(species)>=85))
        return base;
    if ((learned&KNOWS_SPARK) && !AtlasField_MoveAffects(FIELD_THUNDER_SHOCK,rival))
        learned&=~KNOWS_SPARK;
    enum AtlasStyle extra=AtlasTactics_LearnedStyle(learned,distance);
    return extra!=STYLE_CLOSE?extra:base;
}

static unsigned PairLearned(const struct AtlasDuel *d,unsigned k)
{
    return (d->learnedPair>>(4*k))&7;
}

// A lead occupies the strip between two parallel lanes. Check both
// edges so a predicted shot cannot cut corners or pass through a bystander.
static bool ShotClear(struct ObjectEvent *a, struct ObjectEvent *other, int dx, int dy, u8 lead)
{
    int x=a->currentCoords.x, y=a->currentCoords.y;
    int sx=sX[lead], sy=sY[lead];
    dx-=sx;
    dy-=sy;
    if (!AtlasField_ClearLane(x,y,dx,dy,a,other)) return FALSE;
    if (!lead) return TRUE;
    return !(sx*dx+sy*dy)
        && AtlasField_ClearLane(x,y,sx,sy,a,other)
        && AtlasField_ClearLane(x+sx,y+sy,dx,dy,a,other)
        && AtlasField_ClearLane(x+dx,y+dy,sx,sy,a,other);
}

// Geometry only. Damage comes exclusively from the helper's own action.
static int Flanker(struct AtlasDuel *duel, struct AtlasActorAdmissionRoster *r, unsigned shooter, unsigned victim,
                   struct ObjectEvent *target, int dx, int dy)
{
    for (unsigned j=0; j<ATLAS_ACTOR_ROSTER_CAPACITY; j++)
    {
        struct AtlasDuel *other=AtlasField_Encounter(j);
        if (AtlasCombat_Contains(duel,j) || (other && other!=duel) || duel->support.lost
         || AtlasField_Calm(j,shooter)<FAMILIAR || AtlasField_Calm(j,victim)>=FAMILIAR
         || AtlasField_Brain(j)->fear || AtlasField_Brain(j)->temper==AR_TIMID
         || AtlasField_Brain(j)->generation!=r->slots[j].generation) continue;
        struct ObjectEvent *ally=AtlasField_Bound(&r->slots[j]);
        if (!ally || ally->singleMovementActive || ally->heldMovementActive || ally->frozen
         || AtlasVitals_Condition(AtlasDuel_Health(&r->slots[j].key))!=ATLAS_ACTIVE) continue;
        int x=ally->currentCoords.x, y=ally->currentCoords.y;
        int ax=x-target->currentCoords.x, ay=y-target->currentCoords.y;
        if (Distance(ax,ay)==1 && ax*dx+ay*dy>0 && AtlasField_Sees(ally,-ax,-ay)
         && AtlasField_ClearLane(x,y,-ax,-ay,ally,target)) return j;
    }
    return -1;
}

static bool Maneuver(struct AtlasDuel *duel, struct ObjectEvent **actors, unsigned k, enum AtlasStyle style, unsigned hp, bool dodge)
{
    struct ObjectEvent *a = actors[k], *other = actors[k^1];
    int dx = other->currentCoords.x-a->currentCoords.x;
    int dy = other->currentCoords.y-a->currentCoords.y;
    int best = -1000;
    u8 choice = DIR_NONE;
    unsigned slot=duel->pair[k].slot, rival=duel->pair[k^1].slot;
    struct AtlasActorAdmissionRoster *r=AtlasActorRuntime_PeekRoster();
    unsigned temper=AtlasField_Brain(slot)->temper;
    bool bold=temper==AR_BOLD;
    // Only react to movement in progress. Previous coordinates may outlive
    // the last completed step and must not count as a fresh approach.
    int oldX=other->previousCoords.x-a->currentCoords.x,oldY=other->previousCoords.y-a->currentCoords.y;
    bool closing=other->singleMovementActive && Distance(oldX-dx,oldY-dy)==1
        && Distance(oldX,oldY)>Distance(dx,dy);
    struct AtlasRangeBand band=AtlasTactics_Range(style,hp,temper==AR_TIMID,closing,
        bold && style==STYLE_WATER && AtlasDuel_Health(&r->slots[rival].key).hp<=9);
    for (unsigned dir=0; dir<=4; dir++)
    {
        int sx=sX[dir], sy=sY[dir];
        if (dodge && (!dir || sx*dx+sy*dy)) continue;
        if (dir && !AtlasField_Legal(a,dir)) continue;
        int d = Distance(duel->x[k]+sx,duel->y[k]+sy);
        if (d>4) continue;
        // Do not walk back into a marked tile while circling for a shot.
        const struct AtlasAction *incoming=&duel->action[k^1];
        if (!dodge && dir && incoming->phase==DUEL_WINDUP
         && sx-dx==incoming->aimX && sy-dy==incoming->aimY) continue;
        int clear = AtlasField_ClearLane(a->currentCoords.x+sx,a->currentCoords.y+sy,dx-sx,dy-sy,a,other);
        int score = AtlasTactics_Score((struct AtlasOption){dx-sx,dy-sy,d,clear},style,band,!dir);
        if (score<=-1000) continue;
        if (duel->kind==ENCOUNTER_FOOD && !dodge && clear && (style!=STYLE_CLOSE || Distance(dx-sx,dy-sy)==1)
         && Flanker(duel, r,slot,rival,other,dx-sx,dy-sy)>=0)
            score+=16;
        // Cautious fighters prefer room to evade beside the firing lane.
        if (!bold && clear && style!=STYLE_CLOSE)
        {
            int x=a->currentCoords.x+sx, y=a->currentCoords.y+sy;
            for (unsigned side=1; side<=4; side++)
                if (!(sX[side]*(dx-sx)+sY[side]*(dy-sy))
                 && AtlasField_ClearLane(x,y,sX[side],sY[side],a,other)
                 && AtlasField_Habitable(a,x+sX[side],y+sY[side]))
                    score+=3;
        }
        if (score>best)
        {
            best=score;
            choice=dir;
        }
    }
    if (!choice) return FALSE;
    unsigned i = duel->pair[k].slot;
    if (!AtlasIntent_Offer(&AtlasField_Brain(i)->intent,
                           dodge ? INTENT_EVADE : INTENT_POSITION, choice, TRUE)) return FALSE;
    AtlasField_Brain(i)->intent.source=INTENT_SOURCE_EXCHANGE;
    // Only a commanded step advances the lock. Unexpected movement cancels
    // the exchange on the next field tick, including a failed reservation.
    duel->x[k] += sX[choice];
    duel->y[k] += sY[choice];
    return TRUE;
}

// Combat repositioning spends otherwise idle beats. A committed cast, stagger,
// rescue or observed hostile windup takes precedence. No actor is moved here:
// the normal field callback must reserve and finish one legal native stride.
static bool Footwork(struct AtlasDuel *d,struct AtlasActorAdmissionRoster *r,
                     struct ObjectEvent **actors,unsigned k)
{
    const struct AtlasAction *act=&d->action[k], *reply=&d->action[k^1];
    bool warning=act->phase==DUEL_WARNING, recovery=act->phase==DUEL_RECOVERY;
    if ((!warning && !recovery) || reply->phase==DUEL_WINDUP || d->support.active ||
        actors[k]->singleMovementActive || actors[k]->heldMovementActive) return FALSE;
    // These are action-relative opportunities, not a frame-wide four-neighbor search.
    unsigned t=act->remaining;
    if(warning && t>ATLAS_WARNING+24) return FALSE; // not an ordinary opening beat
    if (warning ? (d->elapsed!=12+k && d->elapsed!=34+k) : (t!=26 && t!=13)) return FALSE;
    unsigned i=d->pair[k].slot;
    const struct AtlasActorSpawnKey *key=&r->slots[i].key;
    unsigned hp=AtlasDuel_Health(key).hp;
    bool quick=GetSpeciesBaseSpeed(key->species)>=55 && hp>=10;
    bool beat=warning?d->elapsed==12+k:t==26;
    // Heavy/wounded fighters brace on the opening and take fewer stock-speed steps.
    if (!quick && (warning || !beat)) return FALSE;
    struct ObjectEvent *a=actors[k], *b=actors[k^1];
    int dx=b->currentCoords.x-a->currentCoords.x,dy=b->currentCoords.y-a->currentCoords.y;
    if (!AtlasField_Sees(a,dx,dy)) return FALSE;
    int start=Distance(dx,dy);
    enum AtlasStyle style=BattleStyle(PairLearned(d,k),key->species,r->slots[d->pair[k^1].slot].key.species,start,hp,TRUE);
    struct AtlasRangeBand band=AtlasTactics_Range(style,hp,FALSE,FALSE,FALSE);
    int desired=band.near;
    const struct AtlasActorSpawnKey *otherKey=&r->slots[d->pair[k^1].slot].key;
    enum AtlasStyle otherStyle=BattleStyle(PairLearned(d,k^1),otherKey->species,key->species,
                                          start,AtlasDuel_Health(otherKey).hp,TRUE);
    // Toe-to-toe contact fighters already have their short opening; do not
    // orbit just to look busy while trading close attacks.
    if(start==1 && style==STYLE_CLOSE && otherStyle==STYLE_CLOSE
     && (!quick || AtlasField_Brain(i)->temper==AR_BOLD)) return FALSE;
    int hand=((key->worldX ^ key->worldY ^ key->species)&1)?1:-1;
    int best=-1000; unsigned choice=0,options=0;
    for(unsigned dir=1;dir<=4;dir++)
    {
        int sx=sX[dir],sy=sY[dir],xo=dx-sx,yo=dy-sy,dist=Distance(xo,yo);
        int radius=d->kind==ENCOUNTER_BOUNDARY?2:4;
        if(!dist || dist>(d->kind==ENCOUNTER_BOUNDARY?3:4)
         || Distance(d->x[k]+sx,d->y[k]+sy)>radius || !AtlasField_Legal(a,dir)) continue;
        options++;
        int tangent=hand*(sx*dy-sy*dx);
        int error=dist>desired ? dist-desired : desired-dist;
        bool lane=AtlasTactics_InReach(style,xo,yo)
            && AtlasField_ClearLane(a->currentCoords.x+sx,a->currentCoords.y+sy,xo,yo,a,b);
        // First beat changes angle; second cuts into a real attack lane.
        // A boxed-in battler should brace rather than pace one tile back/forth.
        bool markLane=warning && !beat && style==STYLE_CLOSE && start>=2
            && otherStyle!=STYLE_CLOSE
            && dist>=2 && dist<=3 && AtlasField_ClearLane(a->currentCoords.x+sx,a->currentCoords.y+sy,xo,yo,a,b);
        int score=(beat?8:2)*tangent - 5*error + (lane?(beat?1:14):0)+(markLane?32:0);
        if (start>desired+1) score-=8*dist;
        if (score>best) { best=score; choice=dir; }
    }
    if(options<2 || !choice || !AtlasIntent_Offer(&AtlasField_Brain(i)->intent,INTENT_POSITION,choice,TRUE))return FALSE;
    AtlasField_Brain(i)->intent.source=INTENT_SOURCE_EXCHANGE;
    d->x[k]+=sX[choice];d->y[k]+=sY[choice];
    return TRUE;
}

// Only the outnumbered fighter may switch. Prefer a finish on the
// claimant over a diversion. Never chase a helper beyond a clear lane.
static struct ObjectEvent *ExposedSupport(struct AtlasDuel *duel, struct ObjectEvent *a, unsigned k,
                                         enum AtlasStyle style, bool canFinish)
{
    struct AtlasSupport *s=&duel->support;
    if (!s->active || s->side==k || canFinish) return NULL;
    const struct AtlasAction *action=&s->action;
    if (action->phase!=DUEL_WINDUP && action->phase!=DUEL_GUARD
     && !(action->phase==DUEL_RECOVERY && action->remaining>=40)) return NULL;
    struct ObjectEvent *peer=AtlasBehavior_Owner(s->owner.slot,s->owner.generation);
    if (!peer || peer->singleMovementActive) return NULL;
    int dx=peer->currentCoords.x-a->currentCoords.x;
    int dy=peer->currentCoords.y-a->currentCoords.y;
    if (!AtlasTactics_InReach(style,dx,dy) || !AtlasField_Sees(a,dx,dy)
     || !AtlasField_ClearLane(a->currentCoords.x,a->currentCoords.y,dx,dy,a,peer)
     || !AtlasCombat_CanWithdraw(peer,(dx<0)-(dx>0),(dy<0)-(dy>0))) return NULL;
    return peer;
}

static bool PlanAttack(struct AtlasDuel *duel, struct AtlasActorAdmissionRoster *r, struct ObjectEvent **actors, unsigned k)
{
    struct AtlasAction *act=&duel->action[k];
    unsigned i=duel->pair[k].slot;
    struct ObjectEvent *a=actors[k], *other=actors[k^1];
    const struct AtlasActorSpawnKey *key=&r->slots[i].key;
    unsigned hp=AtlasDuel_Health(key).hp;
    unsigned victim=k^1;
    const struct AtlasAction *reply=&duel->action[victim];
    int dx=other->currentCoords.x-a->currentCoords.x;
    int dy=other->currentCoords.y-a->currentCoords.y;
    unsigned distance=Distance(dx,dy);
    u16 targetSpecies=r->slots[duel->pair[victim].slot].key.species;
    unsigned learned=PairLearned(duel,k);
    enum AtlasStyle style=BattleStyle(learned,key->species,targetSpecies,distance,hp,TRUE);
    // A cautious loser yields the food when safe to leave. Never cancel a
    // live attack by surrendering, or abandon an equally wounded rival.
    unsigned rivalHP=AtlasDuel_Health(&r->slots[duel->pair[victim].slot].key).hp;
    if (AtlasField_Brain(i)->temper==AR_STEADY && hp<=8 && rivalHP>=hp+3
     && reply->phase!=DUEL_WINDUP && AtlasCombat_CanWithdraw(a,(dx>0)-(dx<0),(dy>0)-(dy<0)))
    {
        AtlasField_Withdraw(i,Toward(-dx,-dy),60,duel->kind==ENCOUNTER_FOOD ? 180 : 0);
        AtlasField_CallPeers(i,ATLAS_CALL_RETREAT,60);
        AtlasField_Signal(i,FOLLOWER_EMOTION_UPSET);
        return FALSE;
    }
    bool finish=AtlasTactics_InReach(style,dx,dy)
        && rivalHP<=ATLAS_FIELD_INJURY+AtlasTactics_Damage(AtlasTactics_Attack(style,distance),distance,FALSE)
        && AtlasField_ClearLane(a->currentCoords.x,a->currentCoords.y,dx,dy,a,other);
    struct ObjectEvent *peer=ExposedSupport(duel, a,k,style,finish);
    act->targetsSupport=peer!=NULL;
    if (peer)
    {
        other=peer;
        reply=&duel->support.action;
        dx=peer->currentCoords.x-a->currentCoords.x;
        dy=peer->currentCoords.y-a->currentCoords.y;
        distance=Distance(dx,dy);
        targetSpecies=r->slots[duel->support.owner.slot].key.species;
        style=BattleStyle(learned,key->species,targetSpecies,distance,hp,FALSE);
    }
    // Punish a visible whiff or stagger before giving up a clear lane.
    bool opening=reply->remaining>=12 && (reply->phase==DUEL_STAGGER
        || (reply->phase==DUEL_RECOVERY && reply->missed));
    bool counter=peer ? reply->phase==DUEL_RECOVERY : opening && AtlasTactics_InReach(style,dx,dy)
        && AtlasField_ClearLane(a->currentCoords.x,a->currentCoords.y,dx,dy,a,other);
    if (!peer && !counter && act->steps<3 && Maneuver(duel, actors,k,style,hp,FALSE))
    {
        act->steps++;
        act->phase=DUEL_POSITION;
        act->remaining=GetSpeciesBaseSpeed(key->species)>=55 && hp>=10 ? 11 : 18;
        return TRUE;
    }
    style=BattleStyle(learned,key->species,targetSpecies,distance,hp,FALSE);
    if (!AtlasTactics_InReach(style,dx,dy)
     || !AtlasField_ClearLane(a->currentCoords.x,a->currentCoords.y,dx,dy,a,other)) return FALSE;
    act->move=AtlasTactics_Attack(style,distance);
    u8 lead=duel->lastDodge[victim];
    act->lead=DIR_NONE;
    if (!peer && distance>1 && lead && !duel->dodgeCooldown[victim]
     && ShotClear(a,other,dx+sX[lead],dy+sY[lead],lead))
    {
        act->lead=lead;
        dx+=sX[lead];
        dy+=sY[lead];
    }
    act->missed=FALSE;
    act->aimX=dx;
    act->aimY=dy;
    // Probe with an ordinary throw until the opponent spends its dodge.
    // A visible incoming attack also makes the long charge too risky.
    act->committed=!peer && act->move==FIELD_ROCK_THROW && hp<=9 && reply->phase!=DUEL_WINDUP
        && AtlasField_Brain(i)->temper==AR_BOLD && duel->dodgeCooldown[victim]>38;
    act->phase=DUEL_WINDUP;
    // An agile, healthy contact fighter can carry its approach into a short
    // planted lunge. A standing trade or an injured body cannot borrow it.
    bool runningStrike=act->move==FIELD_TACKLE && act->steps
        && GetSpeciesBaseSpeed(key->species)>=55 && hp>=10;
    act->remaining=AtlasTactics_Windup(act->move,act->committed,runningStrike,counter);
    if (!peer) AtlasField_CallPeers(i,ATLAS_CALL_STRIKE,act->remaining);
    if (act->move!=FIELD_TACKLE)
    {
        AtlasField_Signal(i,act->committed ? FOLLOWER_EMOTION_ANGRY : FOLLOWER_EMOTION_PENSIVE);
        AtlasDuel_ShowShot(i,duel->pair[k].generation);
    }
    return TRUE;
}

// The third roster member can take one side, never both. Identity stays
// locked for the encounter even if the slot is recycled during a windup.
static struct ObjectEvent *Supporter(struct AtlasDuel *duel, struct AtlasActorAdmissionRoster *r, struct ObjectEvent **actors)
{
    struct AtlasSupport *s=&duel->support;
    if (s->lost || duel->elapsed<ATLAS_WARNING) return NULL;
    for (unsigned i=0;i<ATLAS_ACTOR_ROSTER_CAPACITY;i++)
    {
        struct AtlasDuel *other=AtlasField_Encounter(i);
        if (AtlasCombat_Contains(duel,i) || (other && other!=duel)) continue;
        if (s->active && s->owner.slot!=i) continue;
        struct Brain *b=AtlasField_Brain(i);
        struct ObjectEvent *a=AtlasBehavior_Owner(i,b->generation);
        if (!a || b->fear || b->temper==AR_TIMID || a->heldMovementActive || a->frozen
         || AtlasVitals_Condition(AtlasDuel_Health(&r->slots[i].key))!=ATLAS_ACTIVE) continue;
        bool left=AtlasField_Calm(i,duel->pair[0].slot)>=FAMILIAR;
        bool right=AtlasField_Calm(i,duel->pair[1].slot)>=FAMILIAR;
        if (left==right) continue;
        int dx=actors[right]->currentCoords.x-a->currentCoords.x;
        int dy=actors[right]->currentCoords.y-a->currentCoords.y;
        if (Distance(dx,dy)>5) continue;
        if (s->active)
        {
            if (s->owner.slot==i && s->owner.generation==b->generation && s->side==right)
                return a;
            break;
        }
        if (a->singleMovementActive) continue;
        if (!AtlasField_Sees(a,dx,dy))
        {
            u8 bearing=AtlasField_ReceiveBearing(duel->pair[right],AtlasField_Voice(i),ATLAS_CALL_HELP);
            if (bearing)
            {
                AtlasIntent_Offer(&b->intent,INTENT_ALERT,bearing,FALSE);
                AtlasField_React(b,FOLLOWER_EMOTION_CURIOUS);
            }
            continue;
        }
        s->owner=(struct AtlasActorHandle){.slot=i,.generation=b->generation};
        s->learned=AtlasField_LearnedMoves(r->slots[i].key.species);
        s->active=TRUE;
        s->side=right;
        AtlasIntent_Cancel(&b->intent);
        AtlasField_Signal(i,FOLLOWER_EMOTION_MUSIC);
        return a;
    }
    AtlasCombat_ReleaseSupport(duel);
    return NULL;
}

static bool GuardPosition(struct ObjectEvent *a, struct ObjectEvent *friend)
{
    int x=a->currentCoords.x, y=a->currentCoords.y;
    int dx=friend->currentCoords.x-x, dy=friend->currentCoords.y-y;
    return Distance(dx,dy)==1 && AtlasField_ClearLane(x,y,dx,dy,a,friend);
}

// Step across the lane, one tile in front of a friend. The original shot
// stays locked until the native movement callback accepts the reservation.
static bool TryBlock(struct AtlasDuel *duel, struct AtlasActorAdmissionRoster *r, struct ObjectEvent **actors,
                     struct ObjectEvent *a)
{
    struct AtlasSupport *s=&duel->support;
    unsigned k=s->side, slot=s->owner.slot;
    struct AtlasAction *shot=&duel->action[k^1], *ally=&duel->action[k];
    if (shot->phase!=DUEL_WINDUP || shot->targetsSupport || shot->lead
     || shot->remaining<24 || shot->move==FIELD_TACKLE || ally->phase==DUEL_WINDUP
     || (s->action.remaining && s->action.phase!=DUEL_GUARD)) return FALSE;
    int dx=shot->aimX, dy=shot->aimY;
    unsigned range=Distance(dx,dy);
    if (range<2 || (shot->remaining>=34 && duel->dodgeCooldown[k]<=shot->remaining-34u)) return FALSE;
    struct ObjectEvent *friend=actors[k], *enemy=actors[k^1];
    if (friend->currentCoords.x!=enemy->currentCoords.x+dx
     || friend->currentCoords.y!=enemy->currentCoords.y+dy) return FALSE;
    unsigned hit=AtlasTactics_Damage(shot->move,range,shot->committed);
    unsigned hp=AtlasDuel_Health(&r->slots[duel->pair[k].slot].key).hp;
    unsigned own=AtlasDuel_Health(&r->slots[slot].key).hp;
    if (hp>ATLAS_FIELD_INJURY+hit || own<=hp
     || own<=AtlasTactics_Damage(shot->move,range-1,shot->committed)) return FALSE;
    int x=friend->currentCoords.x-((dx>0)-(dx<0))-a->currentCoords.x;
    int y=friend->currentCoords.y-((dy>0)-(dy<0))-a->currentCoords.y;
    if (Distance(x,y)!=1 || x*dx+y*dy || !AtlasField_Sees(a,x,y) || !AtlasField_Legal(a,Toward(x,y))) return FALSE;
    if (!AtlasIntent_Offer(&AtlasField_Brain(slot)->intent,INTENT_RESCUE,Toward(x,y),TRUE)) return FALSE;
    s->action=(struct AtlasAction){.phase=DUEL_BLOCK,.remaining=shot->remaining+1,
        .aimX=-x,.aimY=-y};
    if (ally->remaining<=shot->remaining)
        *ally=(struct AtlasAction){.phase=DUEL_POSITION,.remaining=shot->remaining+2};
    AtlasField_Signal(slot,FOLLOWER_EMOTION_SURPRISE);
    return TRUE;
}

// Shorten the visible path only after the designated helper occupies it.
// No other object, including a replacement in the same slot, can intercept.
static void ConfirmBlock(struct AtlasDuel *duel, struct ObjectEvent *a, struct ObjectEvent *enemy, struct AtlasAction *shot)
{
    int dx=shot->aimX-((shot->aimX>0)-(shot->aimX<0));
    int dy=shot->aimY-((shot->aimY>0)-(shot->aimY<0));
    if (a->currentCoords.x!=enemy->currentCoords.x+dx
     || a->currentCoords.y!=enemy->currentCoords.y+dy) return;
    shot->targetsSupport=TRUE;
    shot->aimX=dx;
    shot->aimY=dy;
    AtlasField_Signal(duel->support.owner.slot,FOLLOWER_EMOTION_LOVE);
}

// A Pyroar may protect a familiar Litleo instead of attacking alongside
// it. The pride-inspired tendency is directional, not a relationship or
// automatic enlistment. Supporter has already checked the helper's own
// allegiance and current eligibility; the extra preference needs both
// individuals' calm recognition and a currently visible threat.
static bool PrideProtection(struct AtlasDuel *duel, struct AtlasActorAdmissionRoster *r,
                            struct ObjectEvent **actors, struct ObjectEvent *a)
{
    const struct AtlasSupport *s=&duel->support;
    unsigned i=s->owner.slot,k=s->side,j=duel->pair[k].slot;
    if (r->slots[i].key.species!=SPECIES_PYROAR || r->slots[j].key.species!=SPECIES_LITLEO
     || r->slots[i].key.layer!=ATLAS_LAYER_SURFACE || r->slots[j].key.layer!=ATLAS_LAYER_SURFACE
     || AtlasBehavior_Owner(i,s->owner.generation)!=a
     || AtlasBehavior_Owner(j,duel->pair[k].generation)!=actors[k]
     || AtlasBehavior_Owner(duel->pair[k^1].slot,duel->pair[k^1].generation)!=actors[k^1]
     || AtlasField_Calm(i,j)<FAMILIAR || AtlasField_Calm(j,i)<FAMILIAR
     || AtlasField_Wary(i,j) || AtlasField_Wary(j,i)
     || duel->action[k^1].phase!=DUEL_WINDUP || duel->action[k^1].targetsSupport
     || duel->action[k^1].missed) return FALSE;
    struct ObjectEvent *ally=actors[k], *enemy=actors[k^1];
    return AtlasField_Habitable(a,a->currentCoords.x,a->currentCoords.y)
        && AtlasField_Habitable(ally,ally->currentCoords.x,ally->currentCoords.y)
        && AtlasField_Sees(a,ally->currentCoords.x-a->currentCoords.x,ally->currentCoords.y-a->currentCoords.y)
        && AtlasField_Sees(a,enemy->currentCoords.x-a->currentCoords.x,enemy->currentCoords.y-a->currentCoords.y);
}

// Helpers act after the principals reserve movement. Stay outside their
// firing corridor and prefer a side angle to chasing down the same lane.
static void SupportPlan(struct AtlasDuel *duel, struct AtlasActorAdmissionRoster *r, struct ObjectEvent **actors,
                        struct ObjectEvent *a, bool moved)
{
    struct AtlasSupport *s=&duel->support;
    if (!a || moved || a->singleMovementActive) return;
    if (TryBlock(duel, r,actors,a) || s->action.remaining) return;
    unsigned i=s->owner.slot, k=s->side;
    struct Brain *b=AtlasField_Brain(i);
    struct ObjectEvent *ally=actors[k], *enemy=actors[k^1];
    unsigned hp=AtlasDuel_Health(&r->slots[duel->pair[k].slot].key).hp;
    // During an enemy range adjustment, hold a viable interception tile
    // instead of stepping past it to stand next to the wounded friend.
    int laneX=ally->currentCoords.x-enemy->currentCoords.x;
    int laneY=ally->currentCoords.y-enemy->currentCoords.y;
    int sideX=ally->currentCoords.x-((laneX>0)-(laneX<0))-a->currentCoords.x;
    int sideY=ally->currentCoords.y-((laneY>0)-(laneY<0))-a->currentCoords.y;
    if (hp<=9 && duel->action[k^1].phase==DUEL_POSITION && duel->dodgeCooldown[k]
     && Style(r->slots[duel->pair[k^1].slot].key.species)!=STYLE_CLOSE
     && Distance(laneX,laneY)>=2 && Distance(sideX,sideY)==1
     && sideX*laneX+sideY*laneY==0
     && AtlasField_Sees(a,ally->currentCoords.x-a->currentCoords.x,ally->currentCoords.y-a->currentCoords.y)
     && AtlasField_ClearLane(enemy->currentCoords.x,enemy->currentCoords.y,laneX,laneY,enemy,ally))
    {
        AtlasIntent_Offer(&b->intent,INTENT_FACE,Toward(sideX,sideY),FALSE);
        return;
    }
    bool defend=hp<=9 || (b->temper==AR_STEADY && duel->action[k^1].phase==DUEL_WINDUP)
        || PrideProtection(duel,r,actors,a);
    struct ObjectEvent *goal=defend ? ally : enemy;
    int x=a->currentCoords.x, y=a->currentCoords.y;
    int dx=goal->currentCoords.x-x, dy=goal->currentCoords.y-y;
    unsigned distance=Distance(dx,dy);
    if (!AtlasField_Sees(a,dx,dy))
    {
        AtlasIntent_Offer(&b->intent,INTENT_FACE,Toward(dx,dy),FALSE);
        s->action.remaining=12;
        return;
    }
    if (defend && GuardPosition(a,ally))
    {
        s->action=(struct AtlasAction){.phase=DUEL_GUARD,.remaining=60};
        AtlasField_Signal(i,FOLLOWER_EMOTION_LOVE);
        return;
    }
    enum AtlasStyle style=BattleStyle(s->learned,r->slots[i].key.species,r->slots[duel->pair[k^1].slot].key.species,distance,12,FALSE);
    if (!defend && AtlasTactics_InReach(style,dx,dy) && AtlasField_ClearLane(x,y,dx,dy,a,enemy))
    {
        // Match an ally's release when there is still time for a visible tell.
        unsigned ticks=AtlasCalls_Receive(AtlasField_Calls(),duel->pair[k],s->owner,ATLAS_CALL_STRIKE);
        enum AtlasMove chosen=AtlasTactics_Attack(style,distance);
        unsigned minimum=chosen>=FIELD_THUNDER_SHOCK?AtlasTactics_Profile(chosen)->counter:24;
        if (ticks<minimum) ticks=chosen>=FIELD_THUNDER_SHOCK?minimum:36;
        s->action=(struct AtlasAction){.phase=DUEL_WINDUP,.remaining=ticks,
            .move=chosen,.aimX=dx,.aimY=dy};
        s->x=x-ally->currentCoords.x+duel->x[k];
        s->y=y-ally->currentCoords.y+duel->y[k];
        AtlasIntent_Offer(&b->intent,INTENT_FACE,Toward(dx,dy),FALSE);
        AtlasField_Signal(i,FOLLOWER_EMOTION_ANGRY);
        if (distance>1) AtlasDuel_ShowShot(i,s->owner.generation);
        return;
    }
    int best=1000;
    unsigned choice=DIR_NONE;
    for (unsigned d=1;d<=4;d++)
    {
        int nx=x+sX[d], ny=y+sY[d];
        int ax=nx-ally->currentCoords.x, ay=ny-ally->currentCoords.y;
        int ex=nx-enemy->currentCoords.x, ey=ny-enemy->currentCoords.y;
        unsigned next=Distance(dx-sX[d],dy-sY[d]);
        if (!next || next>distance || Distance(ax,ay)+Distance(ex,ey)
            ==Distance(ax-ex,ay-ey) || !AtlasField_Legal(a,d)) continue;
        int score=next*8+Distance(ax,ay);
        if (score<best) { choice=d; best=score; }
    }
    AtlasIntent_Offer(&b->intent,INTENT_POSITION,choice,TRUE);
    s->action=(struct AtlasAction){.phase=DUEL_POSITION,.remaining=choice ? 22 : 12};
}

// Merge a coordinated hit before the two wound records are reserved.
// Guard absorbs at most two points once and never erases a landed hit.
static bool8 SupportResolve(struct AtlasDuel *duel, struct ObjectEvent **actors, struct ObjectEvent *a, unsigned *damage,struct AtlasAction *landed)
{
    struct AtlasSupport *s=&duel->support;
    if (!a || !s->action.remaining) return FALSE;
    unsigned k=s->side, i=s->owner.slot;
    struct AtlasAction *act=&s->action;
    int bodyX,bodyY;
    AtlasMotion_Body(act,&bodyX,&bodyY);
    AtlasField_Offset(a,bodyX,bodyY);
    if (act->phase==DUEL_GUARD && damage[k^1] && GuardPosition(a,actors[k]))
    {
        damage[k^1]=damage[k^1]>2 ? damage[k^1]-2 : 1;
        *act=(struct AtlasAction){.phase=DUEL_RECOVERY,.remaining=96};
        AtlasField_Signal(i,FOLLOWER_EMOTION_HAPPY);
        return FALSE;
    }
    if (--act->remaining || act->phase!=DUEL_WINDUP) return FALSE;
    int x=a->currentCoords.x, y=a->currentCoords.y;
    int dx=act->aimX, dy=act->aimY;
    struct ObjectEvent *enemy=actors[k^1];
    bool8 contact=!a->singleMovementActive && x-actors[k]->currentCoords.x+duel->x[k]==s->x
     && y-actors[k]->currentCoords.y+duel->y[k]==s->y
     && enemy->currentCoords.x==x+dx && enemy->currentCoords.y==y+dy
     && AtlasField_Sees(a,dx,dy) && AtlasField_ClearLane(x,y,dx,dy,a,enemy)
     && AtlasCombat_CanWithdraw(enemy,(dx<0)-(dx>0),(dy<0)-(dy>0));
    if (contact && !AtlasField_MoveAffects(act->move,AtlasActorRuntime_PeekRoster()->slots[duel->pair[k^1].slot].key.species)) contact=FALSE;
    if(contact) {
        if(landed)*landed=*act;
        damage[k]+=2;
    }
    else
        AtlasField_Signal(i,FOLLOWER_EMOTION_CURIOUS);
    *act=(struct AtlasAction){.phase=DUEL_RECOVERY,.remaining=96};
    return contact;
}

bool AtlasCombat_TickAt(struct AtlasDuel *duel, struct AtlasActorAdmissionRoster *r, int x, int y)
{
    if (!duel->active) return FALSE;
    struct ObjectEvent *actors[2];
    for (unsigned k=0; k<2; k++)
    {
        struct AtlasActorHandle h = duel->pair[k];
        struct ObjectEvent *a = AtlasBehavior_Owner(h.slot,h.generation);
        if (!a || AtlasField_Brain(h.slot)->generation!=h.generation || a->frozen || a->heldMovementActive || AtlasField_Brain(h.slot)->fear
         || a->currentCoords.x != x+duel->x[k] || a->currentCoords.y != y+duel->y[k]
         || AtlasVitals_Condition(AtlasDuel_Health(&r->slots[h.slot].key)) != ATLAS_ACTIVE)
            return FALSE;
        actors[k] = a;
    }
    int dx = duel->x[1]-duel->x[0], dy = duel->y[1]-duel->y[0];
    if (!Distance(dx,dy) || Distance(dx,dy)>4) return FALSE;
    if (++duel->elapsed>900) return FALSE;
    unsigned slots[2]={duel->pair[0].slot,duel->pair[1].slot};
    struct ObjectEvent *support=duel->kind==ENCOUNTER_FOOD ? Supporter(duel,r,actors) : NULL;
    if (support) AtlasDuel_Busy(&r->slots[duel->support.owner.slot].key);
    unsigned damage[2]={0}, supportDamage=0;
    bool ready[2]={FALSE,FALSE};
    for (unsigned k=0;k<2;k++)
    {
        struct AtlasAction *act=&duel->action[k];
        struct ObjectEvent *a=actors[k];
        unsigned slot=slots[k];
        bool aiming=act->phase==DUEL_WINDUP;
        if (aiming && !act->targetsSupport && support && duel->support.side!=k
         && duel->support.action.phase==DUEL_BLOCK)
            ConfirmBlock(duel, support,a,act);
        if (aiming && act->targetsSupport)
        {
            // A departed helper cannot be replaced during this encounter.
            // A blocked lane stays a miss even if it clears before impact.
            if (!support || !ShotClear(a,support,act->aimX,act->aimY,0)) act->missed=TRUE;
        }
        else if (aiming && !ShotClear(a,actors[k^1],act->aimX,act->aimY,act->lead)) return FALSE;
        if (duel->dodgeCooldown[k]) duel->dodgeCooldown[k]--;
        u8 dir=aiming ? Toward(act->aimX,act->aimY) : k ? Toward(-dx,-dy) : Toward(dx,dy);
        if (!a->singleMovementActive && a->facingDirection!=dir)
        {
            AtlasIntent_Offer(&AtlasField_Brain(slot)->intent,INTENT_FACE,dir,FALSE);
        }
        AtlasDuel_Busy(&r->slots[slot].key);
        AtlasField_Claim(duel,slot);
        int bodyX,bodyY;
        AtlasMotion_Body(act,&bodyX,&bodyY);
        // This presenter owns x2/y2; compose the bank with recoil, never
        // with terrain/collision. The native step's age is read-only here.
        const struct Sprite *body=&gSprites[a->spriteId];
        if (a->singleMovementActive && AtlasDodge_Duration(body->data[4]))
            bodyY+=AtlasDodge_Body(body->data[4],body->data[5],AtlasAquatic_Species(r->slots[slot].key.species));
        const struct AtlasAction *hit=&duel->action[k^1];
        int recoil=0;
        if (hit->phase==DUEL_RECOVERY && !hit->targetsSupport && !hit->missed)
        {
            int duration=AtlasMotion_Recovery(hit);
            int age=duration-hit->remaining;
            if (age>=0 && age<8) recoil=(8-age)/2;
        }
        AtlasField_Offset(a,
            recoil*((hit->aimX>0)-(hit->aimX<0))+bodyX,
            recoil*((hit->aimY>0)-(hit->aimY<0))+bodyY);
    }

    // Sample both releases before applying damage. A tied hit can injure both.
    for (unsigned k=0;k<2;k++)
    {
        struct AtlasAction *act=&duel->action[k];
        unsigned v=k^1;
        if (act->remaining && --act->remaining) continue;
        if (act->phase!=DUEL_WINDUP)
        {
            ready[k]=TRUE;
            continue;
        }
        int tx=k ? -dx : dx, ty=k ? -dy : dy;
        if (act->targetsSupport && support)
        {
            tx=support->currentCoords.x-actors[k]->currentCoords.x;
            ty=support->currentCoords.y-actors[k]->currentCoords.y;
            if (!AtlasCombat_CanWithdraw(support,(tx<0)-(tx>0),(ty<0)-(ty>0))) act->missed=TRUE;
        }
        /* Only a clear, resolved shot at a now-empty point gets ground art.
         * A disappeared guard, invalid lane or interruption is not a hit. */
        bool groundMiss=!act->missed && (tx!=act->aimX || ty!=act->aimY);
        act->missed |= tx!=act->aimX || ty!=act->aimY;
        act->phase=DUEL_RECOVERY;
        act->steps=0;
        act->remaining=AtlasMotion_Recovery(act);
        if (act->missed)
        {
            if (groundMiss && act->move!=FIELD_TACKLE)
                AtlasDuel_ShowLanding(slots[k],duel->pair[k].generation,act,
                    AtlasMotion_MissKind(act->move));
            AtlasField_Signal(slots[k],FOLLOWER_EMOTION_CURIOUS);
            continue;
        }
        u16 struckSpecies=r->slots[act->targetsSupport && support?duel->support.owner.slot:slots[v]].key.species;
        if (!AtlasField_MoveAffects(act->move,struckSpecies)) { act->missed=TRUE; continue; }
        if (act->targetsSupport)
        {
            if (support && AtlasField_Sees(actors[k],tx,ty))
                supportDamage=AtlasTactics_Damage(act->move,Distance(tx,ty),act->committed);
            else act->missed=TRUE;
            continue;
        }
        if (!AtlasField_Sees(actors[k],tx,ty) || !AtlasCombat_CanWithdraw(actors[v],(tx<0)-(tx>0),(ty<0)-(ty>0)))
            return FALSE;
        unsigned range=Distance(tx-sX[act->lead],ty-sY[act->lead]);
        damage[k]=AtlasTactics_Damage(act->move,range,act->committed);
    }
    unsigned principalHits=(damage[0]!=0) | ((damage[1]!=0)<<1);
    struct AtlasAction helperAction;
    bool8 helperHit=SupportResolve(duel,actors,support,damage,&helperAction);
    if (support && duel->support.action.phase==DUEL_BLOCK && duel->support.action.remaining==1)
    {
        struct AtlasAction *block=&duel->support.action;
        unsigned slot=duel->support.owner.slot;
        u8 back=Toward(block->aimX,block->aimY);
        if (duel->action[duel->support.side^1].targetsSupport && AtlasField_Legal(support,back))
        {
            AtlasIntent_Offer(&AtlasField_Brain(slot)->intent,INTENT_RESCUE,back,TRUE);
        }
        *block=(struct AtlasAction){.phase=DUEL_RECOVERY,.remaining=96};
    }
    // One attack per principal. A helper hit can coincide only with
    // damage to the lone fighter, including a coordinated support strike.
    if (supportDamage)
    {
        struct AtlasSupport *s=&duel->support;
        unsigned i=s->owner.slot, enemy=s->side^1;
        struct AtlasActorSpawnKey *key=&r->slots[i].key;
        if (damage[s->side] && !AtlasDuel_CanTrade(key,&r->slots[slots[enemy]].key)) return FALSE;
        if (!AtlasDuel_Hit(key,supportDamage)) return FALSE;
        AtlasDuel_ShowLanding(slots[enemy],duel->pair[enemy].generation,&duel->action[enemy],ATLAS_LAND_CONTACT);
        struct AtlasVitals health=AtlasDuel_Health(key);
        AtlasField_Signal(i,health.hp ? FOLLOWER_EMOTION_UPSET : FOLLOWER_EMOTION_SAD);
        if (AtlasVitals_Condition(health)!=ATLAS_ACTIVE)
        {
            AtlasField_InjuryCue(i,slots[enemy],slots[s->side],health.hp!=0);
            AtlasField_Withdraw(i,Toward(duel->action[enemy].aimX,duel->action[enemy].aimY),health.hp ? 120 : 0,0);
            AtlasCombat_ReleaseSupport(duel);
            support=NULL;
        }
        else if (s->action.phase==DUEL_GUARD ||
            (s->action.phase==DUEL_WINDUP && s->action.remaining>16 && supportDamage>=3))
            s->action=(struct AtlasAction){.phase=DUEL_STAGGER,.remaining=18};
    }
    if (damage[0] && damage[1] && !AtlasDuel_CanTrade(&r->slots[slots[0]].key,&r->slots[slots[1]].key))
        return FALSE;
    bool ended=FALSE;
    for (unsigned k=0;k<2;k++)
    {
        if (!damage[k]) continue;
        unsigned v=k^1, i=slots[v];
        struct AtlasActorSpawnKey *key=&r->slots[i].key;
        if (!AtlasDuel_Hit(key,damage[k])) return FALSE;
        if(principalHits & (1u<<k))
            AtlasDuel_ShowLanding(slots[k],duel->pair[k].generation,&duel->action[k],ATLAS_LAND_CONTACT);
        else if(helperHit && k==duel->support.side)
            AtlasDuel_ShowLanding(duel->support.owner.slot,duel->support.owner.generation,&helperAction,ATLAS_LAND_CONTACT);
        struct AtlasVitals health=AtlasDuel_Health(key);
        AtlasField_Signal(i,health.hp ? FOLLOWER_EMOTION_UPSET : FOLLOWER_EMOTION_SAD);
        if (AtlasVitals_Condition(health)!=ATLAS_ACTIVE)
        {
            AtlasField_InjuryCue(i,slots[k],duel->support.active?duel->support.owner.slot:ATLAS_ACTOR_ROSTER_CAPACITY,health.hp!=0);
            AtlasField_Withdraw(i,k ? Toward(-dx,-dy) : Toward(dx,dy),health.hp ? 120 : 0,0);
            if (health.hp) AtlasField_CallPeers(i,ATLAS_CALL_RETREAT,120);
            ended=TRUE;
        }
        // Released shots and the last part of a lunge survive a hit.
        struct AtlasAction *reply=&duel->action[v];
        if (reply->phase==DUEL_WINDUP && reply->remaining>16 && damage[k]>=3)
        {
            AtlasCalls_Cancel(AtlasField_Calls(),duel->pair[v],ATLAS_CALL_STRIKE);
            *reply=(struct AtlasAction){.phase=DUEL_STAGGER,.remaining=18};
        }
    }
    if (ended) return FALSE;

    // Only one movement reservation per tick. Never walk out of a released
    // attack. A faster counter is worth finishing instead of dodging.
    for (unsigned k=0;k<2;k++)
    {
        unsigned v=k^1, i=slots[v];
        struct AtlasAction *shot=&duel->action[k], *reply=&duel->action[v];
        if (shot->phase!=DUEL_WINDUP || shot->targetsSupport || shot->move==FIELD_TACKLE || shot->remaining<25 || shot->remaining>36
         || duel->dodgeCooldown[v] || actors[v]->singleMovementActive
         || (reply->phase==DUEL_WINDUP && reply->remaining<=shot->remaining)
         || shot->lead>DIR_EAST) continue;
        const struct AtlasActorSpawnKey *key=&r->slots[i].key;
        unsigned hp=AtlasDuel_Health(key).hp,temper=AtlasField_Brain(i)->temper;
        if (shot->remaining!=AtlasTactics_ReactionTick(GetSpeciesBaseSpeed(key->species),hp,temper==AR_TIMID)
         || !AtlasField_Sees(actors[v],k ? dx : -dx,k ? dy : -dy)
         || !AtlasTactics_Threat(k ? -dx : dx,k ? -dy : dy,shot->aimX,shot->aimY,
                                 sX[shot->lead],sY[shot->lead],temper==AR_BOLD)
         || !Maneuver(duel,actors,v,Style(key->species),hp,TRUE)) continue;
        duel->lastDodge[v]=AtlasField_Brain(i)->intent.direction;
        duel->dodgeCooldown[v]=360;
        unsigned delay=shot->remaining+2;
        if (reply->phase==DUEL_RECOVERY && reply->remaining>delay) delay=reply->remaining;
        AtlasCalls_Cancel(AtlasField_Calls(),duel->pair[v],ATLAS_CALL_STRIKE);
        *reply=(struct AtlasAction){.phase=DUEL_POSITION,.remaining=delay};
        AtlasField_Signal(i,FOLLOWER_EMOTION_SURPRISE);
        return TRUE;
    }
    unsigned first=duel->priority;
    if (ready[0] && ready[1]) duel->priority^=1;
    bool moved=FALSE;
    for (unsigned n=0;n<2;n++)
    {
        unsigned k=first^n;
        if (!ready[k]) continue;
        struct AtlasAction *act=&duel->action[k];
        if (moved || actors[k]->singleMovementActive)
        {
            act->remaining=1;
            continue;
        }
        if (!AtlasField_Sees(actors[k],k ? -dx : dx,k ? -dy : dy) || !PlanAttack(duel, r,actors,k))
            return FALSE;
        moved=act->phase==DUEL_POSITION;
    }
    // Reaction and attack planning won the earlier arbitration. An idle beat
    // may be spent moving, but never schedule two new reservations this tick.
    if (!moved && !support)
        for(unsigned n=0;n<2 && !moved;n++)
            moved=Footwork(duel,r,actors,first^n);
    SupportPlan(duel, r,actors,support,moved);
    return TRUE;
}
