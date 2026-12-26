/* Natural incidence survey. Never writes game memory; only enumerates admitted
 * actors and reads the single real duel (ARM layouts checked in emulator_abi).
 * Zero exchanges is a legitimate negative result, NOT combat qualification. */
static void territorySurvey(void)
{
    uint32_t d=symbol("sDuel"),w=symbol("sWild"),seed=symbol("gAtlasWorldSeed");
    const char *site=getenv("ATLAS_TERRITORY_SITE");
    if(site){unsigned id=(unsigned)strtoul(site,NULL,10);assert(id==17||id==36||id==37||id==38);foodGeo(id);}
    uint32_t sx=symbol("sMapX"),sy=symbol("sMapY");
    unsigned mixed=0,home=0,aligned=0;
    const unsigned path[]={16,128,32,64,128,16,16,64,32,32,128,64};
    unsigned living=0,pairs=0,near=0,twoBold=0,notices=0,active=0,wind=0,recovery=0,offplayer=0;
    unsigned prevOpen=0,prevCombat=0,prevWind=0,prevRecover=0;
    for(unsigned f=0;f<9600;f++)
    {
        unsigned cycle=f/480,t=f%480,keys=cycle && t<95?path[(cycle-1)%12]:0;
        frames(keys,1);
        struct ActorView v=actors();
        int px=(int16_t)core->busRead16(core,objectsAddr+0x10),py=(int16_t)core->busRead16(core,objectsAddr+0x12);
        for(unsigned i=0;i<3;i++) if(v.mask&(1u<<i))
        {
            living++;
            for(unsigned j=i+1;j<3;j++) if(v.mask&(1u<<j))
            {
                pairs++;
                if(abs((int)v.x[i]-v.x[j])+abs((int)v.y[i]-v.y[j])<=3)
                {
                    near++;
                    uint32_t ki=rosterAddr+28*i,kj=rosterAddr+28*j;
                    if(core->busRead16(core,ki+12)!=core->busRead16(core,kj+12))
                    {
                        mixed++;
                        for(unsigned side=0;side<2;side++)
                        {
                            unsigned owner=side?j:i,guest=side?i:j;uint32_t key=side?kj:ki;
                            int wx=huntDelta((int)(core->busRead32(core,key+4)&0x7ffffff),(int32_t)core->busRead32(core,sx));
                            int wy=(int32_t)core->busRead32(core,key+8)-(int32_t)core->busRead32(core,sy);
                            int depth=abs((int)v.x[guest]-wx)+abs((int)v.y[guest]-wy);
                            if(abs((int)v.x[owner]-wx)+abs((int)v.y[owner]-wy)<=(core->busRead8(core,w+owner*28+23)==2 ? 2 : 0) && depth>=2 && depth<=3)
                            {home++;if(v.x[i]==v.x[j] || v.y[i]==v.y[j])aligned++;}
                        }
                    }
                    if(core->busRead8(core,w+28*i+23)==2 && core->busRead8(core,w+28*j+23)==2)twoBold++;
                }
            }
        }
        unsigned kind=core->busRead8(core,d+21),op=kind==ENCOUNTER_BOUNDARY && core->busRead8(core,d+22)==NOTICE_OPEN;
        unsigned engaged=kind==ENCOUNTER_BOUNDARY && core->busRead8(core,d+20);
        unsigned a=core->busRead8(core,d+24),b=core->busRead8(core,d+36);
        unsigned shotNow=engaged && (a==DUEL_WINDUP || b==DUEL_WINDUP);
        unsigned recovered=engaged && (a==DUEL_RECOVERY || b==DUEL_RECOVERY);
        if((op && !prevOpen)||(engaged && !prevCombat))
        {
            unsigned i=core->busRead8(core,d+4),j=core->busRead8(core,d+12);
            assert(i<3 && j<3 && i!=j && (v.mask&(1u<<i)) && (v.mask&(1u<<j)));
            assert(v.generation[i]==core->busRead32(core,d) && v.generation[j]==core->busRead32(core,d+8));
            int di=abs((int)v.x[i]-px)+abs((int)v.y[i]-py),dj=abs((int)v.x[j]-px)+abs((int)v.y[j]-py);
            printf("NATURAL TERRITORY %s frame=%u lives=%u/%u trainer-dist=%d/%d species=%u/%u\n",op?"warning":"engagement",f,v.generation[i],v.generation[j],di,dj,
                core->busRead16(core,rosterAddr+28*i+12),core->busRead16(core,rosterAddr+28*j+12));
            if(di>6 && dj>6)offplayer++;
        }
        if(op && !prevOpen && !notices++)shot("build/atlas-emulator/territory-01-warning.ppm");
        if(engaged && !prevCombat)active++;
        if(shotNow && !prevWind && !wind++)shot("build/atlas-emulator/territory-02-windup.ppm");
        if(recovered && !prevRecover && !recovery++)shot("build/atlas-emulator/territory-03-recovery.ppm");
        prevOpen=op;prevCombat=engaged;prevWind=shotNow;prevRecover=recovered;
    }
    printf("NATURAL TERRITORY input coverage site=%s differentSpeciesNearFrames=%u homeCandidates=%u withCardinalLane=%u (upper bounds, not eligibility)\n",site?site:"start",mixed,home,aligned);
    assert(living); // a sparse real site may never have two simultaneous lives
    printf("NATURAL TERRITORY SURVEY seed=%u frames=9600 actorFrames=%u pairFrames=%u nearPairFrames=%u boldNearPairFrames=%u warnings=%u engagements=%u windups=%u recoveries=%u beyondTrainerSight=%u\n",
           core->busRead32(core,seed),living,pairs,near,twoBold,notices,active,wind,recovery,offplayer);
}
