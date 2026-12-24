/* Native generation 35/36 terrain transition witness. Both runs use the same
 * fixed RTC, stock geographic travel and physical D-pad input. Historical
 * replays report what happened rather than manufacturing the new dune grade.
 * Tile/semantic/player/VRAM observations never write game state. */
static const int ttDx[]={1,-1,0,0},ttDy[]={0,0,1,-1};
static const unsigned ttKeys[]={16,32,128,64};

static bool ttSandDuneFloor(unsigned e)
{
    unsigned id=e&1023;
    return (id>=ATLAS_DUNE_EDGE_FIRST && id<ATLAS_DUNE_EDGE_FIRST+ATLAS_DUNE_EDGE_COUNT)
        || (id>=ATLAS_NATURE_SAND_FIRST && id<ATLAS_NATURE_SAND_FIRST+4);
}

static int ttDuneGrade(unsigned e,unsigned n,unsigned s,unsigned t)
{
    // Independent physical criterion: passable, actual dry sand ridges, actual
    // height change. Exclude shore art, cliffs, water and unrelated floor IDs.
    unsigned a=(s>>4)&7,b=(t>>4)&7;
    if(((e|n)&0xc00) || ((s|t)&3) || ((s>>2)&3)!=1 || ((t>>2)&3)!=1)
        return 0;
    if(a<4 || a>5 || b<4 || b>5 || !ttSandDuneFloor(e) || !ttSandDuneFloor(n))
        return 0;
    return ((t>>8)>(s>>8))-((t>>8)<(s>>8));
}

static bool ttBorder(unsigned e)
{
    unsigned id=e&1023;
    for(unsigned i=0;i<93;i++)
        if(id==core->busRead8(core,symbol("gAtlasPairNotch")+i))return true;
    return AtlasTiles_IsSandBorder(id) || AtlasTiles_IsMaterialBorder(id,false)
        || AtlasTiles_IsMaterialBorder(id,true)
        || (id>=ATLAS_SNOW_SAND_EDGE_FIRST && id<ATLAS_SNOW_SAND_EDGE_FIRST+15)
        || (id>=ATLAS_ROCK_SNOW_EDGE_FIRST && id<ATLAS_ROCK_SNOW_EDGE_FIRST+15)
        || (id>=ATLAS_ROCK_SAND_EDGE_FIRST && id<ATLAS_ROCK_SAND_EDGE_FIRST+15);
}

static bool ttBoulder(unsigned e)
{
    return (e&1023)==255 || (e&1023)==287;
}

static bool ttDecoration(unsigned e)
{
    unsigned id=e&1023;
    return id==367 || id==368 || (id>=ATLAS_NATURE_PASS_FIRST && id<ATLAS_NATURE_PASS_FIRST+4);
}

static bool ttTree(unsigned e)
{
    unsigned id=e&1023;
    return (id>=ATLAS_NATURE_TREE_FIRST && id<ATLAS_NATURE_TREE_FIRST+9)
        || (id>=ATLAS_ALT_TREE_FIRST && id<ATLAS_ALT_TREE_FIRST+9);
}

/* A short reachable path to a physical witness. Match the native map's
 * elevation/collision and ring semantics; never route through water, never
 * artificially place a player or actor. Revalidate after walking. */
