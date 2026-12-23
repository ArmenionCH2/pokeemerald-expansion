#include "global.h"
#include "atlas_calls.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    enum { N = ATLAS_ACTOR_ROSTER_CAPACITY };
    _Static_assert(N >= 3, "Test needs two speakers and a shared listener");
    _Static_assert(sizeof(struct AtlasCalls) <= N * (N <= 16 ? 8 : 16), "Per-actor call budget");
    struct AtlasCalls calls = {0};
    struct AtlasActorHandle first = {.slot = 0, .generation = 1};
    struct AtlasActorHandle second = {.slot = 1, .generation = 2};
    struct AtlasActorHandle last = {.slot = N - 1, .generation = N};
    struct AtlasActorHandle next = {.slot = N - 1, .generation = N + 1};
    struct AtlasActorHandle invalid = {.slot = N, .generation = 1};
    u32 audience[N];
    for (unsigned i = 0; i < N; i++) audience[i] = i + 1;

    AtlasCalls_Send(&calls, first, ATLAS_CALL_HELP, 40, audience);
    AtlasCalls_Send(&calls, second, ATLAS_CALL_ALARM, 1, audience);
    AtlasCalls_Tick(&calls);
    assert(!AtlasCalls_Peek(&calls, second, first, ATLAS_CALL_ALARM));
    assert(!AtlasCalls_Receive(&calls, first, first, ATLAS_CALL_HELP));
    assert(!AtlasCalls_Receive(&calls, first, invalid, ATLAS_CALL_HELP));
    assert(!AtlasCalls_Receive(&calls, invalid, second, ATLAS_CALL_HELP));
    for (unsigned i = 1; i < N; i++)
    {
        struct AtlasActorHandle h = {.slot = i, .generation = audience[i]};
        assert(AtlasCalls_Peek(&calls, first, h, ATLAS_CALL_HELP) == 39);
        assert(!AtlasCalls_Receive(&calls, first, h, ATLAS_CALL_ALARM));
        assert(AtlasCalls_Receive(&calls, first, h, ATLAS_CALL_HELP) == 39);
        assert(!AtlasCalls_Receive(&calls, first, h, ATLAS_CALL_HELP));
    }

    // Canceling a call must leave its speaker's incoming messages intact.
    AtlasCalls_Send(&calls, first, ATLAS_CALL_STRIKE, 48, audience);
    AtlasCalls_Send(&calls, second, ATLAS_CALL_HELP, 96, audience);
    AtlasCalls_Cancel(&calls, second, ATLAS_CALL_HELP);
    assert(!AtlasCalls_Peek(&calls, second, last, ATLAS_CALL_HELP));
    assert(AtlasCalls_Receive(&calls, first, second, ATLAS_CALL_STRIKE) == 48);

    // A stale probe cannot erase a valid bit. A new send to the replacement
    // invalidates both the departed actor's outgoing voice and incoming bits.
    AtlasCalls_Send(&calls, last, ATLAS_CALL_ALARM, 36, audience);
    assert(!AtlasCalls_Receive(&calls, first, next, ATLAS_CALL_STRIKE));
    assert(AtlasCalls_Peek(&calls, first, last, ATLAS_CALL_STRIKE) == 48);
    audience[last.slot] = next.generation;
    AtlasCalls_Send(&calls, second, ATLAS_CALL_RETREAT, 60, audience);
    assert(!AtlasCalls_Peek(&calls, first, last, ATLAS_CALL_STRIKE));
    assert(!AtlasCalls_Peek(&calls, first, next, ATLAS_CALL_STRIKE));
    assert(!AtlasCalls_Peek(&calls, last, first, ATLAS_CALL_ALARM));
    assert(!AtlasCalls_Peek(&calls, next, first, ATLAS_CALL_ALARM));
    assert(AtlasCalls_Receive(&calls, second, next, ATLAS_CALL_RETREAT) == 60);

    // Reuse as speaker first. A replacement cannot inherit queued calls,
    // and cancellation by the old handle cannot silence the replacement.
    AtlasCalls_Send(&calls, first, ATLAS_CALL_ALARM, 36, audience);
    next.generation++;
    AtlasCalls_Send(&calls, next, ATLAS_CALL_HELP, 96, audience);
    AtlasCalls_Cancel(&calls, last, ATLAS_CALL_HELP);
    assert(!AtlasCalls_Receive(&calls, first, next, ATLAS_CALL_ALARM));
    assert(AtlasCalls_Peek(&calls, next, first, ATLAS_CALL_HELP) == 96);
    audience[0] = 0;
    AtlasCalls_Send(&calls, next, ATLAS_CALL_HELP, 12, audience);
    assert(!AtlasCalls_Receive(&calls, next, first, ATLAS_CALL_HELP));
    assert(AtlasCalls_Receive(&calls, next, second, ATLAS_CALL_HELP) == 12);
    audience[0] = first.generation;
    AtlasCalls_Cancel(&calls,next,ATLAS_CALL_HELP);
    for (unsigned k=ATLAS_CALL_ALARM;k<=ATLAS_CALL_RETREAT;k++)
    {
        enum AtlasCallKind urgent=(enum AtlasCallKind)k;
        AtlasCalls_Send(&calls,next,urgent,36,audience);
        AtlasCalls_Send(&calls,next,ATLAS_CALL_FOOD,48,audience);
        assert(!AtlasCalls_Peek(&calls,next,first,ATLAS_CALL_FOOD));
        assert(AtlasCalls_Receive(&calls,next,first,urgent)==36);
        AtlasCalls_Cancel(&calls,next,urgent);
        AtlasCalls_Send(&calls,next,ATLAS_CALL_FOOD,48,audience);
        assert(AtlasCalls_Peek(&calls,next,first,ATLAS_CALL_FOOD)==48);
        AtlasCalls_Send(&calls,next,urgent,36,audience);
        assert(!AtlasCalls_Peek(&calls,next,first,ATLAS_CALL_FOOD));
        assert(AtlasCalls_Receive(&calls,next,first,urgent)==36);
        AtlasCalls_Cancel(&calls,next,urgent);
    }
    AtlasCalls_Send(&calls,next,ATLAS_CALL_FOOD,48,audience);
    assert(AtlasCalls_Receive(&calls,next,first,ATLAS_CALL_FOOD)==48);
    assert(!AtlasCalls_Receive(&calls,next,first,ATLAS_CALL_FOOD));
    for (unsigned t=0;t<48;t++) AtlasCalls_Tick(&calls);
    assert(!AtlasCalls_Receive(&calls,next,second,ATLAS_CALL_FOOD));
    // A rival warning can preempt food, never an active urgent call.
    // Repeated validated escape steps do not extend lifetime or rearm bits.
    AtlasCalls_Send(&calls,next,ATLAS_CALL_FOOD,48,audience);
    AtlasCalls_Send(&calls,next,ATLAS_CALL_RIVAL,36,audience);
    assert(!AtlasCalls_Peek(&calls,next,first,ATLAS_CALL_FOOD));
    assert(AtlasCalls_Receive(&calls,next,first,ATLAS_CALL_RIVAL)==36);
    AtlasCalls_Tick(&calls);
    AtlasCalls_Send(&calls,next,ATLAS_CALL_RIVAL,36,audience);
    assert(!AtlasCalls_Peek(&calls,next,first,ATLAS_CALL_RIVAL));
    assert(AtlasCalls_Peek(&calls,next,second,ATLAS_CALL_RIVAL)==35);
    AtlasCalls_Send(&calls,next,ATLAS_CALL_FOOD,48,audience);
    assert(!AtlasCalls_Peek(&calls,next,first,ATLAS_CALL_FOOD));
    AtlasCalls_Send(&calls,next,ATLAS_CALL_HELP,96,audience);
    AtlasCalls_Send(&calls,next,ATLAS_CALL_RIVAL,36,audience);
    assert(!AtlasCalls_Peek(&calls,next,first,ATLAS_CALL_RIVAL));
    assert(AtlasCalls_Receive(&calls,next,first,ATLAS_CALL_HELP)==96);
    AtlasCalls_Cancel(&calls,next,ATLAS_CALL_HELP);
    AtlasCalls_Send(&calls,next,ATLAS_CALL_RIVAL,36,audience);
    for(unsigned t=0;t<36;t++) AtlasCalls_Tick(&calls);
    assert(!AtlasCalls_Receive(&calls,next,second,ATLAS_CALL_RIVAL));
    // Rally is strictly less urgent than food, rival, and combat messages.
    // Its existing voice remains fixed even when its first recipient hears it.
    for (unsigned k=ATLAS_CALL_ALARM;k<=ATLAS_CALL_RIVAL;k++)
    {
        enum AtlasCallKind prior=(enum AtlasCallKind)k;
        AtlasCalls_Send(&calls,next,prior,48,audience);
        AtlasCalls_Send(&calls,next,ATLAS_CALL_RALLY,ATLAS_RALLY_TICKS,audience);
        assert(!AtlasCalls_Peek(&calls,next,first,ATLAS_CALL_RALLY));
        assert(AtlasCalls_Receive(&calls,next,first,prior)==48);
        AtlasCalls_Cancel(&calls,next,prior);

        AtlasCalls_Send(&calls,next,ATLAS_CALL_RALLY,ATLAS_RALLY_TICKS,audience);
        assert(AtlasCalls_Peek(&calls,next,first,ATLAS_CALL_RALLY)==ATLAS_RALLY_TICKS);
        AtlasCalls_Send(&calls,next,prior,48,audience);
        assert(!AtlasCalls_Peek(&calls,next,first,ATLAS_CALL_RALLY));
        assert(AtlasCalls_Receive(&calls,next,first,prior)==48);
        AtlasCalls_Cancel(&calls,next,prior);
    }
    AtlasCalls_Send(&calls,next,ATLAS_CALL_RALLY,ATLAS_RALLY_TICKS,audience);
    assert(AtlasCalls_Receive(&calls,next,first,ATLAS_CALL_RALLY)==ATLAS_RALLY_TICKS);
    AtlasCalls_Tick(&calls);
    AtlasCalls_Send(&calls,next,ATLAS_CALL_RALLY,ATLAS_RALLY_TICKS,audience);
    assert(!AtlasCalls_Peek(&calls,next,first,ATLAS_CALL_RALLY));
    assert(AtlasCalls_Peek(&calls,next,second,ATLAS_CALL_RALLY)==ATLAS_RALLY_TICKS-1);
    for(unsigned t=1;t<ATLAS_RALLY_TICKS;t++) AtlasCalls_Tick(&calls);
    assert(!AtlasCalls_Peek(&calls,next,second,ATLAS_CALL_RALLY));
    AtlasCalls_Send(&calls,next,ATLAS_CALL_RALLY,ATLAS_RALLY_TICKS,audience);
    // Replacement listener generations cannot inherit the previous cue.
    struct AtlasActorHandle replacement=second; replacement.generation++;
    assert(!AtlasCalls_Receive(&calls,next,replacement,ATLAS_CALL_RALLY));
    AtlasCalls_Send(&calls,replacement,ATLAS_CALL_HELP,48,audience);
    assert(!AtlasCalls_Receive(&calls,next,second,ATLAS_CALL_RALLY));
    assert(!AtlasCalls_Receive(&calls,next,replacement,ATLAS_CALL_RALLY));
    printf("Calls: %u slots, %zu bytes, generation turnover and one-shot delivery passed\n",
           (unsigned)N, sizeof(calls));
}
