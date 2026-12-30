/* Native cave survey proof; all movement/Study/pin/save via ordinary keypad.
 * The route begins at the existing real GEO-assisted cave entrance. The
 * independent observer reads only actual loaded tiles and exact saved masks. */
struct SurveyExpected
{
    unsigned visible,unknown,solid,blocked;
    u8 mask[50];
};
static bool8 surveyOpenTile(int x,int y)
{
    return x>=0&&x<20&&y>=0&&y<20&&!(caveTile(y*20+x)&0xc00);
}
static void surveyRecord(const struct AtlasSaveState *state,s32 ax,s32 ay,u8 bits[50])
{
    struct RestoreRecord records[ATLAS_DISCOVERY_MAX_CHUNKS];
    restoreRecords(state,records);memset(bits,0,50);
    for(unsigned i=0;i<state->count;i++)if(records[i].key.layer==ATLAS_DISCOVERY_CAVE
        &&records[i].key.x==ax&&records[i].key.y==ay){
        memcpy(bits,records[i].key.tiles,50);return;
    }
    assert(FALSE);
}
static struct SurveyExpected surveyExpected(const struct AtlasSaveState *state)
{
    uint32_t save=symbol("gSaveBlock1Ptr"),avatar=symbol("gPlayerAvatar");
    int pos=localPosition(save),x=pos%20,y=pos/20;
    uint32_t player=objectsAddr+36*core->busRead8(core,avatar+5);
    unsigned face=core->busRead8(core,player+0x18)&15;
    assert(face>=1&&face<=4&&!core->busRead8(core,avatar+3));
    const int fx[]={0,0,0,-1,1},fy[]={0,1,-1,0,0};
    unsigned sid=core->busRead8(core,avatar+4);assert(sid<64);
    uint32_t sprite=spritesAddr+68*sid;
    int sx=(int16_t)core->busRead16(core,sprite+0x20)+(int16_t)core->busRead16(core,sprite+0x24);
    int sy=(int16_t)core->busRead16(core,sprite+0x22)+(int16_t)core->busRead16(core,sprite+0x26);
    if(core->busRead8(core,sprite+0x3e)&2){
        sx+=(int16_t)core->busRead16(core,symbol("gSpriteCoordOffsetX"));
        sy+=(int16_t)core->busRead16(core,symbol("gSpriteCoordOffsetY"));
    }
    s32 ax,ay;nativeWorldPosition(&ax,&ay,TRUE);
    u8 bits[50];surveyRecord(state,ax,ay,bits);
    struct SurveyExpected out={0};
    for(int i=0;i<3;i++)
    {
        int f=i?2:3,r=i==1?-1:i==2?1:0;
        int dx=fx[face]*f-fy[face]*r,dy=fy[face]*f+fx[face]*r;
        int tx=x+dx,ty=y+dy;
        bool8 valid=tx>=0&&tx<20&&ty>=0&&ty<20;
        bool8 screen=sx+dx*16>=16&&sx+dx*16<=224&&sy+dy*16>=24&&sy+dy*16<=136;
        // For a 3-cardinal ray, F1 and F2 must be open. For a
        // (F2 +/- side1) ray, F1 then F1 +/- side1 must be open.
        bool8 clear=surveyOpenTile(x+fx[face],y+fy[face])
            &&surveyOpenTile(x+fx[face]*(i?1:2)-fy[face]*r,y+fy[face]*(i?1:2)+fx[face]*r);
        if(!valid||!screen||!clear){out.blocked++;continue;}
        out.visible++;
        unsigned bit=ty*20+tx;
        if(!(bits[bit/8]&(1u<<(bit%8))))
        {
            out.mask[bit/8]|=1u<<(bit%8);out.unknown++;
            out.solid+=!surveyOpenTile(tx,ty);
        }
    }
    printf("SURVEY local(%d,%d) face%u actual sprite(%d,%d), visible%u unknown%u solidUnknown%u blocked%u\n",
        x,y,face,sx,sy,out.visible,out.unknown,out.solid,out.blocked);
    return out;
}
static void surveyCompare(const struct AtlasSaveState *before,const struct AtlasSaveState *after,const u8 mask[50])
{
    s32 ax,ay;nativeWorldPosition(&ax,&ay,TRUE);
    assert(before->seed==after->seed&&before->count==after->count);
    assert(!memcmp(before->journal+ATLAS_HISTORY_OFFSET,after->journal+ATLAS_HISTORY_OFFSET,
        ATLAS_JOURNAL_BYTES-ATLAS_HISTORY_OFFSET));
    struct RestoreRecord a[ATLAS_DISCOVERY_MAX_CHUNKS],b[ATLAS_DISCOVERY_MAX_CHUNKS];
    restoreRecords(before,a);restoreRecords(after,b);
    for(unsigned i=0;i<before->count;i++)
    {
        const struct AtlasDiscoveryChunk *old=&a[i].key;
        unsigned found=0;
        for(unsigned j=0;j<after->count;j++)
        {
            const struct AtlasDiscoveryChunk *now=&b[j].key;
            if(old->layer!=now->layer||old->x!=now->x||old->y!=now->y)continue;
            found++;
            for(unsigned t=0;t<50;t++)assert(now->tiles[t]==(old->tiles[t]|
                ((old->layer==ATLAS_DISCOVERY_CAVE&&old->x==ax&&old->y==ay)?mask[t]:0)));
        }
        assert(found==1);
    }
}
static void surveyTurn(unsigned key,unsigned face)
{
    uint32_t save=symbol("gSaveBlock1Ptr"),avatar=symbol("gPlayerAvatar");
    int pos=localPosition(save);
    frames(key,1);frames(0,30);
    uint32_t player=objectsAddr+36*core->busRead8(core,avatar+5);
    assert(localPosition(save)==pos&&!core->busRead8(core,avatar+3));
    assert((core->busRead8(core,player+0x18)&15)==face);
}
static struct SurveyExpected surveyStudy(const char *image,unsigned expectedOutcome)
{
    struct AtlasSaveState before,after;struct StudyDex oldDex,newDex;
    uint32_t save=symbol("gSaveBlock1Ptr");int pos=localPosition(save);
    mapSnapshot(&before);studyReadDex(&oldDex);
    struct SurveyExpected expected=surveyExpected(&before);
    studyOpen();char cue[120];studyDecode(symbol("gStringVar4"),cue,sizeof cue);
    printf("SURVEY actual Field Study text: %s\n",cue);
    u8 zero[50]={0};
    if(expectedOutcome==0)
    {
        assert(expected.unknown&&strstr(cue,"No wildlife in sight here."));
        surveyCompare(&before,&before,zero); // independent baseline view
    }
    else if(expectedOutcome==1)
    {
        assert(expected.unknown&&strstr(cue,"Mapped the view ahead.")&&strstr(cue,"Check WORLD MAP."));
    }
    else if(expectedOutcome==2)
        assert(!expected.unknown&&expected.visible&&strstr(cue,"This view is already mapped."));
    else
        assert(!expected.visible&&strstr(cue,"Can't see farther this way."));
    shot(image);mapSnapshot(&after);studyReadDex(&newDex);
    assert(!memcmp(&oldDex,&newDex,sizeof oldDex));
    surveyCompare(&before,&after,expectedOutcome==1?expected.mask:zero);
    if(expectedOutcome!=1)assert(!memcmp(before.journal,after.journal,ATLAS_JOURNAL_BYTES));
    studyClose(2);assert(localPosition(save)==pos);
    return expected;
}
static void caveSurveyEntryProof(bool8 baseline)
{
    uint32_t save=symbol("gSaveBlock1Ptr");assert(localPosition(save)==50);
    surveyTurn(128,1); // actual south-facing look, not moving through terrain
    shot("build/atlas-emulator/survey-entry-field.ppm");
    // Actual current map before Study. Camera/marker/pins are not changed.
    mapOpen(ATLAS_DISCOVERY_CAVE);mapWait();
    shot("build/atlas-emulator/survey-map-before.ppm");mapClose();
    const struct SurveyExpected first=surveyStudy(baseline?"build/atlas-emulator/survey-parent-study.ppm":"build/atlas-emulator/survey-first-study.ppm",baseline?0:1);
    assert(first.visible==3&&first.unknown==3&&!first.solid);
    if(baseline){puts("PASS parent actual three visible uncharted cave floors; ordinary Study leaves journal exact");return;}
    surveyStudy("build/atlas-emulator/survey-repeat.ppm",2);
    surveyTurn(32,3);surveyStudy("build/atlas-emulator/survey-blocked.ppm",3);
    mapOpen(ATLAS_DISCOVERY_CAVE);mapWait();
    shot("build/atlas-emulator/survey-map-after.ppm");mapClose();
    // Save/Continue BEFORE walking across any of the surveyed cells.
    struct AtlasSaveState before,after;mapSnapshot(&before);
    featureColdContinue(48);mapSnapshot(&after);
    assert(localPosition(save)==50&&!memcmp(before.journal,after.journal,ATLAS_JOURNAL_BYTES));
    mapOpen(ATLAS_DISCOVERY_CAVE);mapWait();
    shot("build/atlas-emulator/survey-map-continued.ppm");mapClose();
    puts("PASS actual entry surveyed exactly three visible floor cells; same-face repeat, blocked west, map and cold Continue before visiting any preserve result/pins/Dex");
    // Deliberately walk the two actual open south tiles into the entry
    // room. The next ring includes native visible wall faces; never use
    // a generated target or inject coordinates.
    caveStep(save,20);caveStep(save,20);
    struct AtlasSaveState room;mapSnapshot(&room);
    struct SurveyExpected wall=surveyExpected(&room);
    if(!wall.solid)
    {
        // This exact known route is only accepted if the live wall-face
        // witness exists; do not quietly substitute a synthetic claim.
        puts("INCONCLUSIVE actual solid-face witness at room centre");
        assert(wall.solid);
    }
    wall=surveyStudy("build/atlas-emulator/survey-solid-study.ppm",1);
    assert(wall.solid);
    printf("PASS native survey recorded %u visible solid near face(s), left all occluded/outside cells untouched\n",wall.solid);
    caveStep(save,-20);caveStep(save,-20);assert(localPosition(save)==50);
}