enum TtFeature { TT_DUNE_CROSS, TT_DUNE_GRADE, TT_TREE_CONTACT, TT_BOULDER_CONTACT, TT_BORDER_CROSS, TT_BORDER_GRADE, TT_DECORATION_CROSS };
struct TtWitness { int x,y,d; unsigned e,n,s,t; };
static bool ttFind(enum TtFeature feature, struct TtWitness *found)
{
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    unsigned maps[1190]={0},sems[1190]={0};
    int parent[1190],dist[1190],queue[1190],head=0,tail=0;
    uint32_t map=core->busRead32(core,trMap+8);
    for(int i=0;i<1190;i++){
        int xx=i%35,yy=i/35;unsigned e,s;
        parent[i]=-1;
        if(abs(xx-lx)>14 || abs(yy-ly)>14 ||
           !trRing(huntX(xx),huntY(yy),&e,&s)){
            maps[i]=0xc00;continue;
        }
        if(e!=core->busRead16(core,map+2*i)){
            // Outer buffered cells can be stale relative to the ready ring.
            // The witness requires both layers to agree, not a speculative path.
            maps[i]=0xc00;continue;
        }
        maps[i]=e;sems[i]=s;
    }
    int start=ly*35+lx;queue[tail++]=start;parent[start]=start;dist[start]=0;
    while(head<tail){
        int at=queue[head++],px=at%35,py=at/35;
        unsigned e=maps[at],s=sems[at];
        for(unsigned d=0;d<4;d++){
            int xx=px+ttDx[d],yy=py+ttDy[d];
            if(xx<0 || xx>=35 || yy<0 || yy>=34)continue;
            int next=yy*35+xx;
            unsigned n=maps[next],t=sems[next];
            bool pass=!(n&0xc00) && !((s|t)&3) && ((e>>12)==(n>>12));
            bool match=false;
            if(feature==TT_TREE_CONTACT || feature==TT_BOULDER_CONTACT)
                match=(feature==TT_TREE_CONTACT?ttTree(n):ttBoulder(n)) && (n&0xc00) && !(s&3);
            else if(pass && feature==TT_DECORATION_CROSS)match=ttDecoration(n);
            else if(pass && (feature==TT_BORDER_CROSS || feature==TT_BORDER_GRADE)){
                match=ttBorder(n) && ((s^t)&12) && !AtlasTiles_IsCliff(e&1023);
                if(feature==TT_BORDER_GRADE){
                    unsigned mat=(s>>2)&3,first=mat==0?888:mat==1?892:mat==2?431:896;
                    match=match && (ttBorder(e)||((e&1023)-first<4))
                        && (s&0x70)==(t&0x70) && (s&0x70)<=0x30 && (s>>10)!=(t>>10);
                }
            }
            else if(pass && feature==TT_DUNE_CROSS)
                match=ttDuneGrade(e,n,s,t) && ((s^t)&0x70);
            else if(pass && feature==TT_DUNE_GRADE)match=ttDuneGrade(e,n,s,t)!=0;
            if(match){
                *found=(struct TtWitness){huntX(px),huntY(py),(int)d,e,n,s,t};
                return true;
            }
            if(!pass || parent[next]>=0 || dist[at]>=12)continue;
            parent[next]=at;dist[next]=dist[at]+1;queue[tail++]=next;
        }
    }
    return false;
}

static bool ttReach(enum TtFeature feature,struct TtWitness *w)
{
    if(!ttFind(feature,w) || !trWalkTo(w->x,w->y,60))return false;
    unsigned e,n,s,t;
    assert(trRing(w->x,w->y,&e,&s));
    assert(trRing(w->x+ttDx[w->d],w->y+ttDy[w->d],&n,&t));
    assert(e==w->e && n==w->n && s==w->s && t==w->t);
    return !core->busRead8(core,symbol("sSwimming"));
}

/* Ordinary input: one native step, track actual sprite lift/dip and timer
 * through the full stride. A stale path/actor obstruction is not a pass. */
