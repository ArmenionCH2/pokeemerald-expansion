/* Opt-in ordinary key replay. Observe the *displayed* OBJ, not a desired
 * software cel (these can differ by one VBlank). Do not write game RAM. */
struct HoverReading {
    unsigned t, generation, species, x, y, direction, run, cel, nativeFace;
    uint32_t pixels[128];
};
static struct HoverReading sHoverPrev[3];
static unsigned sIdlePairs[2], sWingTurns[2], sLongestHold[2], sWingDirectionMask;
static unsigned sHoverShots, sNewFaceTurns, sPausedTurns;

static bool hoverDisplayed(uint32_t s, unsigned direction, unsigned *cel,
                           uint32_t pixelsOut[128], int *screenX, int *screenY)
{
    if (!(core->busRead8(core,s+0x3f)&0x40) || (core->busRead8(core,s+0x3e)&4))
        return false;
    unsigned first=core->busRead16(core,s+0x40)+16*(1+(direction==1?0:direction==2?2:4));
    unsigned palette=core->busRead16(core,s+4)>>12;
    unsigned sx=core->busRead16(core,s+2)&511,sy=core->busRead16(core,s)&255;
    unsigned best=17,visibleTile=0;
    for(unsigned n=0;n<128;n++) {
        uint32_t p=0x07000000+8*n;
        unsigned a=core->busRead16(core,p),b=core->busRead16(core,p+2),c=core->busRead16(core,p+4);
        unsigned tile=c&1023;
        if((a&0x0300)==0x0200 || a>>14 || b>>14!=2 || c>>12!=palette ||
           (tile!=first && tile!=first+16))continue;
        int x=b&511,y=a&255;
        int dx=((x-(int)sx+256)&511)-256,dy=((y-(int)sy+128)&255)-128;
        unsigned dist=abs(dx)+abs(dy);
        if(x>=256)x-=512;
        if(y>=160)y-=256;
        if(dist>=best || x<=-25 || x>=233 || y<=-25 || y>=153)continue;
        best=dist;visibleTile=tile;*screenX=x;*screenY=y;
    }
    if(best>8)return false; /* one display frame of tolerance while the camera scrolls */
    *cel=(visibleTile-first)/16;
    for(unsigned w=0;w<128;w++)
        pixelsOut[w]=core->busRead32(core,0x06010000+32*visibleTile+4*w);
    return true;
}

static void hoverObserve(unsigned t, struct ActorView v)
{
    for(unsigned i=0;i<3;i++) {
        if(!(v.mask&(1u<<i)))continue;
        unsigned slot=rosterAddr+28*i,species=core->busRead16(core,slot+12);
        if(species!=SPECIES_YANMA && species!=SPECIES_CRABRAWLER)continue;
        uint32_t ob=objectsAddr+36*core->busRead8(core,slot+20);
        uint32_t ss=spritesAddr+68*core->busRead8(core,slot+21);
        if((core->busRead8(core,ob)&0x42) || (core->busRead8(core,ob+1)&0x75))continue;
        unsigned dir=core->busRead8(core,ob+0x18)&15,kind=species==SPECIES_YANMA?0:1;
        if(dir<1 || dir>4)continue;
        struct HoverReading now={.t=t,.generation=v.generation[i],.species=species,
            .x=v.x[i],.y=v.y[i],.direction=dir,.run=1};
        now.nativeFace=core->busRead8(core,ss+0x2a)<4 && !(core->busRead8(core,ss+0x2c)&64);
        int sx=0,sy=0;
        if(!hoverDisplayed(ss,dir,&now.cel,now.pixels,&sx,&sy))continue;
        struct HoverReading *p=&sHoverPrev[i];
        if(p->t+1==t && p->generation==now.generation && p->species==species &&
           p->x==now.x && p->y==now.y && p->direction==dir) {
            now.run=p->run+1;
            if(now.run>3) { /* ignore settling from the preceding step/turn */
                sIdlePairs[kind]++;
                bool changed=memcmp(p->pixels,now.pixels,sizeof now.pixels)!=0;
                assert(changed==(p->cel!=now.cel));
                if(changed) {
                    sWingTurns[kind]++;
                    if(!kind) {
                        sWingDirectionMask|=1u<<dir;
                        if(now.nativeFace && p->nativeFace)sNewFaceTurns++;
                        if(!now.nativeFace && !p->nativeFace)sPausedTurns++;
                    }
                }
                if(!kind && sx>16 && sx<202 && sy>14 && sy<118 && now.run>7) {
                    unsigned bit=1u<<now.cel;
                    if(!(sHoverShots&bit)) {
                        shot(now.cel?"build/atlas-emulator/hover-02.ppm":"build/atlas-emulator/hover-01.ppm");
                        printf("HOVER capture cel=%u t=%u screen=%d,%d world=%u,%u\n",now.cel,t,sx,sy,now.x,now.y);
                        sHoverShots|=bit;
                    }
                }
            }
        }
        if(now.run>sLongestHold[kind])sLongestHold[kind]=now.run;
        *p=now;
    }
}

static void hoverFinish(void)
{
    printf("HOVER idle comparisons=%u/%u, changed graphic=%u/%u, longest pause=%u/%u, direction mask=%u (Yanma/Crabrawler)\n",
           sIdlePairs[0],sIdlePairs[1],sWingTurns[0],sWingTurns[1],sLongestHold[0],sLongestHold[1],sWingDirectionMask);
    printf("HOVER graphic changes with native face clock=%u; with paused stride=%u\n",sNewFaceTurns,sPausedTurns);
    fflush(stdout);
    assert(sIdlePairs[0]>=100 && sIdlePairs[1]>=100 && sLongestHold[0]>=20 && !sWingTurns[1]);
    if(strcmp(getenv("ATLAS_HOVER_PROOF"),"observe")) {
        assert(sNewFaceTurns && sPausedTurns);
        assert(sWingTurns[0]>=12 && __builtin_popcount(sWingDirectionMask)>=2);
        puts("PASS idle Yanma alternates actual wing cels; stationary Crabrawler keeps its native pose");
    }
}
