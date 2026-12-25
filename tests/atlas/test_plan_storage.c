/* Fingerprint every supported generation, including the lake forest. */
#include "global.h"
#include "atlas_world.h"
#include "atlas_plan.h"
#include "../../src/atlas_plan.c"
#include <stdio.h>
#include <assert.h>
/* Recorded from the untouched b044cd8e planner. */
static const u32 expected[][3] = {
    {0xc6dfe0fcu, 0x7edbecbau, 0x1f52a49cu}, /* g3 seed 42 */
    {0x54b123f8u, 0xfff3d5ceu, 0xc0ec2f34u}, /* g3 seed 3833228140 */
    {0xc6d0b901u, 0xd45fcaf7u, 0x2c39e2f5u}, /* g4 seed 42 */
    {0xce31ca65u, 0xce59d924u, 0x491728afu}, /* g4 seed 3833228140 */
    {0xd3322001u, 0x1e4d6b50u, 0xbf5106a9u}, /* g5 seed 42 */
    {0xc73ab74eu, 0x08904de1u, 0x044906cbu}, /* g5 seed 3833228140 */
    {0x47904782u, 0xd837549cu, 0x3d1bbd32u}, /* g6 seed 42 */
    {0x05740f69u, 0xbe07b41eu, 0x03f84fe6u}, /* g6 seed 3833228140 */
    {0x47904782u, 0xd837549cu, 0x3d1bbd32u}, /* g7 seed 42 */
    {0x05740f69u, 0xbe07b41eu, 0x03f84fe6u}, /* g7 seed 3833228140 */
    {0xec6ab40au, 0xec7d07a7u, 0xbff04fe1u}, /* g8 seed 42 */
    {0xb3164dcau, 0xd98fe6ecu, 0x8976d295u}, /* g8 seed 3833228140 */
    {0xec6ab40au, 0xec7d07a7u, 0xbff04fe1u}, /* g9 seed 42 */
    {0xb3164dcau, 0xd98fe6ecu, 0x8976d295u}, /* g9 seed 3833228140 */
    {0xd4f16327u, 0xd6fecbbeu, 0x1c9d2846u}, /* g10 seed 42 */
    {0xb23b9da1u, 0x678ccdf2u, 0x45886915u}, /* g10 seed 3833228140 */
    {0x355a5a61u, 0x8fb4bfa8u, 0x1c9d2846u}, /* g11 seed 42 */
    {0x791b0d50u, 0xc8f32680u, 0x45886915u}, /* g11 seed 3833228140 */
    {0xed3a57b2u, 0x5d06daf1u, 0xf4493938u}, /* g12 seed 42 */
    {0xfc7314e3u, 0x3cf9d8abu, 0x01f2f97bu}, /* g12 seed 3833228140 */
    {0xed3a57b2u, 0x5d06daf1u, 0xf4493938u}, /* g13 seed 42 */
    {0xfc7314e3u, 0x3cf9d8abu, 0x01f2f97bu}, /* g13 seed 3833228140 */
    {0xed3a57b2u, 0x5d06daf1u, 0xf4493938u}, /* g14 seed 42 */
    {0xfc7314e3u, 0x3cf9d8abu, 0x01f2f97bu}, /* g14 seed 3833228140 */
    {0xed3a57b2u, 0x5d06daf1u, 0xf4493938u}, /* g15 seed 42 */
    {0xfc7314e3u, 0x3cf9d8abu, 0x01f2f97bu}, /* g15 seed 3833228140 */
    {0xed3a57b2u, 0x5d06daf1u, 0xf4493938u}, /* g16 seed 42 */
    {0xfc7314e3u, 0x3cf9d8abu, 0x01f2f97bu}, /* g16 seed 3833228140 */
    {0xed3a57b2u, 0x5d06daf1u, 0xf4493938u}, /* g17 seed 42 */
    {0xfc7314e3u, 0x3cf9d8abu, 0x01f2f97bu}, /* g17 seed 3833228140 */
    {0xed3a57b2u, 0x5d06daf1u, 0xf4493938u}, /* g18 seed 42 */
    {0xfc7314e3u, 0x3cf9d8abu, 0x01f2f97bu}, /* g18 seed 3833228140 */
    {0xed3a57b2u, 0x5d06daf1u, 0xf4493938u}, /* g19 seed 42 */
    {0xfc7314e3u, 0x3cf9d8abu, 0x01f2f97bu}, /* g19 seed 3833228140 */
    {0xed3a57b2u, 0x5d06daf1u, 0xf4493938u}, /* g20 seed 42 */
    {0xfc7314e3u, 0x3cf9d8abu, 0x01f2f97bu}, /* g20 seed 3833228140 */
    {0xed3a57b2u, 0x5d06daf1u, 0xf4493938u}, /* g21 seed 42 */
    {0xfc7314e3u, 0x3cf9d8abu, 0x01f2f97bu}, /* g21 seed 3833228140 */
    {0xed3a57b2u, 0x5d06daf1u, 0xf4493938u}, /* g22 seed 42 */
    {0xfc7314e3u, 0x3cf9d8abu, 0x01f2f97bu}, /* g22 seed 3833228140 */
    {0xed3a57b2u, 0x5d06daf1u, 0xf4493938u}, /* g23 seed 42 */
    {0xfc7314e3u, 0x3cf9d8abu, 0x01f2f97bu}, /* g23 seed 3833228140 */
    {0xed3a57b2u, 0x5d06daf1u, 0xf4493938u}, /* g24 seed 42 */
    {0xfc7314e3u, 0x3cf9d8abu, 0x01f2f97bu}, /* g24 seed 3833228140 */
    {0xed3a57b2u, 0x5d06daf1u, 0xf4493938u}, /* g25 seed 42 */
    {0xfc7314e3u, 0x3cf9d8abu, 0x01f2f97bu}, /* g25 seed 3833228140 */
    {0xed3a57b2u, 0x5d06daf1u, 0xf4493938u}, /* g26 seed 42 */
    {0xfc7314e3u, 0x3cf9d8abu, 0x01f2f97bu}, /* g26 seed 3833228140 */
    {0xed3a57b2u, 0x5d06daf1u, 0xf4493938u}, /* g27 seed 42 */
    {0xfc7314e3u, 0x3cf9d8abu, 0x01f2f97bu}, /* g27 seed 3833228140 */
    {0xed3a57b2u, 0x5d06daf1u, 0xf4493938u}, /* g28 seed 42 */
    {0xfc7314e3u, 0x3cf9d8abu, 0x01f2f97bu}, /* g28 seed 3833228140 */
    {0xed3a57b2u, 0x5d06daf1u, 0xf4493938u}, /* g29 seed 42 */
    {0xfc7314e3u, 0x3cf9d8abu, 0x01f2f97bu}, /* g29 seed 3833228140 */
    {0xed3a57b2u, 0x5d06daf1u, 0xf4493938u}, /* g30 seed 42 */
    {0xfc7314e3u, 0x3cf9d8abu, 0x01f2f97bu}, /* g30 seed 3833228140 */
    {0xed3a57b2u, 0x5d06daf1u, 0xf4493938u}, /* g31 seed 42 */
    {0xfc7314e3u, 0x3cf9d8abu, 0x01f2f97bu}, /* g31 seed 3833228140 */
    {0xed3a57b2u, 0x5d06daf1u, 0xf4493938u}, /* g32 seed 42 */
    {0xfc7314e3u, 0x3cf9d8abu, 0x01f2f97bu}, /* g32 seed 3833228140 */
    {0x64ea2206u, 0x9ec8ab7cu, 0x7c1c0295u}, /* g33 seed 42 */
    {0xf9b88878u, 0xc522e71eu, 0x64bd7899u}, /* g33 seed 3833228140 */
    {0x64ea2206u, 0x9ec8ab7cu, 0x7c1c0295u}, /* g34 seed 42 */
    {0xf9b88878u, 0xc522e71eu, 0x64bd7899u}, /* g34 seed 3833228140 */
    {0x64ea2206u, 0x9ec8ab7cu, 0x7c1c0295u}, /* g35 retains g34 macro planner */
    {0xf9b88878u, 0xc522e71eu, 0x64bd7899u}, /* g35 seed 3833228140 */
    {0x64ea2206u, 0x9ec8ab7cu, 0x7c1c0295u}, /* g36 retains g35 macro planner */
    {0xf9b88878u, 0xc522e71eu, 0x64bd7899u}, /* g36 seed 3833228140 */
    {0x64ea2206u, 0x9ec8ab7cu, 0x7c1c0295u}, /* g37 retains g36 macro planner */
    {0xf9b88878u, 0xc522e71eu, 0x64bd7899u}, /* g37 seed 3833228140 */
    {0x64ea2206u, 0x9ec8ab7cu, 0x7c1c0295u}, /* g38 retains g37 macro planner */
    {0xf9b88878u, 0xc522e71eu, 0x64bd7899u}, /* g38 seed 3833228140 */
    {0x64ea2206u, 0x9ec8ab7cu, 0x7c1c0295u}, /* g39 retains g38 macro planner */
    {0xf9b88878u, 0xc522e71eu, 0x64bd7899u}, /* g39 seed 3833228140 */
    {0x64ea2206u, 0x9ec8ab7cu, 0x7c1c0295u}, /* g40 retains g39 macro planner */
    {0xf9b88878u, 0xc522e71eu, 0x64bd7899u}, /* g40 seed 3833228140 */
    {0x64ea2206u, 0x9ec8ab7cu, 0x7c1c0295u}, /* g41 retains g40 macro planner */
    {0xf9b88878u, 0xc522e71eu, 0x64bd7899u}, /* g41 seed 3833228140 */
    {0x64ea2206u, 0x9ec8ab7cu, 0x7c1c0295u}, /* g42 retains g41 macro planner */
    {0xf9b88878u, 0xc522e71eu, 0x64bd7899u}, /* g42 seed 3833228140 */
    {0x64ea2206u, 0x9ec8ab7cu, 0x7c1c0295u}, /* g43 retains macro planner */
    {0xf9b88878u, 0xc522e71eu, 0x64bd7899u}, /* g43 seed 3833228140 */
    {0x64ea2206u, 0x9ec8ab7cu, 0x7c1c0295u}, /* g44 retains macro planner */
    {0xf9b88878u, 0xc522e71eu, 0x64bd7899u}, /* g44 seed 3833228140 */
    {0x64ea2206u, 0x9ec8ab7cu, 0x7c1c0295u}, /* g45 retains macro planner */
    {0xf9b88878u, 0xc522e71eu, 0x64bd7899u}, /* g45 seed 3833228140 */
    {0x64ea2206u, 0x9ec8ab7cu, 0x7c1c0295u}, /* g46 retains macro planner */
    {0xf9b88878u, 0xc522e71eu, 0x64bd7899u}, /* g46 seed 3833228140 */
    {0x64ea2206u, 0x9ec8ab7cu, 0x7c1c0295u}, /* g47 retains macro planner */
    {0xf9b88878u, 0xc522e71eu, 0x64bd7899u}, /* g47 seed 3833228140 */
    {0x64ea2206u, 0x9ec8ab7cu, 0x7c1c0295u}, /* g48 retains macro planner */
    {0xf9b88878u, 0xc522e71eu, 0x64bd7899u}, /* g48 seed 3833228140 */
    {0x64ea2206u, 0x9ec8ab7cu, 0x7c1c0295u}, /* g49 retains macro planner */
    {0xf9b88878u, 0xc522e71eu, 0x64bd7899u}, /* g49 seed 3833228140 */
    {0x64ea2206u, 0x9ec8ab7cu, 0x7c1c0295u}, /* g50 retains macro planner */
    {0xf9b88878u, 0xc522e71eu, 0x64bd7899u}, /* g50 seed 3833228140 */
    {0x64ea2206u, 0x9ec8ab7cu, 0x7c1c0295u}, /* g51 retains macro planner */
    {0xf9b88878u, 0xc522e71eu, 0x64bd7899u}, /* g51 seed 3833228140 */
    {0x64ea2206u, 0x9ec8ab7cu, 0x7c1c0295u}, /* g52 retains macro planner */
    {0xf9b88878u, 0xc522e71eu, 0x64bd7899u}, /* g52 seed 3833228140 */
    {0x64ea2206u, 0x9ec8ab7cu, 0x7c1c0295u}, /* g53 retains macro planner */
    {0xf9b88878u, 0xc522e71eu, 0x64bd7899u}, /* g53 seed 3833228140 */
    {0x64ea2206u, 0x9ec8ab7cu, 0x7c1c0295u}, /* g54 retains macro planner */
    {0xf9b88878u, 0xc522e71eu, 0x64bd7899u}, /* g54 seed 3833228140 */
};
int main(void)
{
    const u32 seeds[] = {42, 3833228140u};
    for (u16 generation=ATLAS_GENERATION_LEGACY; generation<=54; generation++)
    for (unsigned s=0;s<2;s++)
    {
        assert(AtlasWorld_SetGeneration(generation));
        assert(AtlasPlan_Begin(seeds[s]));
        while (!AtlasPlan_Step(256)) {}
        u32 lakeHash=2166136261u;
        for (u16 node=0;node<ATLAS_PLAN_COUNT;node++)
        {
            lakeHash=(lakeHash ^ LakeRoot(node))*16777619u;
            assert(gAtlasPlan[node].parent<ATLAS_PLAN_COUNT);
        }
        const u32 *reference=expected[(generation-ATLAS_GENERATION_LEGACY)*2+s];
        assert(gAtlasPlanStats.checksum==reference[0]);
        assert(gAtlasPlanStats.habitatChecksum==reference[1]);
        assert(lakeHash==reference[2]);
        printf("%u %u %08x %08x %08x\n",generation,seeds[s],gAtlasPlanStats.checksum,gAtlasPlanStats.habitatChecksum,lakeHash);
    }
}