struct TtMotion { int minimum,maximum; bool climbFinished; };
static bool ttStepOnce(int d,struct TtMotion *m)
{
    trWait();
    int pos=localPosition(trSave);
    uint32_t sprite=spritesAddr+0x44*core->busRead8(core,trAvatar+4);
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    *m=(struct TtMotion){0,0,false};
    for(int f=0;f<90;f++){
        frames(localPosition(trSave)==pos?ttKeys[d]:0,1);
        int offset=(int16_t)core->busRead16(core,sprite+0x26);
        if(offset<m->minimum)m->minimum=offset;
        if(offset>m->maximum)m->maximum=offset;
        if(localPosition(trSave)!=pos && core->busRead16(core,sprite+0x38)==16
         && core->busRead16(core,sprite+0x36)==27)m->climbFinished=true;
        if(f>=50 && localPosition(trSave)!=pos && !offset)break;
    }
    trWait();
    int a,b;trPosition(&a,&b,&lx,&ly);
    return a==x+ttDx[d]&&b==y+ttDy[d]&&!core->busRead16(core,sprite+0x26)
        && !core->busRead8(core,symbol("sSwimming"));
}

static bool ttStep(int d,struct TtMotion *m)
{
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    for(unsigned attempt=0;attempt<3;attempt++){
        if(ttStepOnce(d,m))return true;
        // A native living actor can occupy the intended destination briefly.
        // Wait for it to leave, not for a fictitious successful step.
        int a,b;trPosition(&a,&b,&lx,&ly);
        if(a!=x||b!=y)return false;
        frames(0,120);trWait();
    }
    return false;
}

static bool ttDune(unsigned generation)
{
    struct TtWitness w;
    if(!ttReach(TT_DUNE_CROSS,&w) && !ttReach(TT_DUNE_GRADE,&w))return false;
    int grade=ttDuneGrade(w.e,w.n,w.s,w.t);
    char path[128];
    snprintf(path,sizeof(path),"build/atlas-emulator/g%u-dune-before-step.ppm",generation);
    shot(path);
    struct TtMotion motion[2];
    assert(grade && ttStep(w.d,&motion[0]));
    snprintf(path,sizeof(path),"build/atlas-emulator/g%u-dune-crossed.ppm",generation);
    shot(path);
    assert(ttStep(w.d^1,&motion[1]));
    for(unsigned i=0;i<2;i++){
        bool up=(grade>0)==(i==0);
        printf("NATIVE DUNE g%u %s lift=%d..%d ascent-timer=%u\n",
            generation,up?"uphill":"downhill",motion[i].minimum,motion[i].maximum,motion[i].climbFinished);
        if(generation>=36){
            assert(motion[i].climbFinished==up);
            assert(up?(motion[i].minimum==-4&&motion[i].maximum==1)
                     :(motion[i].minimum==-1&&motion[i].maximum==3));
        }else if (((w.s^w.t)&0x70) ||
                  ((w.e&1023)>=435&&(w.e&1023)<482) ||
                  ((w.n&1023)>=435&&(w.n&1023)<482))
            assert(!motion[i].climbFinished); // historical flat stride on ridge-edge artwork
    }
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);assert(x==w.x&&y==w.y);
    printf("PASS native g%u dune %u -> %u at %d,%d, tiers=%u/%u heights=%u/%u reversible ordinary D-pad step\n",
        generation,w.e&1023,w.n&1023,w.x,w.y,(w.s>>4)&7,(w.t>>4)&7,w.s>>8,w.t>>8);
    return true;
}

/* Native layer art check for a whole solid boulder. This verifies the
 * complete selected metatile's foreground rather than accepting a collision
 * bit alone. Camera BG2 words must equal linked metatile words and the live
 * hardware screen buffer, including actual palette and tile reflection. */
