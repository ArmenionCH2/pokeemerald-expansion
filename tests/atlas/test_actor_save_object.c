#include "global.h"
#include <assert.h>
#include <stdio.h>

/* Only the named native ObjectEvent fields read by the pure predicate;
 * actual ARM save-copy and historical flash replay are emulator tested. */
struct ObjectEvent
{
    u16 graphicsId;
    u8 mapNum,mapGroup,localId,movementType;
    bool8 active,isPlayer;
};
#include "atlas_actor_save.h"

int main(void)
{
    struct ObjectEvent original={
        .active=TRUE,.localId=100,.graphicsId=OBJ_EVENT_MON|SPECIES_FRILLISH,
        .mapGroup=MAP_GROUP(MAP_ATLAS_WORLD),.mapNum=MAP_NUM(MAP_ATLAS_WORLD),
        .movementType=MOVEMENT_TYPE_NONE
    };
    unsigned cases=0;
    for(unsigned i=0;i<ATLAS_ACTOR_ROSTER_CAPACITY;i++)
    {
        struct ObjectEvent o=original;o.localId+=i;
        assert(AtlasActor_IsTransientSaveObject(TRUE,&o));cases++;
        assert(!AtlasActor_IsTransientSaveObject(FALSE,&o));cases++;
        struct ObjectEvent snapshot=o;
        if(AtlasActor_IsTransientSaveObject(TRUE,&o))snapshot.active=FALSE;
        assert(o.active&&!snapshot.active&&o.graphicsId==snapshot.graphicsId);
        // Old saves can contain this exact active record encoded with
        // swapped graphics bytes. Native LoadObjectEvents decodes first.
        u16 encoded=(o.graphicsId>>8)|(o.graphicsId<<8);
        o.graphicsId=(encoded>>8)|(encoded<<8);
        assert(AtlasActor_IsTransientSaveObject(TRUE,&o));cases++;
        o.active=FALSE;assert(!AtlasActor_IsTransientSaveObject(TRUE,&o));cases++;
    }
    for(unsigned id=0;id<256;id++)
    {
        struct ObjectEvent o=original;o.localId=id;
        assert(AtlasActor_IsTransientSaveObject(TRUE,&o)==(id>=100&&id<100+ATLAS_ACTOR_ROSTER_CAPACITY));cases++;
    }
    for(unsigned v=0;v<256;v++)
    {
        struct ObjectEvent o=original;o.mapGroup=v;
        assert(AtlasActor_IsTransientSaveObject(TRUE,&o)==(v==MAP_GROUP(MAP_ATLAS_WORLD)));cases++;
        o=original;o.mapNum=v;
        assert(AtlasActor_IsTransientSaveObject(TRUE,&o)==(v==MAP_NUM(MAP_ATLAS_WORLD)));cases++;
        o=original;o.movementType=v;
        assert(AtlasActor_IsTransientSaveObject(TRUE,&o)==(v==MOVEMENT_TYPE_NONE));cases++;
    }
    for(unsigned gfx=0;gfx<65536;gfx++)
    {
        struct ObjectEvent o=original;o.graphicsId=gfx;
        assert(AtlasActor_IsTransientSaveObject(TRUE,&o)==(gfx>OBJ_EVENT_MON&&gfx<OBJ_EVENT_MON+NUM_SPECIES));cases++;
    }
    original.isPlayer=TRUE;
    assert(!AtlasActor_IsTransientSaveObject(TRUE,&original));cases++;
    printf("PASS %u exact Atlas transient save object identity cases; decoded graphics, original live object and non-Atlas identity preserved\n",cases);
    return 0;
}
