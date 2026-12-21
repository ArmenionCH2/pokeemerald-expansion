#include "global.h"
#include "atlas_intent.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    struct AtlasIntent move={0};
    assert(AtlasIntent_Offer(&move,INTENT_IDLE,2,TRUE));
    assert(AtlasIntent_Offer(&move,INTENT_ALERT,1,FALSE));
    assert(!AtlasIntent_Offer(&move,INTENT_SOCIAL,4,TRUE));
    assert(move.direction==1 && !move.walk);
    assert(AtlasIntent_Offer(&move,INTENT_POSITION,4,TRUE));
    assert(AtlasIntent_Offer(&move,INTENT_EVADE,3,TRUE));
    assert(!AtlasIntent_Offer(&move,INTENT_FACE,1,FALSE));
    assert(!AtlasIntent_Offer(&move,INTENT_FLEE,5,FALSE));
    assert(move.direction==3 && move.walk);
    AtlasIntent_Cancel(&move);
    assert(!move.direction && move.walk);
    assert(AtlasIntent_Offer(&move,INTENT_IDLE,1,FALSE));
    puts("Intent precedence, invalid requests and cancellation passed");
}
