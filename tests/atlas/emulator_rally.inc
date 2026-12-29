/* Politoed/Poliwhirl gathering qualification.
 * The production route uses genuine geography/keys and the unmodified habitat
 * table. The separate fixture copy substitutes only three wetland pool
 * indices. If needed, that scene uses native, range-checked placement/facing
 * to present two real born actors to one another. Ordinary native scheduled
 * observations must earn familiarity; no relation, HP, voice, intent,
 * temperament, receipt, decision turn or movement result is written.
 */
struct RallyPair
{
    unsigned leader,follower;
    uint32_t lg,fg;
    uint8_t lkey[16],fkey[16];
    unsigned initialL,initialF,maxL,maxF;
};
struct RallyPending
{
    unsigned life,face,qualified;
    int x,y;
    uint32_t lg,fg;
};
struct RallyMove
{
    uint32_t fg,lg;
    unsigned dir,seen;
    int x,y,lx,ly;
};
static struct RallyPair rallyPair;
static struct RallyPending rallyPending;
static struct RallyMove rallyMove;
static uint32_t rallyCalls,rallyBrains,rallyRelations,rallyGroup,rallyMap,rallyPatch,rallyDuel,rallyRetreat;
static uint32_t rallySave,rallyUpdating,rallyCamera;
static unsigned rallyPairs,rallyEmitted,rallyAttention,rallyFollow,rallyMaxL,rallyMaxF,rallyPrepared,rallyLearned;
static const int rallyDX[]={0,0,0,-1,1},rallyDY[]={0,1,-1,0,0};
static unsigned rallyOpposite(unsigned d){return d==1?2:d==2?1:d==3?4:3;}
static int rallyDist(int x,int y,int bx,int by){return abs(x-bx)+abs(y-by);}
static bool rallyBoundary(void)
{
    return !core->busRead8(core,rallyUpdating)&&!core->busRead8(core,rallyCamera);
}
static unsigned rallyCalm(unsigned i,unsigned j){return core->busRead8(core,rallyRelations+4*(3*i+j));}
static unsigned rallyWary(unsigned i,unsigned j){return core->busRead8(core,rallyRelations+4*(3*i+j)+2);}
static bool rallyLive(const struct RallyPair *a)
{
    if(!a->lg||!a->fg||a->leader>=3||a->follower>=3||a->leader==a->follower||!rallyBoundary())return false;
    struct ActorView v=actors();
    unsigned i=a->leader,j=a->follower;
    if(!(v.mask&(1u<<i))||!(v.mask&(1u<<j))||v.generation[i]!=a->lg||v.generation[j]!=a->fg
       ||core->busRead32(core,rallyBrains+28*i)!=a->lg||core->busRead32(core,rallyBrains+28*j)!=a->fg
       ||core->busRead16(core,rosterAddr+28*i+12)!=SPECIES_POLITOED
       ||core->busRead16(core,rosterAddr+28*j+12)!=SPECIES_POLIWHIRL
       ||((core->busRead32(core,rosterAddr+28*i+4)>>27)&3)
       ||((core->busRead32(core,rosterAddr+28*j+4)>>27)&3))return false;
    uint8_t key[16];bytes(rosterAddr+28*i,key,16);if(memcmp(key,a->lkey,16))return false;
    bytes(rosterAddr+28*j,key,16);return !memcmp(key,a->fkey,16);
}
static bool rallyMutual(const struct RallyPair*a)
{
    return rallyCalm(a->leader,a->follower)==10 && rallyCalm(a->follower,a->leader)==10
       && !rallyWary(a->leader,a->follower)&&!rallyWary(a->follower,a->leader);
}
static bool rallyFind(void)
{
    if(!rallyBoundary())return false;
    if(rallyLive(&rallyPair))return true;
    struct ActorView v=actors();
    for(unsigned i=0;i<3;i++)for(unsigned j=0;j<3;j++)
    {
        if(i==j||!(v.mask&(1u<<i))||!(v.mask&(1u<<j))
           ||core->busRead16(core,rosterAddr+28*i+12)!=SPECIES_POLITOED
           ||core->busRead16(core,rosterAddr+28*j+12)!=SPECIES_POLIWHIRL
           ||core->busRead32(core,rallyBrains+28*i)!=v.generation[i]
           ||core->busRead32(core,rallyBrains+28*j)!=v.generation[j]
           ||((core->busRead32(core,rosterAddr+28*i+4)>>27)&3)
           ||((core->busRead32(core,rosterAddr+28*j+4)>>27)&3))continue;
        rallyPair=(struct RallyPair){.leader=i,.follower=j,.lg=v.generation[i],.fg=v.generation[j],
             .initialL=rallyCalm(i,j),.initialF=rallyCalm(j,i)};
        bytes(rosterAddr+28*i,rallyPair.lkey,16);bytes(rosterAddr+28*j,rallyPair.fkey,16);
        if(rallyPair.lg && rallyPairs)printf("RALLY prior pair partial evidence emitted=%u attention=%u follow=%u; resetting for new life\n",rallyEmitted,rallyAttention,rallyFollow);
        rallyEmitted=rallyAttention=rallyFollow=rallyLearned=0;
        rallyPending=(struct RallyPending){0};rallyMove=(struct RallyMove){0};rallyPairs++;
        printf("RALLY genuine native pair slots=%u,%u generations=%u,%u calm at first observation=%u,%u\n",
               i,j,rallyPair.lg,rallyPair.fg,rallyPair.initialL,rallyPair.initialF);
        return true;
    }
    return false;
}
static bool rallyVoice(const struct RallyPair *a,bool pending)
{
    uint32_t p=rallyCalls+8*a->leader;
    return core->busRead32(core,p)==a->lg && core->busRead8(core,p+6)==ATLAS_CALL_RALLY
        && core->busRead8(core,p+7)>0 && core->busRead8(core,p+7)<=ATLAS_RALLY_TICKS
        && core->busRead32(core,rallyCalls+8*a->follower)==a->fg
        && (!pending||(core->busRead8(core,p+4)&(1u<<a->follower)));
}
static void rallyObserve(void)
{
    if(!rallyFind())return;
    struct RallyPair *a=&rallyPair;
    unsigned i=a->leader,j=a->follower;
    unsigned ca=rallyCalm(i,j),cb=rallyCalm(j,i);
    if(ca>a->maxL||cb>a->maxF)
    {
        if(ca>a->maxL)a->maxL=ca;
        if(cb>a->maxF)a->maxF=cb;
        if(ca>rallyMaxL)rallyMaxL=ca;
        if(cb>rallyMaxF)rallyMaxF=cb;
        printf("RALLY native individual recognition caller=%u/%u recipient=%u/%u calm=%u,%u\n",i,a->lg,j,a->fg,ca,cb);
    }
    if(rallyMutual(a)&&!rallyLearned){rallyLearned=1;shot("build/atlas-emulator/rally-familiar.ppm");}
    struct ActorView v=actors();
    unsigned distance=rallyDist(v.x[i],v.y[i],v.x[j],v.y[j]);
    uint32_t voice=rallyCalls+8*i;
    unsigned life=core->busRead8(core,voice+7);
    if(rallyVoice(a,true)&&rallyMutual(a)&&distance>=3&&distance<=5)
    {
        // The dedicated RALLY payload is native: no copied enemy position,
        // forced target or input. See the speaker's real decision cadence.
        unsigned qualified=rallyPending.qualified;
        if(rallyPending.lg!=a->lg||rallyPending.fg!=a->fg||life>rallyPending.life)
        {
            qualified=0;
            if(core->busRead8(core,rallyBrains+28*i+25)%ATLAS_RALLY_DECISIONS==0)
            {
                rallyEmitted++;qualified=1;
                printf("RALLY native emitted caller=%u/gen%u listener=%u/gen%u lifetime=%u distance=%u mutual calm=10,10\n",
                       i,a->lg,j,a->fg,life,distance);
                shot("build/atlas-emulator/rally-emitted.ppm");
            }
        }
        rallyPending=(struct RallyPending){life,actorDirection(j),qualified,v.x[j],v.y[j],a->lg,a->fg};
    }
    else if(rallyPending.lg==a->lg && rallyPending.fg==a->fg && rallyVoice(a,false)
            && !(core->busRead8(core,voice+4)&(1u<<j)) && life<=rallyPending.life)
    {
        // A normal complete-frame turn is sufficient only if it changed to
        // the caller, with no walk, no changed tile, and real native sprite.
        unsigned face=towards((int)v.x[i]-v.x[j],(int)v.y[i]-v.y[j]);
        uint32_t brain=rallyBrains+28*j;
        if(rallyPending.qualified&&rallyMutual(a)&&distance>=3&&distance<=5&&face!=rallyPending.face
           && (int)v.x[j]==rallyPending.x&&(int)v.y[j]==rallyPending.y
           && actorDirection(j)==face&&!core->busRead8(core,brain+26)
           && !(core->busRead8(core,brain+27)&1) && warningControlRenderedTurn(j,face)
           && !core->busRead8(core,brain+20)&&!core->busRead8(core,brain+22))
        {
            rallyAttention++;
            printf("RALLY complete-frame audience and stationary turn witness (no instruction trace); direction %u->%u, caller=%u/gen%u follower=%u/gen%u\n",
                   rallyPending.face,face,i,a->lg,j,a->fg);
            shot("build/atlas-emulator/rally-response.ppm");
        }
        rallyPending=(struct RallyPending){0};
    }
    else if(!rallyVoice(a,false))rallyPending=(struct RallyPending){0};

    // Separate qualification: accepted original group receipt with native
    // actual one-tile displacement toward the guide; an audible cue itself
    // does NOT authorize movement.
    for(unsigned s=0;s<3;s++)
    {
        uint32_t p=rallyGroup+12*s;
        unsigned act=core->busRead8(core,p+9),target=core->busRead8(core,p+8),state=core->busRead8(core,p+11);
        if(s==i&&target==j&&core->busRead32(core,p)==a->lg&&core->busRead32(core,p+4)==a->fg&&act)
            assert(act==1); // leader can separate, never follow its follower.
        if(s!=j||target!=i||act!=2||!rallyMutual(a)||core->busRead32(core,p)!=a->fg||core->busRead32(core,p+4)!=a->lg)
            continue;
        unsigned dir=core->busRead8(core,p+10);assert(dir>=1&&dir<=4&&(state==1||state==3));
        uint32_t obj=fixtureObject(j);
        if(state==1)
        {
            rallyMove=(struct RallyMove){a->fg,a->lg,dir,0,v.x[j],v.y[j],v.x[i],v.y[i]};
            continue;
        }
        bool same=rallyMove.fg==a->fg&&rallyMove.lg==a->lg&&rallyMove.dir==dir;
        if(same&&rallyMove.seen)continue;
        if(!same)rallyMove=(struct RallyMove){a->fg,a->lg,dir,0,
           core->busRead16(core,obj+0x14),core->busRead16(core,obj+0x16),v.x[i],v.y[i]};
        int before=rallyDist(rallyMove.x,rallyMove.y,rallyMove.lx,rallyMove.ly),
            after=rallyDist(v.x[j],v.y[j],rallyMove.lx,rallyMove.ly);
        if((int)v.x[j]-rallyMove.x!=rallyDX[dir]||(int)v.y[j]-rallyMove.y!=rallyDY[dir]
           ||before<=2||after>=before||after<2||distance<2
           ||(core->busRead8(core,obj)&0x42)||(core->busRead8(core,obj+1)&1))continue;
        rallyMove.seen=1;rallyFollow++;
        printf("RALLY native voluntary cohesion follower=%u/gen%u guide=%u/gen%u dir=%u distance=%d->%d calm=10,10 state=accepted\n",
               j,a->fg,i,a->lg,dir,before,after);
        shot("build/atlas-emulator/rally-follow.ppm");
    }
}
static bool rallyIdle(unsigned slot);
static bool rallyTrace(const struct RallyPair *a);
static unsigned rallyNaturalTrace;
static bool rallyNatural;
static bool rallyDone(void){return rallyLearned&&rallyPair.initialL<10&&rallyPair.initialF<10&&rallyEmitted&&rallyAttention&&rallyFollow;}
static void rallyFrames(unsigned keys,unsigned n)
{
    for(unsigned i=0;i<n&&!rallyDone();i++)
    {
        frames(keys,1);rallyObserve();
        if(rallyNatural&&!keys&&rallyEmitted&&!rallyAttention&&rallyNaturalTrace<6
           &&rallyLive(&rallyPair)&&rallyPending.qualified&&rallyVoice(&rallyPair,true)
           &&core->busRead8(core,rallyBrains+84)==4*rallyPair.follower
           &&rallyIdle(rallyPair.follower))
        {
            rallyNaturalTrace++;
            rallyTrace(&rallyPair);
        }
    }
}
static void rallyWalkTo(int tx,int ty)
{
    unsigned stalled=0;
    for(unsigned t=0;t<220&&!rallyDone();t++)
    {
        uint32_t save=core->busRead32(core,rallySave);
        int x=huntX((int16_t)core->busRead16(core,save)+7),y=huntY((int16_t)core->busRead16(core,save+2)+7);
        int distance=abs(huntDelta(x,tx))+abs(y-ty);
        if(!(t%40))printf("RALLY real key route player=%d,%d goal=%d,%d d=%d\n",x,y,tx,ty,distance);
        if(distance<=1)break;
        unsigned key=huntRouteKey(save,tx,ty);if(!key)break;
        rallyFrames(distance>20?key|2:key,distance>20?8:16);rallyFrames(0,24);
        save=core->busRead32(core,rallySave);
        if(x==huntX((int16_t)core->busRead16(core,save)+7)&&y==huntY((int16_t)core->busRead16(core,save+2)+7))
        {if(++stalled>=9)break;}else stalled=0;
    }
}
static bool rallyIdle(unsigned slot)
{
    uint32_t o=fixtureObject(slot),b=rallyBrains+28*slot;
    return !(core->busRead8(core,o)&0x42)&&!(core->busRead8(core,o+1)&1)
        && !core->busRead8(core,b+20)&&!core->busRead8(core,b+22)
        && !core->busRead8(core,rallyRetreat+4*slot)
        && !core->busRead8(core,rallyPatch+8*slot+2)
        && !core->busRead8(core,rallyPatch+8*slot+3)
        && !core->busRead8(core,rallyDuel+20)
        && !core->busRead8(core,b+26);
}
struct RallyScene {int lx,ly,fx,fy;unsigned faceL,faceF;};
static bool rallyDryTile(uint32_t map,int x,int y,int px,int py,unsigned i,unsigned j)
{
    if(x<1||x>=34||y<1||y>=33||abs(x-px)>7||abs(y-py)>5||rallyDist(x,y,px,py)<4)return false;
    unsigned tile=core->busRead16(core,map+2*(35*y+x)),id=tile&1023;
    if((tile&0x0c00)||(id>=512&&id<887)||(id>=288&&id<=291)||(tile>>12)!=3)return false;
    for(unsigned k=0;k<16;k++)
    {
        uint32_t obj=objectsAddr+36*k;
        if(!(core->busRead8(core,obj)&1))continue;
        unsigned local=core->busRead8(core,obj+8);
        if(local==100+i||local==100+j)continue;
        if((core->busRead16(core,obj+0x10)==(unsigned)x&&core->busRead16(core,obj+0x12)==(unsigned)y)
           ||(core->busRead16(core,obj+0x14)==(unsigned)x&&core->busRead16(core,obj+0x16)==(unsigned)y))return false;
    }
    return true;
}
static bool rallyScene(const struct RallyPair*a,unsigned spacing,bool facingAway,struct RallyScene *s)
{
    if(!rallyLive(a)||!rallyIdle(a->leader)||!rallyIdle(a->follower))return false;
    uint32_t save=core->busRead32(core,rallySave),map=core->busRead32(core,rallyMap+8);
    int px=(int16_t)core->busRead16(core,save)+7,py=(int16_t)core->busRead16(core,save+2)+7;
    unsigned i=a->leader,j=a->follower;
    struct ActorView v=actors();int best=-10000;
    for(int y=py-4;y<=py+4;y++)for(int x=px-6;x<=px+6;x++)
    {
        if(!rallyDryTile(map,x,y,px,py,i,j)||!fixtureInMovementRange(i,x,y)
           ||(v.x[j]==x&&v.y[j]==y))continue;
        for(unsigned dir=1;dir<=4;dir++)
        {
            int fx=x+(int)spacing*rallyDX[dir],fy=y+(int)spacing*rallyDY[dir];
            unsigned clear=1;
            for(unsigned d=1;d<=spacing;d++)
                if(!rallyDryTile(map,x+(int)d*rallyDX[dir],y+(int)d*rallyDY[dir],px,py,i,j)){clear=0;break;}
            if(!clear||!fixtureInMovementRange(j,fx,fy)||!fixtureInMovementRange(j,fx-rallyDX[dir],fy-rallyDY[dir]))continue;
            unsigned faceF=facingAway?dir:rallyOpposite(dir);
            // Facing away from the guide must also avoid the player in the
            // listener's own decision. No perception flags are overwritten.
            if(facingAway && rallyDist(px,py,fx,fy)<=6
               && ((px-fx)*rallyDX[faceF]+(py-fy)*rallyDY[faceF]>=0))continue;
            bool leaderNotSeeingPlayer=rallyDist(px,py,x,y)>6
                 ||(px-x)*rallyDX[dir]+(py-y)*rallyDY[dir]<0;
            bool followerNotSeeingPlayer=rallyDist(px,py,fx,fy)>6
                 ||(px-fx)*rallyDX[faceF]+(py-fy)*rallyDY[faceF]<0;
            int score=100-rallyDist(v.x[i],v.y[i],x,y)-rallyDist(v.x[j],v.y[j],fx,fy)
                    +20*leaderNotSeeingPlayer+20*followerNotSeeingPlayer;
            if(score>best){best=score;*s=(struct RallyScene){x,y,fx,fy,dir,faceF};}
        }
    }
    return best>-10000;
}
static bool rallyPlace(const struct RallyPair*a,unsigned spacing,bool away,const char *why)
{
    struct RallyScene s;
    if(!rallyScene(a,spacing,away,&s))return false;
    fixtureRelocate(a->leader,s.lx,s.ly,s.faceL);
    fixtureRelocate(a->follower,s.fx,s.fy,s.faceF);
    uint32_t l=fixtureObject(a->leader),f=fixtureObject(a->follower);
    if(!fixtureCall("AtlasField_Habitable",(const uint32_t[]){l,s.lx,s.ly},3)
       ||!fixtureCall("AtlasField_Habitable",(const uint32_t[]){f,s.fx,s.fy},3)
       ||!fixtureCall("AtlasField_Sees",(const uint32_t[]){l,s.fx-s.lx,s.fy-s.ly},3))return false;
    if(!away&&!fixtureCall("AtlasField_Sees",(const uint32_t[]){f,s.lx-s.fx,s.ly-s.fy},3))return false;
    printf("RALLY CONTROLLED input %s leader tile=%d,%d face=%u follower=%d,%d face=%u spacing=%u; real native placement inside original movement bounds\n",
           why,s.lx,s.ly,s.faceL,s.fx,s.fy,s.faceF,spacing);
    rallyPrepared++;
    return true;
}
/* Bounded native instruction trace for a genuine pending message. No call,
 * trust, intent or outcome is synthesized. The unique voice audience clears
 * only when the actual receiving game routine acknowledges it. */
