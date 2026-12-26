// Source-backed tactical decisions with exactly three ordinary actor slots.
// Native animation/coordinates remain the emulator's separate responsibility.
#include "behavior_fixture.h"
#include <stdlib.h>
#define D sDuel[0]
static void setup(u16 aSpecies,u16 bSpecies,unsigned gap,unsigned temper)
{
    memset(gObjectEvents,0,sizeof gObjectEvents);memset(gSprites,0,sizeof gSprites);
    memset(&roster,0,sizeof roster);memset(&sWild,0,sizeof sWild);
    memset(sDuel,0,sizeof sDuel);memset(&sForage,0,sizeof sForage);
    memset(sRetreat,0,sizeof sRetreat);memset(&sCalls,0,sizeof sCalls);
    AtlasRelations_Reset(&sRelations);AtlasDuel_Reset();AtlasBehavior_ResetFarm();
    gAtlasWorldSeed=sForage.seed=17;openField=1;closed=locked=wall=flower=waterColumn=0;
    longitude=25;gObjectEvents[0]=(struct ObjectEvent){.active=1,.isPlayer=1,.currentCoords={25,10}};
    for(unsigned i=0;i<3;i++)
    {
        unsigned n=i+1; int x=i==0?10:i==1?10+(int)gap:17,y=i==2?14:10;
        roster.slots[i]=(struct AtlasActorAdmissionSlot){.generation=n,.state=ATLAS_ACTOR_LIVE,.localId=100+i,
            .bound=TRUE,.binding={.objectEventId=n,.spriteId=n}};
        assert(AtlasActor_MakeSpawnKey(&roster.slots[i].key,17,x,y,i==0?aSpecies:i==1?bSpecies:SPECIES_ZIGZAGOON,34));
        gObjectEvents[n]=(struct ObjectEvent){.active=1,.localId=100+(int)i,.spriteId=n,.currentCoords={x,y},
                         .previousCoords={x,y},.facingDirection=i==0?DIR_EAST:DIR_WEST};
        gSprites[n].inUse=1;gSprites[n].data[0]=n;
        sWild.brains[i]=(struct Brain){.generation=n,.temper=i==1?temper:AR_STEADY,.rest=240};
    }
    AtlasCombat_BeginContext(&D,ENCOUNTER_BOUNDARY,0,1,10,10);
    assert(D.active);
}
static bool plan(unsigned k)
{
    struct ObjectEvent *actors[]={&gObjectEvents[1],&gObjectEvents[2]};
    return PlanAttack(&D,&roster,actors,k);
}
static void tick(void){assert(AtlasCombat_TickAt(&D,&roster,10,10));}
static void direct(unsigned lead,unsigned remaining)
{
    D.action[0]=(struct AtlasAction){.phase=DUEL_WINDUP,.move=FIELD_ROCK_THROW,
                .aimX=2,.aimY=lead?1:0,.lead=lead,.remaining=remaining};
    D.action[1].remaining=150;
}
static void motionContract(void)
{
    unsigned positions=0,releases=0;
    for(unsigned m=0;m<=FIELD_ROCK_THROW;m++)
    for(int dx=-3;dx<=3;dx++)for(int dy=-3;dy<=3;dy++)
    for(unsigned t=1;t<=72;t++)
    {
        struct AtlasAction a={.phase=DUEL_WINDUP,.remaining=t,.move=m,.aimX=dx,.aimY=dy};
        int x,y;unsigned f;
        AtlasMotion_Body(&a,&x,&y);assert(x>=-7 && x<=7 && y>=-8 && y<=8);
        if(m!=FIELD_TACKLE) {
            AtlasMotion_Shot(&a,&x,&y,&f);
            if(t>16)assert(x==dx*16 && y==dy*16 && (f==25 || f==31));
            else {
                int step=17-(int)t;
                assert(x==dx*step);
                if(m==FIELD_ROCK_THROW)assert(f==27 && dy*step-y>=0 && dy*step-y<=12);
                else assert(y==dy*step && (f==26 || (f>=32 && f<=34)));
                if(t==1)assert(x==dx*16 && y==dy*16);
            }
        }
        positions++;
    }
    for(unsigned m=0;m<=FIELD_ROCK_THROW;m++)
    for(int outcome=0;outcome<3;outcome++)
    {
        int gap=m==FIELD_TACKLE?1:2;
        setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,gap,AR_STEADY);
        memset(landEvents,0,sizeof landEvents);
        direct(0,1); D.action[0].move=m;D.action[0].aimX=gap;
        if(outcome==1) {D.action[0].aimY=1;D.action[0].lead=DIR_SOUTH;}
        if(outcome==2){D.action[0].missed=1;}
        tick();
        assert((AtlasDuel_Health(&roster.slots[1].key).hp<12)==(outcome==0));
        assert(landEvents[ATLAS_LAND_CONTACT]==(unsigned)(outcome==0));
        assert(landEvents[ATLAS_LAND_GRIT]==(unsigned)(outcome==1 && m==FIELD_ROCK_THROW));
        assert(landEvents[ATLAS_LAND_SPLASH]==(unsigned)(outcome==1 && m==FIELD_WATER_GUN));
        releases++;
    }
    setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,2,AR_STEADY);
    u8 action;
    for(unsigned q=0;q<5;q++)
    {
        unsigned slot=q==1?0:1;
        if(q==3)closed=1;
        if(q==4){closed=0;assert(AtlasDuel_Hit(&roster.slots[1].key,3));}
        AtlasIntent_Offer(&sWild.brains[slot].intent,q==2?INTENT_POSITION:INTENT_EVADE,DIR_NORTH,TRUE);
        assert(AtlasBehavior_Action(&gObjectEvents[1+slot],&action));
        assert(action==(q==3?DIR_NORTH:(q==0?16:8)+DIR_NORTH));
    }
    // A successful, real exchange evasion is the only consumer which may
    // change the movement schedule. Ordinary kiting, non-exchange requests,
    // a late blocker, expired ownership, or a step in progress must not.
    for (unsigned scenario=0;scenario<7;scenario++) {
        setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,2,AR_STEADY);
        struct ObjectEvent *actor=&gObjectEvents[2];
        unsigned source=scenario==2 ? INTENT_SOURCE_ORDINARY : INTENT_SOURCE_EXCHANGE;
        assert(AtlasIntent_Offer(&sWild.brains[1].intent,scenario==1?INTENT_POSITION:INTENT_EVADE,DIR_SOUTH,TRUE));
        sWild.brains[1].intent.source=source;
        if(scenario==3)closed=1;
        if(scenario==4)D.active=0;
        if(scenario==5)actor->singleMovementActive=1;
        if(scenario==6)assert(AtlasDuel_Hit(&roster.slots[1].key,3));
        u8 face=255,dir=255,act=255;
        bool ok=AtlasBehavior_ActionFacing(actor,&act,&face,&dir);
        assert(ok==(scenario!=3 && scenario!=4));
        assert(dir==((scenario==0 || scenario==6)?DIR_SOUTH:DIR_NONE));
        if(dir)assert(act==(scenario==6?8:16)+DIR_SOUTH);
    }
    printf("PASS %u pose/trajectory samples, %u direct/miss/cancel Tackle/Water Gun/Rock Throw resolutions and five native gait dispatch cases\n",positions,releases);
}
// Exercise both policy and the native consumer: a decision is not a step
// unless the same life and legal destination survive until consumption.
static void footworkContract(void)
{
    unsigned lanes=0,blocks=0; u8 face,action,evadeDir;
    for(unsigned k=0;k<2;k++)for(unsigned heading=0;heading<4;heading++)
    {
        setup(k?SPECIES_GEODUDE:SPECIES_ZIGZAGOON,k?SPECIES_ZIGZAGOON:SPECIES_GEODUDE,2,AR_STEADY);
        struct ObjectEvent *actors[]={&gObjectEvents[1],&gObjectEvents[2]};
        int dx=sX[heading+1],dy=sY[heading+1];
        for(unsigned j=0;j<2;j++)
        {
            D.x[j]=(j?1:-1)*dx;D.y[j]=(j?1:-1)*dy;
            actors[j]->currentCoords.x=10+D.x[j];actors[j]->currentCoords.y=10+D.y[j];
            actors[j]->facingDirection=j?Toward(-dx,-dy):Toward(dx,dy);
        }
        struct AtlasAction saved=D.action[k];
        D.elapsed=12+k;D.action[k].phase=DUEL_WARNING;D.action[k].remaining=44;
        int ox=D.x[k],oy=D.y[k];
        assert(Footwork(&D,&roster,actors,k));
        unsigned dir=sWild.brains[k].intent.direction;
        assert(D.x[k]==ox+sX[dir] && D.y[k]==oy+sY[dir] && Distance(D.x[k],D.y[k])<=2);
        assert(sWild.brains[k].intent.source==INTENT_SOURCE_EXCHANGE);
        assert(AtlasBehavior_ActionFacing(actors[k],&action,&face,&evadeDir) && action==16+dir);
        assert(face==actors[k]->facingDirection && face!=dir && !evadeDir);
        D.x[k]=ox;D.y[k]=oy;lanes++;
        for(unsigned veto=0;veto<8;veto++)
        {
            D.action[k]=(struct AtlasAction){.phase=DUEL_WARNING,.remaining=44};
            D.action[k^1]=saved;closed=excursionRangeBlocked=0;
            actors[k]->facingDirection=k?Toward(-dx,-dy):Toward(dx,dy);
            if(veto==0)closed=1;
            if(veto==1)excursionRangeBlocked=1;
            if(veto==2)D.action[k].phase=DUEL_WINDUP;
            if(veto==3)D.action[k].phase=DUEL_STAGGER;
            if(veto==4)D.action[k^1].phase=DUEL_WINDUP;
            if(veto==5)actors[k]->facingDirection=k?Toward(dx,dy):Toward(-dx,-dy);
            if(veto==6)actors[k]->singleMovementActive=1;
            if(veto==7)D.elapsed++;
            assert(!Footwork(&D,&roster,actors,k) && D.x[k]==ox && D.y[k]==oy);
            actors[k]->singleMovementActive=0;D.elapsed=12+k;blocks++;
        }
        closed=excursionRangeBlocked=0;D.action[k].phase=DUEL_WARNING;D.action[k].remaining=44;
        assert(Footwork(&D,&roster,actors,k));closed=1;
        assert(!AtlasBehavior_ActionFacing(actors[k],&action,&face,&evadeDir) && !face && !evadeDir);
        closed=0;D.x[k]=ox;D.y[k]=oy;
        assert(Footwork(&D,&roster,actors,k));D.active=0;
        assert(!AtlasBehavior_ActionFacing(actors[k],&action,&face,&evadeDir) && !face && !evadeDir);
    }
    for(unsigned q=0;q<4;q++)
    {
        setup(SPECIES_ZIGZAGOON,SPECIES_ZIGZAGOON,1,AR_STEADY);
        D.action[0].steps=q==0?0:1;
        if(q==2)assert(AtlasDuel_Hit(&roster.slots[0].key,3));
        if(q==3)D.action[1]=(struct AtlasAction){.phase=DUEL_RECOVERY,.remaining=22,.missed=1};
        assert(plan(0) && D.action[0].phase==DUEL_WINDUP && D.action[0].move==FIELD_TACKLE);
        assert(D.action[0].remaining==(q==3?20:q==1?24:48));
    }
    printf("PASS %u cardinal approaches/opposed actual strafe gaits, %u perception/terrain/timing vetoes, late collision and cancelled ownership\n",lanes,blocks);
}
static void learnedContract(void)
{
    const u16 species[]={SPECIES_MAREEP,SPECIES_TORKOAL,SPECIES_CHIKORITA};
    const enum AtlasMove moves[]={FIELD_THUNDER_SHOCK,FIELD_EMBER,FIELD_RAZOR_LEAF};
    const enum AtlasStyle styles[]={STYLE_SPARK,STYLE_EMBER,STYLE_LEAF};
    const unsigned radii[]={2,3,3},wind[]={40,54,46},counters[]={38,44,40},rest[]={50,36,52};
    unsigned launches=0,blocked=0,trajectories=0;
    for(unsigned i=0;i<3;i++) {
        const enum AtlasMove m=moves[i]; const struct AtlasMoveProfile *p=AtlasTactics_Profile(m);
        assert(p->reach==radii[i] && p->windup==wind[i] && p->counter==counters[i] && p->recovery==rest[i]);
        assert(AtlasTactics_Attack(styles[i],1)==FIELD_TACKLE);
        for(int x=-4;x<=4;x++)for(int y=-4;y<=4;y++)
            assert(!!AtlasTactics_InReach(styles[i],x,y)==((!x!=!y) && abs(x)+abs(y)<=(int)radii[i]));
        for(int axis=1;axis<=4;axis++)for(unsigned t=1;t<=wind[i];t++) {
            struct AtlasAction a={.phase=DUEL_WINDUP,.move=m,.remaining=t,.aimX=radii[i]*sX[axis],.aimY=radii[i]*sY[axis]};
            int x,y;unsigned img;AtlasMotion_Shot(&a,&x,&y,&img);
            if(t>16 || t==1) {assert(x==16*a.aimX && y==16*a.aimY);}
            if(t>16)assert(img==ATLAS_FX_AIM || img==ATLAS_FX_FOCUS);
            else {
                assert(img>=ATLAS_FX_BOLT_A+2*i && img<=ATLAS_FX_BOLT_B+2*i);
                assert(abs(x)<=16*(int)radii[i]+4 && abs(y)<=16*(int)radii[i]+4);
            }
            trajectories++;
        }
        for(unsigned gap=2;gap<=radii[i];gap++) {
            for(unsigned scenario=0;scenario<5;scenario++) {
                setup(species[i],SPECIES_ZIGZAGOON,gap,AR_STEADY);
                memset(landEvents,0,sizeof landEvents);
                D.action[0].steps=3; // bounded reposition allowance already spent
                D.action[1].remaining=150;
                assert(plan(0) && D.action[0].phase==DUEL_WINDUP && D.action[0].move==m);
                assert(D.action[0].remaining==wind[i] && D.action[0].aimX==(int)gap && !D.action[0].aimY);
                D.action[0].remaining=1; // isolate ordinary final-tick ownership/geometry
                if(scenario==1){D.action[0].lead=DIR_SOUTH;D.action[0].aimY=1;}
                if(scenario==2)D.action[0].missed=1;
                if(scenario==3){gObjectEvents[3].currentCoords.x=11;gObjectEvents[3].currentCoords.y=10;}
                if(scenario==4){roster.slots[1].generation++;sWild.brains[1].generation++;}
                bool result=AtlasCombat_TickAt(&D,&roster,10,10);
                unsigned delta=12-AtlasDuel_Health(&roster.slots[1].key).hp;
                assert((scenario<3)==result || (!result && scenario==0 && delta==4));
                assert(delta==(scenario==0?AtlasTactics_Damage(m,gap,0):0));
                assert(landEvents[ATLAS_LAND_CONTACT]==(scenario==0));
                assert(landEvents[AtlasMotion_MissKind(m)]==(scenario==1));
                assert(AtlasDuel_Health(&roster.slots[2].key).hp==12);
                if(scenario<3)launches++;else blocked++;
            }
        }
    }
    setup(SPECIES_MAREEP,SPECIES_GEODUDE,2,AR_STEADY);D.action[0].steps=3;
    assert(!plan(0)); // no electric attack into a Ground-type
    direct(0,1);D.action[0].move=FIELD_THUNDER_SHOCK;tick();
    assert(D.action[0].missed && AtlasDuel_Health(&roster.slots[1].key).hp==12);
    assert(AtlasTactics_LearnedStyle(KNOWS_SPARK|KNOWS_LEAF,2)==STYLE_SPARK);
    assert(AtlasTactics_LearnedStyle(KNOWS_SPARK|KNOWS_LEAF,3)==STYLE_LEAF);
    assert(AtlasTactics_LearnedStyle(0,3)==STYLE_CLOSE);
    printf("PASS learned moves: %u rendered motion samples; %u hit, sidestep and cancelled releases; %u blocked/stale-life rejections, Ground immunity and untouched bystander\n",trajectories,launches,blocked);
}
int main(void)
{
    learnedContract();
    motionContract();
    footworkContract();
    // Every candidate is bounded to four steps from the dispute. Only an
    // available move in a cardinal lane can attack; all actors can tackle.
    unsigned n=0;
    for(unsigned style=0;style<=STYLE_ROCK;style++)
        for(int x=-5;x<=5;x++)for(int y=-5;y<=5;y++,n++)
        {
            int d=Distance(x,y);
            assert(AtlasTactics_InReach(style,x,y)==((!x||!y)&&d>=1&&d<=(style==STYLE_CLOSE?1:3)));
            if(style==STYLE_CLOSE || d==1)assert(AtlasTactics_Attack(style,d)==FIELD_TACKLE);
        }
    const unsigned gaps[]={2,3};
    for(unsigned j=0;j<2;j++)
    {
        // Same individual holds both ends of its useful band, instead of
        // spending time moving inward whilst its existing shot would reach.
        setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,gaps[j],AR_STEADY);
        assert(plan(0)&&D.action[0].phase==DUEL_WINDUP&&D.action[0].move==FIELD_ROCK_THROW);
        assert(!sWild.brains[0].intent.walk && !D.action[0].steps);
        assert(plan(1)&&D.action[1].phase==DUEL_POSITION&&sWild.brains[1].intent.direction==DIR_WEST);
    }
    // Same shooter and coordinates. A new inward step (not stale previous
    // coordinates) changes its plan. Neither endpoint nor bystander gets hit.
    setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,2,AR_STEADY);
    gObjectEvents[2].previousCoords.x++;
    assert(plan(0)&&D.action[0].phase==DUEL_WINDUP);
    setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,2,AR_STEADY);
    gObjectEvents[2].previousCoords.x++;gObjectEvents[2].singleMovementActive=1;
    assert(plan(0)&&D.action[0].phase==DUEL_POSITION&&sWild.brains[0].intent.direction==DIR_WEST);
    setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,2,AR_STEADY);
    assert(AtlasDuel_Hit(&roster.slots[0].key,3));
    assert(plan(0)&&D.action[0].phase==DUEL_POSITION&&sWild.brains[0].intent.direction==DIR_WEST);
    setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,2,AR_STEADY);
    D.action[1]=(struct AtlasAction){.phase=DUEL_RECOVERY,.missed=1,.remaining=20};
    assert(AtlasDuel_Hit(&roster.slots[0].key,3));
    assert(plan(0)&&D.action[0].phase==DUEL_WINDUP&&D.action[0].remaining==40);
    // The readout is the observable marked square, not future dodge intent.
    // A cautious actor outside the ring doesn't walk into a predicted shot.
    setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,2,AR_STEADY);direct(DIR_SOUTH,35);
    tick();assert(!D.dodgeCooldown[1]);for(int t=0;t<34;t++)tick();
    assert(D.action[0].missed&&AtlasDuel_Health(&roster.slots[1].key).hp==12);
    setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,2,AR_STEADY);direct(0,35);
    tick();assert(D.dodgeCooldown[1]&&sWild.brains[1].intent.priority==INTENT_EVADE);
    u8 dir=sWild.brains[1].intent.direction;assert(dir==DIR_NORTH||dir==DIR_SOUTH);
    gObjectEvents[2].currentCoords.y+=sY[dir];for(int t=0;t<34;t++)tick();
    assert(D.action[0].missed&&AtlasDuel_Health(&roster.slots[1].key).hp==12);
    // A healthy quick defender either misses the one cue by looking away
    // or is boxed in on both sides. Opening the lane a tick later is too
    // late: no retried blink or immunity, and the real attack applies HP.
    for(unsigned block=0;block<2;block++) {
        setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,2,AR_STEADY);direct(0,35);
        if(block)narrowLane=1;else gObjectEvents[2].facingDirection=DIR_EAST;
        tick();assert(!D.dodgeCooldown[1]);
        narrowLane=0;gObjectEvents[2].facingDirection=DIR_WEST;
        for(unsigned t=0;t<34;t++)tick();
        assert(!D.dodgeCooldown[1] && !D.action[0].missed);
        assert(AtlasDuel_Health(&roster.slots[1].key).hp<12 && AtlasDuel_Health(&roster.slots[2].key).hp==12);
    }
    // Slower defenders have a later cue. They may miss it due to native
    // movement or facing. No perfect second read on the very next tick.
    setup(SPECIES_GEODUDE,SPECIES_GEODUDE,2,AR_STEADY);direct(0,35);
    for(int t=0;t<5;t++){tick();}assert(!D.dodgeCooldown[1]);
    gObjectEvents[2].facingDirection=DIR_EAST;tick();assert(!D.dodgeCooldown[1]);
    gObjectEvents[2].facingDirection=DIR_WEST;tick();assert(!D.dodgeCooldown[1]);
    setup(SPECIES_GEODUDE,SPECIES_GEODUDE,2,AR_STEADY);direct(0,30);
    tick();assert(D.dodgeCooldown[1]);
    setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,2,AR_STEADY);direct(0,35);
    D.action[1]=(struct AtlasAction){.phase=DUEL_WINDUP,.remaining=22,.move=FIELD_ROCK_THROW,.aimX=-2};
    tick();assert(!D.dodgeCooldown[1] && D.action[1].phase==DUEL_WINDUP);
    setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,2,AR_STEADY);direct(0,35);
    closed=1;tick();assert(!D.dodgeCooldown[1]);closed=0;
    gObjectEvents[3].currentCoords.x=11;gObjectEvents[3].currentCoords.y=10;
    assert(!AtlasCombat_TickAt(&D,&roster,10,10)&&AtlasDuel_Health(&roster.slots[2].key).hp==12);
    AtlasCombat_End(&D);assert(!D.active);assert(!AtlasCombat_TickAt(&D,&roster,10,10));
    // A voluntary territorial yield must actually walk away. It deliberately
    // sets no food avoidance flag and does not need a pretend berry patch.
    setup(SPECIES_GEODUDE,SPECIES_ZIGZAGOON,2,AR_STEADY);
    assert(AtlasDuel_Hit(&roster.slots[0].key,4));
    assert(!plan(0) && sRetreat[0].remaining && !sForage.actor[0].avoid);
    AtlasCombat_End(&D);unsigned moved=0;
    for(unsigned n=0;n<48;n++){
        AtlasBehavior_Tick(&roster,longitude,10,NULL,NULL);
        if(sWild.brains[0].intent.priority==INTENT_FLEE)
        {assert(sWild.brains[0].intent.walk && sWild.brains[0].intent.direction==DIR_WEST);moved++;}
    }
    assert(moved && !D.active && !sForage.active && !sForage.actor[0].avoid);
    printf("PASS %u move-reach layouts; holding, approach, visible pressure, counter, lead refusal, real miss, slow/missed cue, recovery, blocked ally lane and disengagement\n",n);
    return 0;
}
