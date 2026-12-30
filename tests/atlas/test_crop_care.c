#define ATLAS_CROP_CARE_TEST
#include "behavior_fixture.h"

static bool8 mounted,unknownFlower,unknownPlayer,cueVisible;
static unsigned cueCalls;
bool8 AtlasCrop_VisibleGrowing(unsigned bed,s16 x,s16 y)
{
    assert(bed==0 && x==11 && y==10); cueCalls++;
    return cueVisible;
}
static u16 map[35*34];
bool8 AtlasMount_Active(void) { return mounted; }
/* Mock the ready, matching native map contract rather than treating a tile
 * ID alone as proof of the dry resource. These are host guard tests. */
bool8 AtlasStream_ReadLocalSemantics(const u16 *m,s32 x,s32 y,u16 *e,u16 *s)
{
    if(m!=map || (u32)x>=35 || (u32)y>=34 || (unknownFlower&&x==11&&y==10)
        || (unknownPlayer&&x==10&&y==10)) return FALSE;
    *e=MapGridGetMetatileIdAt(x,y)|(3<<12)|(MapGridGetCollisionAt(x,y)?1<<10:0);
    *s=(waterColumn&&x==waterColumn)?ATLAS_RIVER:ATLAS_DRY;
    return TRUE;
}
static struct ObjectEvent *Reset(unsigned remaining)
{
    memset(&sOrchard,0,sizeof(sOrchard));memset(gObjectEvents,0,sizeof(gObjectEvents));
    careWorldGeneration=54;careWorldActive=TRUE;careCave=FALSE;locked=0;flower=1;
    wall=0;waterColumn=0;submerged=mounted=unknownFlower=unknownPlayer=cueVisible=FALSE;cueCalls=0;
    gPlayerAvatar.objectEventId=0;gPlayerAvatar.tileTransitionState=T_TILE_CENTER;
    gPlayerAvatar.flags=PLAYER_AVATAR_FLAG_ON_FOOT;
    gBackupMapLayout.map=map;gAtlasWorldSeed=sForage.seed=123;longitude=ATLAS_WORLD_WIDTH-1;
    sOrchard.beds[0]=(struct AtlasBerryBed){.x=0,.y=10,.remaining=remaining};
    struct ObjectEvent *p=&gObjectEvents[0];p->active=p->isPlayer=TRUE;
    p->currentCoords.x=p->previousCoords.x=10;p->currentCoords.y=p->previousCoords.y=10;
    p->facingDirection=DIR_EAST;
    return p;
}
static unsigned refusals;
static void Untouched(int x,int y)
{
    struct AtlasOrchard old=sOrchard;
    assert(AtlasBehavior_TendFlower(x,y)==ATLAS_CROP_CARE_NONE);assert(!memcmp(&old,&sOrchard,sizeof(old)));refusals++;
}
static void ResultMatrix(void)
{
    unsigned cases=0;
    // Compare the typed result and legacy ecology bool on every legal timer
    // and both previously tended values; non-success must leave every byte.
    for(unsigned rem=0;rem<=BERRY_GROWTH;rem++)
    for(unsigned tended=0;tended<=1;tended++)
    {
        struct AtlasOrchard farm={0},legacy,old;
        farm.beds[3]=(struct AtlasBerryBed){.x=0,.y=10,.remaining=rem,.tended=tended};
        farm.beds[6]=(struct AtlasBerryBed){.x=42,.y=11,.remaining=333,.tended=TRUE};
        old=legacy=farm;
        enum AtlasCropCareResult want=!rem?ATLAS_CROP_CARE_NONE:tended?ATLAS_CROP_CARE_ALREADY:
            rem>480?ATLAS_CROP_CARE_ROOTING:rem<=150?ATLAS_CROP_CARE_RIPENING:ATLAS_CROP_CARE_TENDED;
        unsigned bed=99;
        enum AtlasCropCareResult result=AtlasOrchard_TendResult(&farm,ATLAS_WORLD_WIDTH,10,&bed);
        assert(result==want && bed==(!rem&&!tended?ATLAS_BEDS:3));
        assert(AtlasOrchard_Tend(&legacy,0,10)==(want==ATLAS_CROP_CARE_TENDED));
        if(want==ATLAS_CROP_CARE_TENDED)
        { old.beds[3].remaining-=150;old.beds[3].tended=TRUE; }
        assert(!memcmp(&old,&farm,sizeof(farm)) && !memcmp(&legacy,&farm,sizeof(farm)));
        cases++;
    }
    for(unsigned rem=0;rem<=BERRY_GROWTH;rem++)
    for(unsigned tended=0;tended<=1;tended++)
    for(unsigned visible=0;visible<=1;visible++)
    {
        Reset(rem);sOrchard.beds[0].tended=tended;cueVisible=visible;
        struct AtlasOrchard old=sOrchard;
        enum AtlasCropCareResult want=!rem?ATLAS_CROP_CARE_NONE:tended?ATLAS_CROP_CARE_ALREADY:
            rem>480?ATLAS_CROP_CARE_ROOTING:rem<=150?ATLAS_CROP_CARE_RIPENING:ATLAS_CROP_CARE_TENDED;
        enum AtlasCropCareResult result=AtlasBehavior_TendFlower(11,10);
        assert(cueCalls==(want!=ATLAS_CROP_CARE_NONE && want!=ATLAS_CROP_CARE_TENDED));
        if(want==ATLAS_CROP_CARE_TENDED)
        { old.beds[0].remaining-=150;old.beds[0].tended=TRUE; }
        else if(!visible) want=ATLAS_CROP_CARE_NONE;
        assert(result==want && !memcmp(&old,&sOrchard,sizeof(old)));
        cases++;
    }
    puts("PASS legacy ecology/typed crop result across every growth tick and both tended values");
    printf("PASS %u exhaustive orchard/bridge/visibility gate cases (visibility itself host stand-in)\n",cases);
    // A terrain lesson is read-only and independent of invisible stock. It
    // does not rely on the locked/frozen state particular to the Study menu.
    Reset(0);struct AtlasOrchard old=sOrchard;
    locked=1;gObjectEvents[0].frozen=TRUE;
    assert(AtlasBehavior_StudyFlower(11,10));assert(!memcmp(&old,&sOrchard,sizeof(old)));
    assert(!AtlasBehavior_StudyFlower(12,10) && !AtlasBehavior_StudyFlower(10,10));
    Reset(600);careWorldGeneration=53;assert(!AtlasBehavior_StudyFlower(11,10));
    Reset(600);submerged=TRUE;assert(!AtlasBehavior_StudyFlower(11,10));
    Reset(600);careCave=TRUE;assert(!AtlasBehavior_StudyFlower(11,10));
    Reset(600);mounted=TRUE;assert(!AtlasBehavior_StudyFlower(11,10));
    Reset(600);flower=0;assert(!AtlasBehavior_StudyFlower(11,10));
    Reset(600);unknownFlower=TRUE;assert(!AtlasBehavior_StudyFlower(11,10));
    Reset(600);gObjectEvents[1].active=TRUE;gObjectEvents[1].currentCoords.x=11;gObjectEvents[1].currentCoords.y=10;
    assert(!AtlasBehavior_StudyFlower(11,10));
    puts("PASS read-only flower lesson on visible dry terrain; wet/cave/mount/occupied/unknown rejected");
}