static bool rallyTrace(const struct RallyPair *a)
{
    if(!rallyLive(a)||!rallyMutual(a)||!rallyVoice(a,true)||!rallyIdle(a->follower)||!rallyPending.qualified)return false;
    unsigned i=a->leader,j=a->follower;
    uint32_t obj=fixtureObject(j),speaker=fixtureObject(i),brain=rallyBrains+28*j,call=rallyCalls+8*i;
    unsigned oldFace=actorDirection(j),life=core->busRead8(core,call+7);
    int x=core->busRead16(core,obj+0x10),y=core->busRead16(core,obj+0x12);
    uint32_t heardX=core->busRead32(core,brain+4),heardY=core->busRead32(core,brain+8),
        seenX=core->busRead32(core,brain+12),seenY=core->busRead32(core,brain+16);
    uint32_t fc=core->frameCounter(core),frame=fc;
    unsigned acknowledged=0,alert=0,want=0,steps=0;
    while(core->frameCounter(core)-fc<3 && steps++<1000000)
    {
        core->step(core);
        if(core->frameCounter(core)!=frame){frame=core->frameCounter(core);if(alert)break;}
        if(core->busRead32(core,call)!=a->lg||core->busRead8(core,call+6)!=ATLAS_CALL_RALLY
           ||!core->busRead8(core,call+7)||core->busRead8(core,call+7)>life
           ||core->busRead32(core,rallyCalls+8*j)!=a->fg
           ||core->busRead32(core,rosterAddr+28*i+16)!=a->lg||core->busRead32(core,rosterAddr+28*j+16)!=a->fg
           ||core->busRead8(core,rosterAddr+28*i+25)!=2||core->busRead8(core,rosterAddr+28*j+25)!=2)break;
        if(core->busRead8(core,call+4)&(1u<<j))continue;
        acknowledged=1;
        int dx=(int16_t)core->busRead16(core,speaker+0x10)-(int16_t)core->busRead16(core,obj+0x10);
        int dy=(int16_t)core->busRead16(core,speaker+0x12)-(int16_t)core->busRead16(core,obj+0x12);
        unsigned direction=towards(dx,dy);
        if(direction&&direction!=oldFace&&abs(dx)+abs(dy)>=3&&abs(dx)+abs(dy)<=5
           &&core->busRead8(core,brain+26)==direction&&core->busRead8(core,brain+27)==(INTENT_ALERT<<1)
           &&core->busRead32(core,brain+4)==heardX&&core->busRead32(core,brain+8)==heardY
           &&core->busRead32(core,brain+12)==seenX&&core->busRead32(core,brain+16)==seenY
           &&!core->busRead8(core,brain+20)&&!core->busRead8(core,brain+22)&&warningControlHearPc())
        {alert=1;want=direction;}
    }
    elapsedFrames+=core->frameCounter(core)-fc;
    if(!acknowledged||!alert||steps>=1000000)return false;
    for(unsigned t=0;t<12;t++)
    {
        if(!rallyBoundary()){frames(0,1);continue;}
        if(!rallyLive(a)||!rallyMutual(a)||(int)core->busRead16(core,obj+0x10)!=x||(int)core->busRead16(core,obj+0x12)!=y)return false;
        if(actorDirection(j)==want&&!core->busRead8(core,brain+26)
           &&!(core->busRead8(core,brain+27)&1)&&warningControlRenderedTurn(j,want))
        {
            rallyAttention++;
            rallyPending=(struct RallyPending){0};
            printf("RALLY native response exact-generation audience acknowledged, nonwalk INTENT_ALERT, no shared coordinates or threat, same tile=(%d,%d), rendered face %u->%u\n",x,y,oldFace,want);
            shot("build/atlas-emulator/rally-response.ppm");
            return true;
        }
        frames(0,1);
    }
    return false;
}
/* Opt-in acoustic fixture, not evidence of a spontaneous alarm. Reuse two
 * native-born acquaintances and their genuinely learned relationship. Change
 * only the intermediate map word on a disposable map, then restore it. A
 * mismatched visible word is exactly what makes a streamed ray UNKNOWN.
 * The calling function and its audience storage are the actual ARM code. */
