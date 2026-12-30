// Independent priority oracle: sort eligible slots by category, then
// recency, then lower slot. No production allocation helper is called.
enum ProbeAction { PROBE_REJECT_GREET, PROBE_CALM_GREET, PROBE_REJECT_REQUEST,
    PROBE_WILLING_REQUEST, PROBE_SUCCESSFUL_CARE, PROBE_ACTIONS };
enum { PROBE_CARE_RECEIPT = 99 };
static unsigned Probe(struct AtlasRideTrust *m,
    const struct AtlasActorSpawnKey *key,unsigned action)
{
    switch(action)
    {
    case PROBE_REJECT_GREET:return AtlasRideTrust_Greet(m,key,FALSE);
    case PROBE_CALM_GREET:return AtlasRideTrust_Greet(m,key,TRUE);
    case PROBE_REJECT_REQUEST:return AtlasRideTrust_Request(m,key,FALSE);
    case PROBE_WILLING_REQUEST:return AtlasRideTrust_Request(m,key,TRUE);
    default:AtlasRideTrust_Care(m,key);return PROBE_CARE_RECEIPT;
    }
}
static unsigned ChooseOracle(const struct AtlasRideTrust *m,bool8 earning)
{
    unsigned best=ATLAS_RIDE_TRUST_SLOTS,bestRank=UINT32_MAX;
    for(unsigned i=0;i<ATLAS_RIDE_TRUST_SLOTS;i++)
    {
        const struct AtlasRideTrustEntry *e=&m->entries[i];
        unsigned category=!e->key.species?0:e->points?2:1;
        if(category==2&&!earning)continue;
        unsigned rank=category*1024+(category?(255-e->age)*4:0)+i;
        if(rank<bestRank){bestRank=rank;best=i;}
    }
    return best;
}
static unsigned FindOracle(const struct AtlasRideTrust *m,const struct AtlasActorSpawnKey *key)
{
    for(unsigned i=0;i<ATLAS_RIDE_TRUST_SLOTS;i++)
        if(m->entries[i].key.species&&AtlasActor_SpawnKeyEquals(&m->entries[i].key,key))return i;
    return ATLAS_RIDE_TRUST_SLOTS;
}
static unsigned ApplyOracle(struct AtlasRideTrust *m,const struct AtlasActorSpawnKey *key,unsigned action)
{
    unsigned i=FindOracle(m,key);
    if(i==ATLAS_RIDE_TRUST_SLOTS)
    {
        i=ChooseOracle(m,action==PROBE_CALM_GREET||action==PROBE_SUCCESSFUL_CARE);
        if(i==ATLAS_RIDE_TRUST_SLOTS)return ATLAS_RIDE_TRUST_UNTRACKED_REFUSED;
        struct AtlasRideTrustEntry fresh={.key=*key,.apart=TRUE};
        m->entries[i]=fresh;
    }
    for(unsigned j=0;j<ATLAS_RIDE_TRUST_SLOTS;j++)
    {
        if(j==i)m->entries[j].age=0;
        else if(m->entries[j].key.species&&m->entries[j].age!=255)m->entries[j].age++;
    }
    struct AtlasRideTrustEntry *e=&m->entries[i];
    if(action==PROBE_SUCCESSFUL_CARE)
    {
        e->points=e->points>=ATLAS_RIDE_TRUST_REQUIRED-2?ATLAS_RIDE_TRUST_REQUIRED:e->points+2;
        e->apart=FALSE;e->cooldown=ATLAS_RIDE_TRUST_COOLDOWN;
        return PROBE_CARE_RECEIPT;
    }
    if(e->cooldown)return ATLAS_RIDE_TRUST_WAIT;
    e->cooldown=ATLAS_RIDE_TRUST_COOLDOWN;
    switch(action)
    {
    case PROBE_REJECT_GREET:
    case PROBE_REJECT_REQUEST:return ATLAS_RIDE_TRUST_REFUSED;
    case PROBE_WILLING_REQUEST:return e->points==ATLAS_RIDE_TRUST_REQUIRED?ATLAS_RIDE_TRUST_READY:ATLAS_RIDE_TRUST_REFUSED;
    default:
        if(!e->apart)return ATLAS_RIDE_TRUST_SAME_VISIT;
        e->apart=FALSE;
        if(e->points<ATLAS_RIDE_TRUST_REQUIRED)e->points++;
        return ATLAS_RIDE_TRUST_GREETING;
    }
}
static void AssertProbe(const struct AtlasRideTrust *initial,
    const struct AtlasActorSpawnKey *key,unsigned act)
{
    struct AtlasRideTrust actual,want;memcpy(&actual,initial,sizeof actual);memcpy(&want,initial,sizeof want);
    unsigned result=ApplyOracle(&want,key,act);
    assert((unsigned)Probe(&actual,key,act)==result);
    assert(!memcmp(&actual,&want,sizeof actual));
    if(result==ATLAS_RIDE_TRUST_UNTRACKED_REFUSED)
    {
        assert(!memcmp(initial,&actual,sizeof actual));
        assert(!AtlasRideTrust_Points(&actual,key));
        assert(AtlasRideTrust_SilentResult(result));
    }
}
static void RetentionMatrix(void)
{
    const unsigned ages[]={0,1,254,255};
    struct AtlasActorSpawnKey keys[ATLAS_RIDE_TRUST_SLOTS];
    for(unsigned i=0;i<ATLAS_RIDE_TRUST_SLOTS;i++)keys[i]=Key(77,30+i,0);
    struct AtlasActorSpawnKey outsider=Key(77,30,1); // same species and birthplace, different layer
    unsigned matrices=0,unknown=0,known=0;
    for(unsigned composition=0;composition<81;composition++)
    for(unsigned agePattern=0;agePattern<256;agePattern++)
    {
        struct AtlasRideTrust m={0};AtlasRideTrust_SetWorld(&m,42,34);
        unsigned state=composition,age=agePattern;
        for(unsigned i=0;i<ATLAS_RIDE_TRUST_SLOTS;i++)
        {
            unsigned kind=state%3,idx=age%4;state/=3;age/=4;
            if(!kind)continue;
            m.entries[i]=(struct AtlasRideTrustEntry){.key=keys[i],
                .points=kind==1?0:1+(agePattern+i)%3,
                .age=ages[idx],.cooldown=(agePattern>>(i+2))&1?ATLAS_RIDE_TRUST_COOLDOWN:0,
                .apart=(composition>>i)&1};
        }
        for(unsigned act=0;act<PROBE_ACTIONS;act++)
        {
            AssertProbe(&m,&outsider,act);unknown++;
            for(unsigned i=0;i<ATLAS_RIDE_TRUST_SLOTS;i++)if(m.entries[i].key.species)
            {
                AssertProbe(&m,&keys[i],act);known++;
            }
        }
        matrices++;
    }
    printf("PASS %u cache/age matrices, %u unknown and %u exact-key actions, all 88 bytes oracle parity\n",matrices,unknown,known);

    // Four independently earned contacts, then more than the cache's
    // capacity of refused strangers. Rejecting offers must not erase or
    // even age any remembered bond. No fake cooldown/familiarity.
    struct AtlasRideTrust m={0};AtlasRideTrust_SetWorld(&m,42,34);
    for(unsigned i=0;i<ATLAS_RIDE_TRUST_SLOTS;i++)assert(AtlasRideTrust_Greet(&m,&keys[i],TRUE)==ATLAS_RIDE_TRUST_GREETING);
    struct AtlasRideTrust saved;memcpy(&saved,&m,sizeof saved);
    for(unsigned i=0;i<64;i++)
    {
        struct AtlasActorSpawnKey stranger=Key(77,200+i,i&1);
        assert(AtlasRideTrust_Greet(&m,&stranger,FALSE)==ATLAS_RIDE_TRUST_UNTRACKED_REFUSED);
        assert(AtlasRideTrust_Request(&m,&stranger,TRUE)==ATLAS_RIDE_TRUST_UNTRACKED_REFUSED);
        assert(!AtlasRideTrust_Points(&m,&stranger));
        assert(!memcmp(&saved,&m,sizeof m));
    }
    for(unsigned i=0;i<ATLAS_RIDE_TRUST_SLOTS;i++)assert(AtlasRideTrust_Points(&m,&keys[i])==1);

    // One genuinely accepted newcomer still earns immediately, evicting
    // the oldest earned key only because no disposable receipt remains.
    assert(AtlasRideTrust_Greet(&m,&outsider,TRUE)==ATLAS_RIDE_TRUST_GREETING);
    assert(!AtlasRideTrust_Points(&m,&keys[0])&&AtlasRideTrust_Points(&m,&outsider)==1);
    for(unsigned i=1;i<ATLAS_RIDE_TRUST_SLOTS;i++)assert(AtlasRideTrust_Points(&m,&keys[i])==1);
    assert(AtlasRideTrust_Greet(&m,&outsider,TRUE)==ATLAS_RIDE_TRUST_WAIT);
    Wait(&m,&outsider);
    assert(AtlasRideTrust_Greet(&m,&outsider,TRUE)==ATLAS_RIDE_TRUST_SAME_VISIT);
    assert(AtlasRideTrust_Points(&m,&outsider)==1);

    // Actual earning care receipt: +2, not instantly ready. The existing
    // native care transaction (separate test_first_aid) is the once-per-
    // injury authority; rejected aid does not call this function.
    struct AtlasActorSpawnKey patient=Key(77,400,0);
    AtlasRideTrust_Care(&m,&patient);
    assert(AtlasRideTrust_Points(&m,&patient)==2);
    assert(!AtlasRideTrust_Points(&m,&keys[1]));
    assert(AtlasRideTrust_Request(&m,&patient,TRUE)==ATLAS_RIDE_TRUST_WAIT);
    Wait(&m,&patient);
    assert(AtlasRideTrust_Request(&m,&patient,TRUE)==ATLAS_RIDE_TRUST_REFUSED);
    assert(AtlasRideTrust_Points(&m,&patient)==2);

    // No cross-world/version/medium/invalid birth identity touches even
    // the recency bits; same-species keys never alias.
    struct AtlasActorSpawnKey bad[6]={patient,patient,patient,patient,patient,patient};
    bad[0].worldSeed++;bad[1].generationVersion++;bad[2].layer=2;
    bad[3].worldX=-1;bad[4].species=0;bad[5].worldY=ATLAS_WORLD_HALF_HEIGHT;
    memcpy(&saved,&m,sizeof m);
    for(unsigned act=0;act<PROBE_ACTIONS;act++)
    {
        for(unsigned i=0;i<6;i++)
        {
            assert((unsigned)Probe(&m,&bad[i],act)==(act==PROBE_SUCCESSFUL_CARE?PROBE_CARE_RECEIPT:ATLAS_RIDE_TRUST_REFUSED));
            assert(!memcmp(&saved,&m,sizeof m));
        }
        assert((unsigned)Probe(&m,NULL,act)==(act==PROBE_SUCCESSFUL_CARE?PROBE_CARE_RECEIPT:ATLAS_RIDE_TRUST_REFUSED));
        assert(!memcmp(&saved,&m,sizeof m));
        assert((unsigned)Probe(NULL,&patient,act)==(act==PROBE_SUCCESSFUL_CARE?PROBE_CARE_RECEIPT:ATLAS_RIDE_TRUST_REFUSED));
    }
    for(unsigned r=ATLAS_RIDE_TRUST_REFUSED;r<=ATLAS_RIDE_TRUST_UNTRACKED_REFUSED+1;r++)
        assert(AtlasRideTrust_SilentResult(r)==(r==ATLAS_RIDE_TRUST_WAIT||r==ATLAS_RIDE_TRUST_UNTRACKED_REFUSED));
    puts("PASS 128 rejected stranger offers byte-identical; true new greeting/care evict earned only when required, exact cooldown/visit/world/layer guards");
}