static void ttBoulderArt(unsigned e,int d)
{
    unsigned id=e&1023,definitions=symbol("gAtlasPrimaryMetatiles")+id*16;
    unsigned expected[4];
    for(unsigned q=0;q<4;q++)expected[q]=core->busRead16(core,definitions+8+q*2);
    unsigned ctrl=core->busRead16(core,0x0400000c);
    uint32_t hw=0x06000000+((ctrl>>8)&31)*0x800;
    uint32_t buffer=core->busRead32(core,symbol("gOverworldTilemapBuffer_Bg2"));
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    uint32_t save=core->busRead32(core,trSave),offset=symbol("sFieldCameraOffset");
    int xx=(lx+ttDx[d]-(int16_t)core->busRead16(core,save))*2;
    int yy=(ly+ttDy[d]-(int16_t)core->busRead16(core,save+2))*2;
    assert(xx>=0&&xx<32&&yy>=0&&yy<32);
    xx=(xx+core->busRead8(core,offset+2))%32;yy=(yy+core->busRead8(core,offset+3))%32;
    for(unsigned q=0;q<4;q++){
        unsigned at=((yy+q/2)%32)*32+(xx+q%2)%32;
        assert(core->busRead16(core,hw+2*at)==expected[q]);
        assert(core->busRead16(core,buffer+2*at)==expected[q]);
    }
    printf("PASS actual native boulder metatile %u, exact adjacent BG2 foreground and hardware tilemap\n",id);
}

/* Native blocked tree contact, rather than inferring collision from art. */
static bool ttSolid(unsigned generation,enum TtFeature feature)
{
    struct TtWitness w;
    if(!ttReach(feature,&w))return false;
    if(feature==TT_BOULDER_CONTACT)ttBoulderArt(w.n,w.d);
    frames(ttKeys[w.d],32);frames(0,32);trWait();
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    assert(x==w.x&&y==w.y);
    char path[128];snprintf(path,sizeof(path),"build/atlas-emulator/g%u-solid-%s.ppm",generation,feature==TT_BOULDER_CONTACT?"boulder":"tree");shot(path);
    printf("PASS native g%u held input blocked at %s tile=%u at %d,%d flags=%04x\n",
        generation,feature==TT_BOULDER_CONTACT?"boulder":"tree part",w.n&1023,x+ttDx[w.d],y+ttDy[w.d],w.n&0x3c00);
    return true;
}

/* The first three ordinary Foothills landings need not contain a solid
 * boulder. A fourth stock landing has a source-surveyed reachable witness.
 * Follow all 53 mundane native keypresses; this is not a synthetic teleport
 * or a forced placement. Show the historical same-position floor as well. */
static bool ttBoulderWitness(unsigned generation)
{
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    if(x!=14610533 || y!=2340507) return false;
    static const char route[]="WWWWWWWWWWWWWWWWWWWWWWWWNNNNNNNNNNNNNENEENEEEEEEEEEEE";
    assert(sizeof(route)-1==53);
    const char directions[]="EWSN";
    struct TtMotion motion;
    for(unsigned i=0;i<sizeof(route)-1;i++){
        int d=(int)(strchr(directions,route[i])-directions);
        assert(ttStep(d,&motion));
    }
    trPosition(&x,&y,&lx,&ly);
    assert(x==14610523&&y==2340492);
    unsigned e,s;assert(trRing(x+1,y,&e,&s));
    char path[128];snprintf(path,sizeof(path),"build/atlas-emulator/g%u-boulder-matched.ppm",generation);
    if(generation>=36){
        assert(ttBoulder(e)&&(e&0xc00));ttBoulderArt(e,0);
        frames(ttKeys[0],32);frames(0,32);trWait();
        trPosition(&x,&y,&lx,&ly);assert(x==14610523&&y==2340492);
        shot(path);
        printf("PASS native g%u actual boulder at (14610524,2340492) tile %u flags=%04x; same-location contact after 53 natural steps\n",generation,e&1023,e&0x3c00);
    }else{
        assert(!ttBoulder(e)&&!(e&0xc00)&&!(s&3));
        shot(path);
        assert(ttStep(0,&motion));assert(ttStep(1,&motion));
        printf("PASS native historical g%u same boulder location is ordinary traversable tile %u; 53 ordinary steps and reversible crossing\n",generation,e&1023);
    }
    return true;
}