static int familiarVoiceFixture(const struct RallyPair *a)
{
    struct ActorView v=actors();unsigned i=a->leader,j=a->follower;
    int x=(v.x[i]+v.x[j])/2,y=(v.y[i]+v.y[j])/2;
    assert(rallyMutual(a) && rallyDist(v.x[i],v.y[i],v.x[j],v.y[j])==2);
    uint32_t map=core->busRead32(core,rallyMap+8),mid=map+2*(35*y+x);
    uint16_t original=core->busRead16(core,mid);
    unsigned heard[3]={0},optic[3]={0};
    uint64_t cycles[3]={0};
    for(unsigned k=0;k<3;k++)
    {
        if(k==1)core->busWrite16(core,mid,original^1u);
        if(k==2)core->busWrite16(core,mid,original);
        optic[k]=fixtureCall("AtlasStream_SightTile",(const uint32_t[]){map,x,y,0},4);
        fixtureCall("AtlasField_CallPeers",(const uint32_t[]){i,ATLAS_CALL_ALARM,24},3);
        cycles[k]=fixtureLastCycles;
        uint32_t p=rallyCalls+8*i;
        assert(core->busRead32(core,p)==a->lg && core->busRead8(core,p+6)==ATLAS_CALL_ALARM
               && core->busRead8(core,p+7)==24);
        heard[k]=!!(core->busRead8(core,p+4)&(1u<<j));
    }
    assert(core->busRead16(core,mid)==original && optic[0]>=ATLAS_OPTIC_OPEN
           && optic[1]==ATLAS_OPTIC_UNKNOWN && optic[2]==optic[0]);
    printf("VOICE CONTROLLED Politoed %u/gen%u -> Poliwhirl %u/gen%u, earned calm=%u/%u, "
           "distance=2, intermediate=(%d,%d), optics=%u/%u/%u, audience=%u/%u/%u (expected 1/0/1)\n",
           i,a->lg,j,a->fg,rallyCalm(i,j),rallyCalm(j,i),x,y,optic[0],optic[1],optic[2],heard[0],heard[1],heard[2]);
    printf("VOICE native alarm send cycles=%llu/%llu/%llu (not whole frames)\n",
           (unsigned long long)cycles[0],(unsigned long long)cycles[1],(unsigned long long)cycles[2]);
    return !(heard[0] && !heard[1] && heard[2]);
}

