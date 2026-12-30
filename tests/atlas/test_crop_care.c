#define ATLAS_CROP_CARE_TEST
#include "behavior_fixture.h"

static bool8 mounted,unknownFlower,unknownPlayer;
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
    wall=0;waterColumn=0;submerged=mounted=unknownFlower=unknownPlayer=FALSE;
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
    assert(!AtlasBehavior_TendFlower(x,y));assert(!memcmp(&old,&sOrchard,sizeof(old)));refusals++;
}
int main(void)
{
    struct ObjectEvent *p=Reset(480);
    assert(AtlasBehavior_TendFlower(11,10));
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
    assert(AtlasBehavior_TendFlower(11,10)); // exactly once per next growth cycle
    // Actual bridge plus native visual-stage selector, under host mocks.
    // The same OBJ bud stage can represent an untouched and newly tended bed.
    Reset(300);
    s16 dx,dy;
    assert(AtlasBehavior_Crop(0,longitude,10,&dx,&dy)==2 && dx==1 && dy==0);
    assert(AtlasBehavior_TendFlower(11,10) && sOrchard.beds[0].remaining==150 && sOrchard.beds[0].tended);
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
    assert(AtlasBehavior_TendFlower(11,10)&&sOrchard.beds[0].remaining==330);
    Reset(480);gPlayerAvatar.flags=0;Untouched(11,10);
    Reset(480);gPlayerAvatar.flags|=PLAYER_AVATAR_FLAG_FORCED_MOVE;Untouched(11,10);
    p=Reset(480);p->singleMovementActive=TRUE;Untouched(11,10);
    p=Reset(480);p->previousCoords.x=9;Untouched(11,10);
    Reset(480);gPlayerAvatar.tileTransitionState=T_TILE_TRANSITION;Untouched(11,10);
    Reset(480);gPlayerAvatar.objectEventId=OBJECT_EVENTS_COUNT;Untouched(11,10);
    Reset(480);gObjectEvents[1].active=TRUE;gObjectEvents[1].currentCoords.x=11;gObjectEvents[1].currentCoords.y=10;Untouched(11,10);
    printf("PASS actual ordinary crop bridge: exact wrap, per-cycle bonus, %u refusal snapshots; no added stock\n",refusals);
}