static bool ttWalkable(unsigned generation,enum TtFeature feature)
{
    struct TtWitness w;struct TtMotion m;
    if(!ttReach(feature,&w))return false;
    struct TtMotion out;
    assert(ttStep(w.d,&out));
    char path[128];snprintf(path,sizeof(path),"build/atlas-emulator/g%u-walkable-%s-%u.ppm",generation,feature==TT_BORDER_GRADE?"grade-edge":feature==TT_BORDER_CROSS?"edge":"decoration",(w.t>>2)&3);shot(path);
    assert(ttStep(w.d^1,&m));
    if(feature==TT_BORDER_GRADE){
        bool uphill=(w.t>>10)>(w.s>>10);
        if(generation>=36){
            assert(out.climbFinished==uphill&&m.climbFinished!=uphill);
            assert(uphill?(out.minimum==-4&&m.maximum==3):(out.maximum==3&&m.minimum==-4));
        }else assert(!out.climbFinished&&!m.climbFinished);
        printf("PASS native g%u mixed-material physical heights %u -> %u; outward sprite lift=%d..%d, reverse=%d..%d\n",
            generation,w.s>>8,w.t>>8,out.minimum,out.maximum,m.minimum,m.maximum);
    }
    printf("PASS native g%u traversable %s tile=%u at %d,%d, material=%u -> %u, exact reverse\n",
        generation,feature==TT_BORDER_GRADE?"material grade":feature==TT_BORDER_CROSS?"material border":"decoration",w.n&1023,w.x,w.y,(w.s>>2)&3,(w.t>>2)&3);
    return true;
}

/* Separately count native material contacts, painted edge IDs, true blocked
 * objects and walkable ground. trScene also hashes actual rendered BG layers,
 * palette, framebuffer and ready map and independently rechecks ring values. */
static unsigned ttScene(unsigned generation,unsigned site,unsigned visit)
{
    char label[64];snprintf(label,sizeof(label),"g%u-transition-%u-%u",generation,site,visit);
    struct TrScene scene=trScene(label,false,false);
    int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
    unsigned counts[4]={0},edges=0,contacts=0,solidTrees=0,duneEdges=0,boulders=0,passiveDecorations=0;
    unsigned materialMask=0;
    for(int dy=-4;dy<=4;dy++)for(int dx=-6;dx<=6;dx++){
        unsigned e,s;assert(trRing(x+dx,y+dy,&e,&s));
        if(s&3)continue;
        unsigned mat=(s>>2)&3;counts[mat]++;materialMask|=1u<<mat;
        if(ttBorder(e)){
            assert(!(e&0xc00));
            edges++;
        }
        solidTrees+=ttTree(e)&&!!(e&0xc00);
        if(ttBoulder(e)){assert(e&0xc00);boulders++;}
        if(ttDecoration(e)){assert(!(e&0xc00));passiveDecorations++;}
        duneEdges+=(e&1023)>=ATLAS_DUNE_EDGE_FIRST&&(e&1023)<ATLAS_DUNE_EDGE_FIRST+ATLAS_DUNE_EDGE_COUNT;
        for(unsigned d=0;d<4;d+=2){
            unsigned n,t;
            if(trRing(x+dx+ttDx[d],y+dy+ttDy[d],&n,&t)&&!(t&3)&&((s^t)&12))contacts++;
        }
    }
    printf("NATIVE TRANSITION g%u site=%u visit=%u world=%d,%d material=%u/%u/%u/%u contacts=%u edgeTiles=%u trees=%u blocked=%u boulders=%u decorations=%u dunes=%u coastWater=%u\n",
           generation,site,visit,x,y,counts[0],counts[1],counts[2],counts[3],contacts,edges,scene.tree,solidTrees,boulders,passiveDecorations,duneEdges,scene.water);
    return materialMask | (edges?16:0) | (scene.water?32:0) | (solidTrees?64:0) | (duneEdges?128:0);
}

