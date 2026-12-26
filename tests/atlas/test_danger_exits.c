// Compare both simulation tiers against geometry, not the policy's own helper.
// Walls are injected at the native collision / detached movement boundaries;
// the casualty, wound threshold, vision and response use the actual field code.
#define ATLAS_MEETING_TEST
#include "behavior_fixture.h"

enum { CX=14, CY=14 };
static unsigned shut;
static int GetCollisionInDirection(struct ObjectEvent *a,int dir){return (shut>>(dir-1))&1;}
static bool8 Permit(const struct AtlasTrack *t,s32 x,s32 y,bool8 returning,void *ctx)
{
    assert(!returning);
    int dx=AtlasRoam_Delta(x,t->x),dy=y-t->y; unsigned d=Toward(dx,dy);
    assert(d && Distance(dx,dy)==1);
    return !((shut>>(d-1))&1);
}
static void Place(unsigned slot,int x,int y,u8 face,unsigned seed)
{
    unsigned j=slot+1;
    struct AtlasActorAdmissionSlot *s=&roster.slots[slot];
    *s=(struct AtlasActorAdmissionSlot){.generation=slot+1,.localId=100+slot,.state=ATLAS_ACTOR_LIVE,
                .bound=TRUE,.binding={.objectEventId=j,.spriteId=j}};
    assert(AtlasActor_MakeSpawnKey(&s->key,seed,x,y,SPECIES_PIKACHU,34));
    gObjectEvents[j]=(struct ObjectEvent){.active=1,.localId=100+slot,.spriteId=j,
        .currentCoords={x,y},.previousCoords={x,y},.facingDirection=face};
    gSprites[j].inUse=TRUE;gSprites[j].data[0]=j;sWild.brains[slot].generation=s->generation;
}
static bool8 OnlyExit(const struct AtlasTrack *t,s32 x,s32 y,bool8 returning,void *unused)
{ return !returning && x==14 && y==12; }

// Two schedules, two witnesses, one legal destination, without allocating
// extra native actors. A retreating resident has no right of way.
static void SharedExit(void)
{
    int xs[]={15,14},ys[]={12,13};
    struct AtlasActorSpawnKey k[2];
    unsigned seed=0;
    for (;;) {
        unsigned bold=0;
        for (unsigned i=0;i<2;i++) {
            assert(AtlasActor_MakeSpawnKey(&k[i],seed,xs[i],ys[i],SPECIES_PIKACHU,34));
            bold+=ResidentTemper(&k[i],ResidentHash(&k[i]))==AR_BOLD;
        }
        if(!bold)break;
        seed+=65536;assert(seed<32*65536);
    }
    Place(0,16,14,DIR_NORTH,seed);Place(1,16,17,DIR_SOUTH,seed);
    AtlasDuel_Reset();assert(AtlasDuel_Hit(&roster.slots[0].key,8));
    for (unsigned reverse=0;reverse<2;reverse++)for(unsigned trail=0;trail<2;trail++) {
        ClearDanger();AtlasField_InjuryCue(0,1,3,TRUE);
        struct AtlasRoam pool={.seed=seed,.version=34}; struct AtlasTrack *track[2];
        for (unsigned i=0;i<2;i++) {
            track[i]=AtlasRoam_Attach(&pool,&k[i],xs[i],ys[i]);assert(track[i]);track[i]->live=FALSE;
            AtlasBehavior_RecordFacing(i+1,Toward(16-xs[i],14-ys[i]));
        }
        track[reverse]->steps=trail; // first observer may not consume its retained return path
        for(unsigned turn=0;turn<2;turn++) {
            unsigned i=turn^reverse;
            assert(DangerDetached(&pool,track[i],xs[i],ys[i],NULL,OnlyExit,NULL));
            assert(sFieldMind[i].danger==DANGER_SIGHT && AtlasDuel_Health(&k[i]).hp==12);
        }
        unsigned winner=reverse^trail,loser=1-winner;
        assert(track[winner]->x==14 && track[winner]->y==12);
        assert(track[loser]->x==xs[loser] && track[loser]->y==ys[loser]);
        assert(track[reverse]->steps==trail);
        while(sDanger.age)AgeDanger();
        assert(!sFieldMind[0].danger && !sFieldMind[1].danger);
        assert(!DangerDetached(&pool,track[loser],xs[loser],ys[loser],NULL,OnlyExit,NULL));
    }
}