/* Arrange a genuine familiar pair, emit one alarm, then move its caller
 * exactly one legal adjacent tile. Invoke the actual receiving decision
 * without a second emission or visual recognition of the destination.
 * Returns -1 when there is no qualified native scene, 0 on pass, 1 on fail. */
static int delayedVoiceFixture(const struct RallyPair *a)
{
    struct RallyScene scene;
    if(!rallyScene(a,2,false,&scene))return -1;
    unsigned i=a->leader,j=a->follower;
    uint32_t save=core->busRead32(core,rallySave),map=core->busRead32(core,rallyMap+8);
    int px=(int16_t)core->busRead16(core,save)+7,py=(int16_t)core->busRead16(core,save+2)+7;
    for(int sx=-1;sx<=1;sx+=2)for(int sy=-1;sy<=1;sy+=2)
    {
        int x=scene.fx+sx,y=scene.fy+sy,nx=x+sx;
        // Cardinal-facing listener initially has its back to the heard
        // diagonal. Both origin/destination and the supercover corners
        // must be clear and in the actor's real movement limits.
        if(!rallyDryTile(map,x,y,px,py,i,j)||!rallyDryTile(map,nx,y,px,py,i,j)
           ||!rallyDryTile(map,scene.fx,y,px,py,i,j)||!rallyDryTile(map,x,scene.fy,px,py,i,j)
           ||!fixtureInMovementRange(i,x,y)||!fixtureInMovementRange(i,nx,y))continue;
        unsigned initial=sy<0?2:1, moved=sx<0?3:4;
        fixtureRelocate(j,scene.fx,scene.fy,rallyOpposite(initial));
        fixtureRelocate(i,x,y,moved);
        uint32_t speaker=fixtureObject(i),listener=fixtureObject(j);
        assert(rallyMutual(a));
        if(!fixtureCall("AtlasField_Legal",(const uint32_t[]){speaker,moved},2))continue;
        fixtureCall("AtlasField_CallPeers",(const uint32_t[]){i,ATLAS_CALL_ALARM,36},3);
        unsigned pending=core->busRead8(core,rallyCalls+8*i+4)&(1u<<j);
        if(!pending)continue;
        fixtureRelocate(i,nx,y,moved);
        assert(core->busRead16(core,speaker+0x10)==(unsigned)nx
            && core->busRead16(core,speaker+0x12)==(unsigned)y);
        uint32_t heard=fixtureCall("HearSignal",(const uint32_t[]){j,listener,ATLAS_CALL_ALARM},3);
        unsigned bearing=core->busRead8(core,rallyBrains+28*j+26);
        unsigned walk=core->busRead8(core,rallyBrains+28*j+27)&1;
        unsigned left=core->busRead8(core,rallyCalls+8*i+4)&(1u<<j);
        printf("DELAYED VOICE eligible Politoed/Poliwhirl %u/%u calm=%u/%u speaker=(%d,%d)->(%d,%d) "
               "listener=(%d,%d) expected=%u current-source=%u heard=%u turn=%u walk=%u pending-after=%u\n",
               a->lg,a->fg,rallyCalm(i,j),rallyCalm(j,i),x,y,nx,y,scene.fx,scene.fy,initial,moved,heard,bearing,walk,!!left);
        return !(heard && !left && bearing==initial && !walk);
    }
    return -1;
}