static int terrainTransitionsTour(void)
{
    unsigned generation=core->busRead16(core,symbol("sAtlasGenerationVersion"));
    assert(generation==35||generation==36);
    assert(core->busRead32(core,symbol("gAtlasWorldSeed"))==2928217779u);
    assert(!core->busRead8(core,symbol("sAtlasHabitatFixtureMode")));
    trInit();
    static const unsigned sites[]={23,18,24,25,4,17,44,1,9};
    unsigned covered=0,walk=0,coast=0;bool dune=false,solid=false,boulder=false,decoration=false,mixedGrade=false,matchedSnow=false,matchedBoulder=false;
    for(unsigned i=0;i<sizeof(sites)/sizeof(*sites);i++){
        unsigned site=sites[i];
        for(unsigned visit=0;visit<(site==9?4u:2u);visit++){
            foodGeo(site);frames(0,240);
            if(core->busRead8(core,symbol("gAtlasGeoStatus"))!=1)continue;
            unsigned mask=ttScene(generation,site,visit);covered|=mask;
            if(site==4&&(mask&32))coast++;
            if(site==25 && visit==0){
                // The first native GEO snowline landing moved by 120 tiles
                // in g36. Try the same exact position by actual walking
                // instead of claiming two distinct native locations match.
                int x,y,lx,ly;trPosition(&x,&y,&lx,&ly);
                if(generation==35 && x==421031 && y==8299085){
                    // Independently checked dry source path: no coordinate
                    // write or teleport. Every step still goes through the
                    // native field actor and is rechecked at its actual end.
                    struct TtMotion motion;
                    for(unsigned i=0;i<3;i++)assert(ttStep(0,&motion));
                    assert(ttStep(3,&motion));
                    for(unsigned i=0;i<117;i++)assert(ttStep(0,&motion));
                    assert(ttStep(2,&motion));
                    trPosition(&x,&y,&lx,&ly);
                    assert(x==421151&&y==8299085);
                }
                if(trWalkTo(421151,8299085,320)){
                    char label[64];snprintf(label,sizeof(label),"g%u-snowline-matched",generation);
                    trScene(label,false,false);matchedSnow=true;
                    printf("NATIVE MATCHED SNOWLINE g%u world=421151,8299085\n",generation);
                }else puts("NOTE matched snowline position not reached by ordinary walking");
            }
            if(site==23&&!dune)dune=ttDune(generation);
            if((mask&64)&&!solid)solid=ttSolid(generation,TT_TREE_CONTACT);
            if(site==9&&visit==3){
                matchedBoulder=ttBoulderWitness(generation);
                if(generation>=36)boulder|=matchedBoulder;
            }
            if(generation>=36&&!boulder)boulder=ttSolid(generation,TT_BOULDER_CONTACT);
            if(!decoration)decoration=ttWalkable(generation,TT_DECORATION_CROSS);
            if((mask&16)&&!mixedGrade)mixedGrade=ttWalkable(generation,TT_BORDER_GRADE);
            if((mask&16)&&walk<2&&ttWalkable(generation,TT_BORDER_CROSS))walk++;
            // One genuine observation per ordinary target; repeat only when
            // a required ridge/solid/edge witness was absent from reachable ground.
            if(site!=9&&(site==23?dune:site==17?solid:site==18||site==24||site==25?!!(mask&16):true))break;
        }
    }
    assert((covered&15)==15 && (covered&16) && coast && dune && solid && walk && decoration && matchedSnow && matchedBoulder && (generation==35||boulder));
    printf("PASS generation%u native transitions material-mask=%x painted-edges=%u coast=%u dune=%u solid-tree=%u solid-boulder=%u passive-decoration=%u walkable-boundaries=%u mixed-grade=%u matched-snowline=%u matched-boulder=%u\n",
        generation,covered&15,!!(covered&16),coast,dune,solid,boulder,decoration,walk,mixedGrade,matchedSnow,matchedBoulder);
    return 0;
}