static void GuardCases(unsigned seed)
{
    u8 pick,face,evade;
    for(unsigned setup=0;setup<10;setup++){
        ClearDanger();Place(0,16,15,DIR_WEST,seed);Place(1,22,24,DIR_WEST,seed);
        Place(2,14,14,DIR_EAST,seed);AtlasDuel_Reset();assert(AtlasDuel_Hit(&roster.slots[0].key,8));
        struct ObjectEvent *a=&gObjectEvents[3],*extra=&gObjectEvents[4];struct Brain *b=&sWild.brains[2];
        b->temper=AR_TIMID;b->intent=(struct AtlasIntent){0};
        *extra=(struct ObjectEvent){0};shut=1u<<(DIR_WEST-1);
        // Direct escape is blocked in every scene; north is the ONLY side
        // that increases distance to a casualty just southeast.
        if(setup==0)*extra=(struct ObjectEvent){.active=1,.currentCoords={14,13},.previousCoords={15,13}};
        if(setup==1)*extra=(struct ObjectEvent){.active=1,.currentCoords={15,13},.previousCoords={14,13}};
        if(setup==2)excursionRangeBlocked=TRUE;
        if(setup==3)a->facingDirection=DIR_WEST; // hears, cannot determine which side is safe
        if(setup==4) {
            // Rotate the geometry to make the ONLY safe flank west, across
            // a water column. The terrestrial witness itself remains dry.
            Place(0,15,16,DIR_NORTH,seed);a->facingDirection=DIR_SOUTH;
            shut=1u<<(DIR_NORTH-1);waterColumn=13;
            assert(AtlasField_Habitable(a,CX,CY) && !AtlasField_Habitable(a,CX-1,CY));
            assert(AtlasDuel_Hit(&roster.slots[0].key,8));
        }
        if(setup==7){gradeX=CX;gradeY=CY-1;edgeGrade=1;} // land but on the wrong tier
        AtlasField_InjuryCue(0,1,3,TRUE);
        if(setup==8 || setup==9) {
            if(setup==8)sRetreat[2].remaining=12; // existing personal flight takes precedence
            else {sDuel[0].active=TRUE;sDuel[0].pair[0].slot=2;sDuel[0].pair[0].generation=b->generation;}
            assert(!DangerNative(2,a,CX,CY) && !sDangerNative[2].cue && !b->intent.direction);
            sRetreat[2].remaining=0;sDuel[0]=(struct AtlasDuel){0};
            continue;
        }
        assert(DangerNative(2,a,CX,CY));
        if(setup==5 || setup==6) {
            assert(b->intent.walk && b->intent.direction==DIR_NORTH);
            if (setup==5)shut|=1u<<(DIR_NORTH-1); // later scheduler took the only exit
            assert(AtlasBehavior_ActionFacing(a,&pick,&face,&evade));
            assert(pick==(setup==5?GetFaceDirectionMovementAction(DIR_NORTH):GetWalkNormalMovementAction(DIR_NORTH)));
        } else {
            assert(sDangerNative[2].reaction==DANGER_BRACE && !b->intent.walk);
            assert(sDangerNative[2].cue==(setup==3?DANGER_CRY:DANGER_SIGHT));
        }
        assert(!DangerNative(2,a,CX,CY));
        waterColumn=0;edgeGrade=0;excursionRangeBlocked=FALSE;
    }
    gObjectEvents[4]=(struct ObjectEvent){0};
}
int main(void)
{
    unsigned seed=0,pairs=0,badNative=0,badDetached=0,wrong=0,mismatch=0;
    struct AtlasActorSpawnKey key;
    for (;;) {
        assert(AtlasActor_MakeSpawnKey(&key,seed,CX,CY,SPECIES_PIKACHU,34));
        if (ResidentTemper(&key,ResidentHash(&key))==AR_TIMID)break;
        seed+=65536;assert(seed<16u*65536);
    }
    longitude=10;gObjectEvents[0].currentCoords.x=10;gObjectEvents[0].currentCoords.y=10;
    for(int dy=-3;dy<=3;dy++)for(int dx=-3;dx<=3;dx++){
        int dist=Distance(dx,dy);if(dist<2 || dist>4)continue;
        unsigned face=Toward(dx,dy),back=Toward(-dx,-dy);
        Place(0,CX+dx,CY+dy,OppositeBearing(face),seed);Place(1,26,20,DIR_EAST,seed);
        Place(2,CX,CY,face,seed);sWild.brains[2].temper=AR_TIMID;
        AtlasDuel_Reset();assert(AtlasDuel_Hit(&roster.slots[0].key,8));
        for(shut=0;shut<16;shut++){
            ClearDanger();AtlasField_InjuryCue(0,1,3,TRUE);assert(sDanger.age);
            struct Brain *b=&sWild.brains[2];b->intent=(struct AtlasIntent){0};
            bool possible=FALSE;
            for(unsigned d=1;d<=4;d++)if(!(shut&(1u<<(d-1))) && Distance(dx-sX[d],dy-sY[d])>dist)possible=TRUE;
            struct AtlasRoam pool={.seed=seed,.version=34};
            struct AtlasTrack *t=AtlasRoam_Attach(&pool,&key,CX,CY);assert(t);t->live=FALSE;
            AtlasBehavior_RecordFacing(1,face);
            assert(DangerNative(2,&gObjectEvents[3],CX,CY));assert(sDangerNative[2].cue==DANGER_SIGHT);
            assert(DangerDetached(&pool,t,CX,CY,NULL,Permit,NULL));assert(sFieldMind[0].danger==DANGER_SIGHT);
            int sx=AtlasRoam_Delta(t->x,CX),sy=t->y-CY;
            bool host=b->intent.walk,off=sx||sy;
            badNative+=host!=possible;badDetached+=off!=possible;
            if(host) {
                unsigned d=b->intent.direction;
                wrong+=!!(shut&(1u<<(d-1))) || Distance(dx-sX[d],dy-sY[d])<=dist
                    || (!(shut&(1u<<(back-1))) && d!=back);
            }
            if(off)wrong+=Distance(sx,sy)!=1 || Distance(dx-sx,dy-sy)<=dist;
            mismatch+=host!=off || (host && (sX[b->intent.direction]!=sx || sY[b->intent.direction]!=sy));
            assert(!DangerNative(2,&gObjectEvents[3],CX,CY));
            assert(!DangerDetached(&pool,t,CX+sx,CY+sy,NULL,Permit,NULL));
            pairs++;
        }
    }
    if (!badNative && !badDetached && !wrong && !mismatch) {
        SharedExit(); GuardCases(seed);
        puts("Checked both crowd schedules, retained trail, departed occupant, occupied cell, water, elevation, leash, cry without identity, active fight/retreat, last-moment collision, and expiry.");
    }
    printf("Danger exits: %u paired layouts; native mismatches=%u detached mismatches=%u bad moves=%u cross-tier mismatches=%u\n",
        pairs,badNative,badDetached,wrong,mismatch);fflush(stdout);
    return !!(badNative||badDetached||wrong||mismatch);
}
