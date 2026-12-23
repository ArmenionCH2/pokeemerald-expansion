/* Explicit debugger-controlled native protection fixture. The ordinary
 * pride-guard and habitat-only tours remain distinct: this scenario sets a
 * legal initial position and an impending Rock Throw, not the resulting
 * support enlistment, guard phase, health, emote, or relationships.
 */
struct PrideScene {
    unsigned litleo,pyroar,enemy;
    uint32_t generation[3];
    int x,y,ex,ey,hx,hy,farX,farY,learnX,learnY,flowerX,flowerY;
    unsigned toEnemy,toHelper;
};
static uint32_t prideRelations,prideBrains,prideDuel,prideForage;
static const int prideDX[]={0,0,0,-1,1},prideDY[]={0,1,-1,0,0};
static unsigned prideOpposite(unsigned d){return d==1?2:d==2?1:d==3?4:3;}
static uint32_t prideRelation(unsigned a,unsigned b){return prideRelations+4*(3*a+b);}
static unsigned prideCalm(unsigned a,unsigned b){return core->busRead8(core,prideRelation(a,b));}
static unsigned prideWary(unsigned a,unsigned b){return core->busRead8(core,prideRelation(a,b)+2);}
static bool prideLive(struct PrideScene *s,bool first)
{
    if(core->busRead8(core,layerUpdating)||core->busRead8(core,layerCamera))return false;
    struct LayerView l=observeLayers();if(incompleteSince || l.mask!=7 || l.layer)return false;
    unsigned a=3,b=3,c=3;
    for(unsigned i=0;i<3;i++)
    {
        if(l.native[i].species==SPECIES_LITLEO)a=i;
        if(l.native[i].species==SPECIES_PYROAR)b=i;
        if(l.native[i].species==SPECIES_GEODUDE)c=i;
        if(l.generation[i]!=core->busRead32(core,prideBrains+28*i))return false;
    }
    if(a>=3||b>=3||c>=3)return false;
    if(first)
    {
        s->litleo=a;s->pyroar=b;s->enemy=c;
        memcpy(s->generation,l.generation,sizeof s->generation);
    }
    return a==s->litleo && b==s->pyroar && c==s->enemy
        && !memcmp(s->generation,l.generation,sizeof s->generation);
}
static bool prideStationary(const struct PrideScene *s)
{
    for(unsigned i=0;i<3;i++)
    {
        uint32_t a=fixtureObject(i);
        if(core->busRead32(core,prideBrains+28*i)!=s->generation[i] ||
           (core->busRead8(core,a)&0x42) || (core->busRead8(core,a+1)&1))return false;
    }
    return true;
}
static bool prideTile(int x,int y,int px,int py)
{
    if(x<1||x>=34||y<1||y>=33||abs(x-px)>7||abs(y-py)>5||
       abs(x-px)+abs(y-py)<4)return false;
    uint32_t map=core->busRead32(core,layerMap+8);
    unsigned tile=core->busRead16(core,map+2*(35*y+x)),id=tile&1023;
    if(tile&0xc00)return false;
    // Make no claim that the bitfield alone proves dry terrain. Final
    // candidates also pass the ROM's real habitat and clear-lane functions.
    if(id>=512 && id<888)return false;
    for(unsigned i=0;i<16;i++)
    {
        uint32_t a=objectsAddr+36*i;
        if(!(core->busRead8(core,a)&1))continue;
        unsigned local=core->busRead8(core,a+8);
        if(local>=100 && local<103)continue;
        if(core->busRead16(core,a+0x10)==(unsigned)x&&core->busRead16(core,a+0x12)==(unsigned)y)return false;
    }
    return true;
}
static bool prideSameElevation(int x,int y,int nx,int ny)
{
    uint32_t map=core->busRead32(core,layerMap+8);
    return (core->busRead16(core,map+2*(35*y+x))>>12)==(core->busRead16(core,map+2*(35*ny+nx))>>12);
}
static bool prideNoGrade(int x,int y,int nx,int ny)
{
    uint32_t map=core->busRead32(core,layerMap+8);
    return !fixtureCall("AtlasStream_Grade",(const uint32_t[]){map,x,y,nx,ny},5);
}
static bool prideFlower(int x,int y)
{
    uint32_t map=core->busRead32(core,layerMap+8);
    unsigned tile=core->busRead16(core,map+2*(35*y+x)),id=tile&1023;
    return !(tile&0xc00) && ((id>=378&&id<382)||id>=1022);
}
static bool prideGround(uint32_t object,int x,int y)
{
    return fixtureCall("AtlasField_Habitable",(const uint32_t[]){object,x,y},3)!=0;
}
static bool prideLane(uint32_t a,uint32_t b,int x,int y,int dx,int dy)
{
    return fixtureCall("AtlasField_ClearLane",(const uint32_t[]){x,y,dx,dy,a,b},6)!=0;
}
static bool prideScene(struct PrideScene *s)
{
    uint32_t save=core->busRead32(core,symbol("gSaveBlock1Ptr"));
    int px=core->busRead16(core,save)+7,py=core->busRead16(core,save+2)+7;
    // Choose a genuine loaded flower, a two-tile cardinal shot lane,
    // adjacent side guard and nearby off-duty tile for the unguarded control.
    for(int fy=py-4;fy<=py+4;fy++)for(int fx=px-6;fx<=px+6;fx++)
    {
        if(fx<2||fx>32||fy<2||fy>31||!prideFlower(fx,fy))continue;
        for(int y=fy-2;y<=fy+2;y++)for(int x=fx-2;x<=fx+2;x++)
        {
            if(abs(fx-x)+abs(fy-y)>3||!prideTile(x,y,px,py))continue;
            for(unsigned d=1;d<=4;d++)for(unsigned h=1;h<=4;h++)
            {
                if(prideDX[d]*prideDX[h]+prideDY[d]*prideDY[h])continue;
                int ex=x+2*prideDX[d],ey=y+2*prideDY[d];
                int hx=x+prideDX[h],hy=y+prideDY[h];
                // The helper sees both adjacent friend and distant foe.
                // Keep player behind each combatant's intended facing or at
                // safe range; no running-key fear is injected.
                if(!prideTile(ex,ey,px,py)||!prideTile(hx,hy,px,py)
                   ||!prideTile(x+prideDX[d],y+prideDY[d],px,py)
                   ||!prideSameElevation(x,y,ex,ey)||!prideSameElevation(x,y,hx,hy))continue;
                if(abs(hx-px)>6||abs(hy-py)>4||abs(ex-px)>6||abs(ey-py)>4)continue;
                // Ally and enemy both have an unoccupied escape tile on the
                // opposite side of the helper. The helper's diagonal sight
                // also needs the interior cells of its ray.
                int lx=x-prideDX[h],ly=y-prideDY[h],rx=ex-prideDX[h],ry=ey-prideDY[h];
                if(!fixtureInMovementRange(s->litleo,x,y)||!fixtureInMovementRange(s->litleo,lx,ly)
                   ||!fixtureInMovementRange(s->enemy,ex,ey)||!fixtureInMovementRange(s->enemy,rx,ry)
                   ||!fixtureInMovementRange(s->pyroar,hx,hy)
                   ||!prideTile(lx,ly,px,py)||!prideTile(rx,ry,px,py)
                   ||!prideTile(x+prideDX[d]+prideDX[h],y+prideDY[d]+prideDY[h],px,py)
                   ||!prideTile(ex+prideDX[h],ey+prideDY[h],px,py))continue;
                if(!prideGround(fixtureObject(s->litleo),x,y)
                   ||!prideGround(fixtureObject(s->enemy),ex,ey)
                   ||!prideGround(fixtureObject(s->pyroar),hx,hy)
                   ||!prideNoGrade(x,y,x+prideDX[d],y+prideDY[d])
                   ||!prideNoGrade(x+prideDX[d],y+prideDY[d],ex,ey)
                   ||!prideNoGrade(x,y,hx,hy)
                   ||!prideNoGrade(x,y,lx,ly)
                   ||!prideNoGrade(ex,ey,rx,ry))continue;
                bool offDuty=false,quietPlace=false;
                int fx2=0,fy2=0,lx2=0,ly2=0;
                for(int cy=py-5;cy<=py+5;cy++)for(int cx=px-7;cx<=px+7;cx++)
                {
                    if(abs(cx-x)+abs(cy-y)<=6 || !prideTile(cx,cy,px,py))continue;
                    if(!quietPlace && fixtureInMovementRange(s->enemy,cx,cy)
                       && prideGround(fixtureObject(s->enemy),cx,cy))
                    {quietPlace=true;lx2=cx;ly2=cy;}
                    if(!offDuty && abs(cx-ex)+abs(cy-ey)>5 && fixtureInMovementRange(s->pyroar,cx,cy)
                       && prideGround(fixtureObject(s->pyroar),cx,cy))
                    {offDuty=true;fx2=cx;fy2=cy;}
                }
                bool alreadyFamiliar=prideCalm(s->litleo,s->pyroar)==10&&prideCalm(s->pyroar,s->litleo)==10
                    && !prideWary(s->litleo,s->pyroar)&&!prideWary(s->pyroar,s->litleo)
                    && prideCalm(s->pyroar,s->enemy)<10;
                if(offDuty && (quietPlace || alreadyFamiliar))
                {
                    s->x=x;s->y=y;s->ex=ex;s->ey=ey;s->hx=hx;s->hy=hy;
                    s->farX=fx2;s->farY=fy2;s->learnX=lx2;s->learnY=ly2;
                    s->flowerX=fx;s->flowerY=fy;s->toEnemy=d;s->toHelper=h;
                    return prideLive(s,false)&&prideStationary(s);
                }
            }
        }
    }
    return false;
}
static bool prideFindEncounter(struct PrideScene *s)
{
    // Follow the existing source-derived Gold Blooms birth windows by real
    // keys. Nothing is spawned by writing a roster or species.
    static const int target[][2]={{15445483,2766425},{15445494,2766428}};
    uint32_t savePointer=symbol("gSaveBlock1Ptr");
    for(unsigned visit=0;visit<2;visit++)
        for(unsigned step=0,stalled=0;step<350;step++)
        {
            if(prideLive(s,true) && prideStationary(s) && prideScene(s))return true;
            if(step%40==0)
            {
                struct ActorView v=actors();
                printf("Controlled pride search visit=%u step=%u live mask=%u",visit,step,v.mask);
                for(unsigned i=0;i<3;i++)if(v.mask&(1u<<i))
                    printf(" slot%u=%u/gen%u",i,core->busRead16(core,rosterAddr+28*i+12),v.generation[i]);
                puts("");
            }
            uint32_t save=core->busRead32(core,savePointer);
            int x=huntX(core->busRead16(core,save)+7),y=huntY(core->busRead16(core,save+2)+7);
            int d=abs(huntDelta(x,target[visit][0]))+abs(y-target[visit][1]);
            if(d<=1)
            {
                printf("Controlled pride forecast arrival %d,%d\n",x,y);
                // Allow scanner and the ordinary actor initializers to finish.
                for(unsigned t=0;t<900;t++)
                {
                    frames(0,1);
                    if(prideLive(s,true)&&prideStationary(s)&&prideScene(s))return true;
                }
                break;
            }
            unsigned key=huntRouteKey(save,target[visit][0],target[visit][1]);
            if(!key)break;
            frames(d>20?key|2:key,d>20?8:16);frames(0,24);
            save=core->busRead32(core,savePointer);
            if(x==huntX(core->busRead16(core,save)+7)&&y==huntY(core->busRead16(core,save+2)+7))
            {if(++stalled>8)break;}else stalled=0;
        }
    return false;
}
static bool prideLearn(struct PrideScene *s)
{
    unsigned l=s->litleo,p=s->pyroar,e=s->enemy;
    if(prideCalm(l,p)!=10 || prideCalm(p,l)!=10 || prideWary(l,p) || prideWary(p,l)
       || prideCalm(p,e)>=10 || core->busRead8(core,prideBrains+28*p+23)!=2)
        return false;
    puts("Native reciprocal calm 10,10 earned during ordinary route before debugger setup; no controlled learning needed");
    return true;
}
static void prideStage(struct PrideScene *s,bool guarded)
{
    unsigned l=s->litleo,e=s->enemy,p=s->pyroar;
    fixtureRelocate(l,s->x,s->y,s->toEnemy);
    fixtureRelocate(e,s->ex,s->ey,prideOpposite(s->toEnemy));
    fixtureRelocate(p,guarded?s->hx:s->farX,guarded?s->hy:s->farY,prideOpposite(s->toHelper));
    uint32_t a=fixtureObject(l),b=fixtureObject(e),h=fixtureObject(p);
    assert(prideLane(b,a,s->ex,s->ey,s->x-s->ex,s->y-s->ey));
    assert(prideLane(a,b,s->x,s->y,s->ex-s->x,s->ey-s->y));
    assert(fixtureInMovementRange(l,s->x,s->y)&&fixtureInMovementRange(e,s->ex,s->ey));
    for(unsigned d=1;d<=4;d++)
        printf("Native withdrawal preflight dir=%u collision=%u legal=%u\n",d,
               fixtureCall("GetCollisionInDirection",(const uint32_t[]){a,d},2),
               fixtureCall("AtlasField_Legal",(const uint32_t[]){a,d},2));
    assert(fixtureCall("AtlasCombat_CanWithdraw",(const uint32_t[]){a,prideDX[s->toEnemy],prideDY[s->toEnemy]},3));
    if(guarded)
    {
        assert(prideLane(h,a,s->hx,s->hy,s->x-s->hx,s->y-s->hy));
        assert(fixtureCall("AtlasField_Sees",(const uint32_t[]){h,s->x-s->hx,s->y-s->hy},3));
        assert(fixtureCall("AtlasField_Sees",(const uint32_t[]){h,s->ex-s->hx,s->ey-s->hy},3));
    }
    // This fixture selects a bold helper to isolate the Pyroar-specific
    // preference from ordinary steady-helper/low-health guarding. Require
    // the real native temperament; never override it.
    uint32_t temper=prideBrains+28*p+23;unsigned original=core->busRead8(core,temper);
    printf("CONTROLLED Pyroar temperament original=%u, required bold=2\n",original);
    assert(original==2);
    assert(prideCalm(l,p)==10&&prideCalm(p,l)==10&&!prideWary(l,p)&&!prideWary(p,l));
    assert(livingHP(l)==12&&livingHP(e)==12&&livingHP(p)==12);
    // Stage the actual loaded flower anchor, then call native initialization.
    // Pinned ARM sForage layout: three 8-byte records, x24,y28,idle36,active38.
    core->busWrite32(core,prideForage+24,huntX(s->flowerX));
    core->busWrite32(core,prideForage+28,huntY(s->flowerY));
    core->busWrite16(core,prideForage+36,180);
    core->busWrite8(core,prideForage+38,1);
    assert(!core->busRead8(core,prideDuel+20));
    fixtureCall("AtlasCombat_Begin",(const uint32_t[]){prideDuel,l,e,s->flowerX,s->flowerY},5);
    assert(core->busRead8(core,prideDuel+20)&&core->busRead16(core,prideDuel+4)==l&&core->busRead16(core,prideDuel+12)==e);
    assert(core->busRead32(core,prideDuel)==s->generation[l]&&core->busRead32(core,prideDuel+8)==s->generation[e]);
    // Input stimulus only: a partially wound-up uncommitted Rock Throw at
    // healthy Litleo, who is recovering. Do NOT set support/guard/HP/results.
    // ARM AtlasDuel action stride12, elapsed at50.
    for(unsigned n=0;n<24;n++)core->busWrite8(core,prideDuel+24+n,0);
    core->busWrite8(core,prideDuel+24,DUEL_RECOVERY);
    core->busWrite8(core,prideDuel+25,100);
    core->busWrite8(core,prideDuel+36,DUEL_WINDUP);
    core->busWrite8(core,prideDuel+37,12);
    core->busWrite8(core,prideDuel+38,FIELD_ROCK_THROW);
    core->busWrite8(core,prideDuel+43,(uint8_t)(s->x-s->ex));
    core->busWrite8(core,prideDuel+44,(uint8_t)(s->y-s->ey));
    core->busWrite16(core,prideDuel+50,ATLAS_WARNING);
    assert(!core->busRead8(core,prideDuel+82)); // no helper enrolled by fixture.
    // Cancel any queued pre-scene movement before
    // letting the next normal native frame enlist the helper itself.
    core->busWrite8(core,prideBrains+28*p+26,0);
    core->busWrite8(core,prideBrains+28*p+27,core->busRead8(core,prideBrains+28*p+27)&1);
    fixtureCall("AtlasBehavior_GroupClear",(const uint32_t[]){p},1);
    fixtureCall("AtlasBehavior_RivalryClear",(const uint32_t[]){p},1);
    fixtureCall("AtlasDuel_ShowShot",(const uint32_t[]){e,s->generation[e]},2);
}
static unsigned prideRun(struct PrideScene *s,bool guarded)
{
    prideStage(s,guarded);
    bool guard=false,heart=false,recovered=false;unsigned guardFrame=0;
    unsigned l=s->litleo,p=s->pyroar,e=s->enemy;
    uint32_t support=prideDuel+60;
    for(unsigned t=0;t<90;t++)
    {
        frames(0,1);
        if(core->busRead8(core,layerUpdating)||core->busRead8(core,layerCamera))continue;
        if(!prideLive(s,false))break;
        unsigned hp=livingHP(l),phase=core->busRead8(core,support+8);
        bool active=core->busRead8(core,support+22);
        if(active)
        {
            assert(core->busRead32(core,support)==s->generation[p]&&core->busRead16(core,support+4)==p&&core->busRead8(core,support+23)==0);
            if(phase==DUEL_GUARD && !guard)
            {
                assert(guarded && hp>9 && core->busRead8(core,prideBrains+28*p+23)==2);
                assert(prideCalm(l,p)==10&&prideCalm(p,l)==10&&!prideWary(l,p)&&!prideWary(p,l));
                assert(core->busRead8(core,prideDuel+36)==DUEL_WINDUP&&!core->busRead8(core,prideDuel+45));
                guard=true;guardFrame=elapsedFrames;
                printf("Native guard selected at frame=%u HP=%u helper generation=%u\n",elapsedFrames,hp,s->generation[p]);
            }
            if(guard && phase==DUEL_RECOVERY && core->busRead8(core,support+9)>=94)recovered=true;
        }
        if(guard && !heart && elapsedFrames>guardFrame)
            for(unsigned n=0;n<64;n++)
            {
                uint32_t sprite=spritesAddr+0x44*n;
                if((core->busRead8(core,sprite+0x3e)&1)
                   && (core->busRead32(core,sprite+0x1c)&~1u)==protectionEmote
                   && core->busRead16(core,sprite+0x2e)==p
                   && core->busRead32(core,sprite+0x30)==s->generation[p]
                   && core->busRead8(core,sprite+0x2a)==6)
                { heart=true;shot("build/atlas-emulator/pride-controlled-heart.ppm");break; }
            }
        if(hp!=12)
        {
            printf("Native Rock Throw release controlled=%u HP=%u E=%u P=%u guard=%u heart=%u guard recovery=%u\n",
                   guarded,hp,livingHP(e),livingHP(p),guard,heart,recovered);
            if(livingHP(e)!=12||livingHP(p)!=12||!core->busRead8(core,prideDuel+20))return 0;
            if(guarded&&(!guard||!heart||!recovered))return 0;
            if(!guarded&&guard)return 0;
            shot(guarded?"build/atlas-emulator/pride-controlled-impact.ppm":"build/atlas-emulator/pride-controlled-unguarded.ppm");
            return hp;
        }
        if(!core->busRead8(core,prideDuel+20))break;
    }
    puts("UNOBSERVED native staged attack release");return 0;
}
static int prideControlledTour(void)
{
    puts("CONTROLLED debugger fixture: native positions, flower anchor and initial shot only; no relationship, guard, HP, result or save writes");
    layerRoam=symbol("sRoam");layerAttached=symbol("sAttached");layerBreath=symbol("sBreath");layerFault=symbol("sLayerFault");
    layerMap=symbol("gBackupMapLayout");layerUpdating=symbol("sWildlifeUpdating");layerCamera=symbol("sAtlasCameraUpdating");
    rivalryMapX=symbol("sMapX");rivalryMapY=symbol("sMapY");
    prideRelations=symbol("sRelations");prideBrains=symbol("sWild");prideDuel=symbol("sDuel");prideForage=symbol("sForage");
    protectionWounds=symbol("sWounds");protectionEmote=symbol("SpriteCB_AtlasEmote");
    if(core->busRead32(core,symbol("gAtlasWorldSeed"))!=2928217779)return 3;
    foodGeo(38);frames(0,240);
    struct PrideScene s={0};
    if(!prideFindEncounter(&s)){puts("UNOBSERVED controlled native three-species opportunity");return 3;}
    printf("Native scene species=%u,%u,%u exact lives=%u,%u,%u flower=%d,%d tiles l=%d,%d e=%d,%d p=%d,%d control tile=%d,%d\n",
           SPECIES_LITLEO,SPECIES_PYROAR,SPECIES_GEODUDE,s.generation[s.litleo],s.generation[s.pyroar],s.generation[s.enemy],
           s.flowerX,s.flowerY,s.x,s.y,s.ex,s.ey,s.hx,s.hy,s.farX,s.farY);
    if(!prideLearn(&s)){puts("UNOBSERVED actual reciprocal recognition in controlled meeting");return 3;}
    assert(!core->busRead8(core,prideDuel+20));
    // Compare identical shot/input state against a helper kept out of range
    // from the exact same emulator checkpoint (disposable in RAM, not flash).
    size_t size=core->stateSize(core);void *before=malloc(size);assert(before&&core->saveState(core,before));
    unsigned protectedHP=prideRun(&s,true);
    assert(core->loadState(core,before));free(before);
    unsigned controlHP=prideRun(&s,false);
    printf("Controlled native paired HP: protected %u unguarded %u\n",protectedHP,controlHP);
    if(protectedHP!=10||controlHP!=8)return 3;
    puts("PASS controlled native Pyroar guard selection, heart, exact-generation damage reduction 4 to 2 and ordinary recovery; earned mutual familiarity; not an organic encounter");
    return 0;
}