int main(void)
{
    ResultMatrix();
    struct ObjectEvent *p=Reset(480);
    assert(AtlasBehavior_TendFlower(11,10)==ATLAS_CROP_CARE_TENDED);
    assert(sOrchard.beds[0].remaining==330 && sOrchard.beds[0].tended);
    // The planting transaction operates on existing stock at the wrapped
    // geographic coordinate, not an unrelated plant index or inventory.
    Untouched(11,10);
    for(unsigned i=0;i<330;i++)AtlasOrchard_Tick(&sOrchard);
    assert(!sOrchard.beds[0].remaining && sOrchard.beds[0].wildRipe);
    assert(AtlasOrchard_Stock(&sOrchard,0,10)==2);
    Untouched(11,10);assert(AtlasOrchard_Pick(&sOrchard,0,10,FALSE));
    assert(AtlasOrchard_Stock(&sOrchard,0,10)==1);Untouched(11,10);
    assert(AtlasOrchard_Pick(&sOrchard,0,10,FALSE));assert(sOrchard.beds[0].remaining==600);
    Untouched(11,10);
    for(unsigned i=0;i<120;i++)AtlasOrchard_Tick(&sOrchard);
    assert(AtlasBehavior_TendFlower(11,10)==ATLAS_CROP_CARE_TENDED); // exactly once per next growth cycle
    // Actual bridge plus native visual-stage selector, under host mocks.
    // The same OBJ bud stage can represent an untouched and newly tended bed.
    Reset(300);
    s16 dx,dy;
    assert(AtlasBehavior_Crop(0,longitude,10,&dx,&dy)==2 && dx==1 && dy==0);
    assert(AtlasBehavior_TendFlower(11,10)==ATLAS_CROP_CARE_TENDED && sOrchard.beds[0].remaining==150 && sOrchard.beds[0].tended);
    assert(AtlasBehavior_Crop(0,longitude,10,&dx,&dy)==2 && dx==1 && dy==0);
    Untouched(11,10);
    puts("PASS actual host crop bridge: accepted bud 300->150 with identical visual stage2 before/after");
    Reset(481);Untouched(11,10);Reset(150);Untouched(11,10);Reset(0);Untouched(11,10);
    Reset(480);careWorldGeneration=53;Untouched(11,10);
    Reset(480);careWorldActive=FALSE;Untouched(11,10);
    Reset(480);careCave=TRUE;Untouched(11,10);
    Reset(480);submerged=TRUE;Untouched(11,10);
    Reset(480);mounted=TRUE;Untouched(11,10);
    Reset(480);locked=1;Untouched(11,10);
    Reset(480);waterColumn=10;Untouched(11,10);
    Reset(480);waterColumn=11;Untouched(11,10);
    Reset(480);wall=1;Untouched(11,10);
    Reset(480);unknownFlower=TRUE;Untouched(11,10);
    Reset(480);unknownPlayer=TRUE;Untouched(11,10);
    Reset(480);flower=0;Untouched(11,10);
    Reset(480);sForage.seed=456;Untouched(11,10);
    Reset(480);sOrchard.beds[0].x=10;Untouched(11,10);
    Reset(480);Untouched(12,10);Untouched(10,10);Untouched(10,9);
    p=Reset(480);p->facingDirection=DIR_NORTH;Untouched(11,10);
    p=Reset(480);p->active=FALSE;Untouched(11,10);
    p=Reset(480);p->isPlayer=FALSE;Untouched(11,10);
    p=Reset(480);p->frozen=TRUE;Untouched(11,10);
    p=Reset(480);p->heldMovementActive=TRUE;Untouched(11,10);
    p=Reset(480);p->heldMovementActive=p->heldMovementFinished=TRUE;
    assert(AtlasBehavior_TendFlower(11,10)==ATLAS_CROP_CARE_TENDED&&sOrchard.beds[0].remaining==330);
    Reset(480);gPlayerAvatar.flags=0;Untouched(11,10);
    Reset(480);gPlayerAvatar.flags|=PLAYER_AVATAR_FLAG_FORCED_MOVE;Untouched(11,10);
    p=Reset(480);p->singleMovementActive=TRUE;Untouched(11,10);
    p=Reset(480);p->previousCoords.x=9;Untouched(11,10);
    Reset(480);gPlayerAvatar.tileTransitionState=T_TILE_TRANSITION;Untouched(11,10);
    Reset(480);gPlayerAvatar.objectEventId=OBJECT_EVENTS_COUNT;Untouched(11,10);
    Reset(480);gObjectEvents[1].active=TRUE;gObjectEvents[1].currentCoords.x=11;gObjectEvents[1].currentCoords.y=10;Untouched(11,10);
    printf("PASS actual ordinary crop bridge: exact wrap, per-cycle bonus, %u refusal snapshots; no added stock\n",refusals);
}
