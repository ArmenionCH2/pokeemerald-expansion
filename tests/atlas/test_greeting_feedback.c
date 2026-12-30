#include "global.h"
#include "atlas_greeting_feedback.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    static const enum AtlasGreetingCue expected[]={
        [ATLAS_RIDE_TRUST_REFUSED]=ATLAS_GREETING_CUE_SPACE,
        [ATLAS_RIDE_TRUST_WAIT]=ATLAS_GREETING_CUE_NONE,
        [ATLAS_RIDE_TRUST_SAME_VISIT]=ATLAS_GREETING_CUE_LATER,
        [ATLAS_RIDE_TRUST_GREETING]=ATLAS_GREETING_CUE_ACCEPTED,
        [ATLAS_RIDE_TRUST_READY]=ATLAS_GREETING_CUE_NONE,
        [ATLAS_RIDE_TRUST_UNTRACKED_REFUSED]=ATLAS_GREETING_CUE_NONE,
        [ATLAS_RIDE_TRUST_UNTRACKED_REFUSED+1]=ATLAS_GREETING_CUE_NONE, // unknown future value
    };
    unsigned count=0, shown=0;
    for(unsigned result=0;result<sizeof(expected)/sizeof(expected[0]);result++)
    for(unsigned mask=0;mask<16;mask++)
    {
        // All combinations of actual dry contact, unlocked field,
        // occupied location banner and requested/active pin guidance.
        enum AtlasGreetingCue cue=AtlasGreetingFeedback_Select(result,
            !!(mask&1),!!(mask&2),!!(mask&4),!!(mask&8));
        assert(cue==(mask==3?expected[result]:ATLAS_GREETING_CUE_NONE));
        count++;
        shown+=cue!=ATLAS_GREETING_CUE_NONE;
    }
    assert(shown==3);
    // The successful crop receipt uses the identical availability policy.
    // Neither an occupied location/greeting banner nor an active/requested
    // guide can be replaced, regardless of the underlying correct care.
    unsigned accepted=0;
    for(unsigned mask=0;mask<8;mask++)
    {
        bool8 available=AtlasFieldFeedback_CanShow(!!(mask&1),!!(mask&2),!!(mask&4));
        assert(available==(mask==1));
        accepted+=available;
    }
    assert(accepted==1);
    puts("PASS 8 common field-caption availability cases: exactly one idle safe field.");
    printf("PASS %u actual-result presentation cases; exactly %u safe captions, cooldown/ride/unknown/busy silent\n",count,shown);
}