static int rallyTour(bool fixture)
{
    rallyNatural=!fixture;
    rallyCalls=symbol("sCalls");rallyBrains=symbol("sWild");rallyRelations=symbol("sRelations");rallyGroup=symbol("sGroup");
    rallyMap=layerMap=symbol("gBackupMapLayout");rallyPatch=symbol("sForage");rallyDuel=symbol("sDuel");
    rallyRetreat=symbol("sRetreat");rallySave=symbol("gSaveBlock1Ptr");
    rallyUpdating=symbol("sWildlifeUpdating");rallyCamera=symbol("sAtlasCameraUpdating");
    rivalryMapX=symbol("sMapX");rivalryMapY=symbol("sMapY");
    unsigned seed=core->busRead32(core,symbol("gAtlasWorldSeed"));
    printf("RALLY %s qualification seed=%u (actual native births/observations; no relation or call injection)\n",fixture?"controlled habitat and optional position/facing":"production natural keys",seed);
    unsigned attempts=fixture?2:1;
    for(unsigned visit=0;visit<attempts&&!rallyDone();visit++)
    {
        foodGeo(15);
        if(!fixture&&seed==1704718496)rallyWalkTo(40074996,1489541);
        if(fixture&&seed==2928217779)
            rallyWalkTo(visit?18367644:25046811,visit?1489497:1063898);
        rallyFrames(0,1200);
        if(!fixture)
        {
            // Natural witness only. The complete-frame observer must find
            // the pair, a native rally response and actual directed motion.
            for(unsigned batch=0;batch<6&&!rallyDone();batch++)
            {
                static const unsigned keys[]={16,32,128,64,32,16};
                rallyFrames(keys[batch],36);rallyFrames(0,240);
            }
            continue;
        }
        // Controlled fixture only. Present the existing born individuals
        // face to face at two tiles while ordinary scheduled game frames
        // independently learn each direction. Then arrange a safe four-tile
        // scene for the naturally due voice and, if necessary, another
        // independent native opportunity to demonstrate optional following.
        unsigned learnInputs=0,sendInputs=0,walkInputs=0,traceAttempts=0;
        for(unsigned t=0;t<2200&&!rallyDone();t++)
        {
            if(rallyFind()&&rallyLive(&rallyPair))
            {
                struct RallyPair a=rallyPair;
                unsigned phase=core->busRead8(core,rallyBrains+84),i=a.leader,j=a.follower;
                unsigned lt=core->busRead8(core,rallyBrains+28*i+25),ft=core->busRead8(core,rallyBrains+28*j+25);
                if(getenv("ATLAS_VOICE_BEARING_PROOF") && rallyMutual(&a) && rallyBoundary())
                {
                    int result=delayedVoiceFixture(&a);
                    if(result>=0)return result;
                }
                if(getenv("ATLAS_VOICE_PATH_PROOF") && rallyMutual(&a) && rallyBoundary()
                   && rallyPlace(&a,2,false,"familiar voice across one controlled stream tile"))
                    return familiarVoiceFixture(&a);
                if(!rallyMutual(&a) && learnInputs<16 && !(t%24)
                   && rallyPlace(&a,2,false,"observation only"))
                {learnInputs++;}
                else if(rallyMutual(&a)&&!rallyEmitted&&sendInputs<8&&phase==4*i
                        && ((lt+1)%ATLAS_RALLY_DECISIONS)==0
                        && rallyPlace(&a,4,true,"speaker due, listener facing away"))
                {sendInputs++;}
                else if(rallyEmitted&&!rallyAttention&&traceAttempts<6&&phase==4*j
                        && rallyVoice(&a,true)&&rallyIdle(j))
                {
                    traceAttempts++;
                    if(rallyTrace(&a)){rallyObserve();}
                }
                else if(rallyEmitted&&rallyAttention&&!rallyFollow&&walkInputs<8
                        && phase==4*j&&((ft+1)&1)==0
                        && rallyPlace(&a,4,false,"independent following opportunity"))
                {walkInputs++;}
            }
            rallyFrames(0,1);
        }
        printf("RALLY fixture visit=%u learn inputs=%u send inputs=%u following inputs=%u traces=%u\n",visit,learnInputs,sendInputs,walkInputs,traceAttempts);
    }
    printf("RALLY %s pairs=%u max calm=%u,%u emitted=%u attention=%u voluntary cohesion=%u prepared=%u\n",
           fixture?"CONTROLLED":"PRODUCTION",rallyPairs,rallyMaxL,rallyMaxF,rallyEmitted,rallyAttention,rallyFollow,rallyPrepared);
    if(!rallyDone() || (fixture && (getenv("ATLAS_VOICE_PATH_PROOF") || getenv("ATLAS_VOICE_BEARING_PROOF"))))return 3;
    puts("PASS native Politoed gathering call, Poliwhirl attention and independently validated voluntary following; reciprocal familiarity, no forced command");
    return 0;
}
