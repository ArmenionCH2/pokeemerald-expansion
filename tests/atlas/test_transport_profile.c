#include "global.h"
#include "atlas_transport_profile.h"
#include "atlas_transport.h"
#include "constants/species.h"
#include <assert.h>
#include <stdio.h>

static struct AtlasTransportProfile Get(u16 species)
{
    struct AtlasTransportProfile p;
    assert(AtlasTransport_Profile(species, &p));
    assert(AtlasTransport_ProfileValid(&p));
    assert(p.maxDiveDepthM == (species == SPECIES_FLOATZEL ? 12 :
        species == SPECIES_LAPRAS ? 80 : species == SPECIES_MANTINE ? 60 : 0));
    return p;
}

static bool8 ZeroProfile(const struct AtlasTransportProfile *p)
{
    return !p->heightDm && !p->widthDm && !p->lengthDm && !p->massHg
        && !p->carryHg && !p->abilities && !p->carryModes && !p->traction
        && !p->groundPace && !p->waterPace && !p->skyPace && !p->minWaterDepthM && !p->maxDiveDepthM;
}

static void ExactProfiles(void)
{
    struct AtlasTransportProfile p = Get(SPECIES_SOBBLE);
    assert(p.heightDm==3 && p.massHg==40 && p.abilities==ATLAS_TRANSPORT_GROUND);
    assert(p.groundPace==ATLAS_TRANSPORT_PACE_BRISK && !p.carryModes && !p.carryHg);
    p = Get(SPECIES_CYCLIZAR);
    assert(p.heightDm == 16 && p.massHg == 630);
    assert(p.abilities == ATLAS_TRANSPORT_GROUND && p.carryModes == ATLAS_TRANSPORT_GROUND);
    assert(p.carryHg == 1100 && p.groundPace == ATLAS_TRANSPORT_PACE_FAST);
    p = Get(SPECIES_RHYHORN);
    assert(p.heightDm == 10 && p.massHg == 1150 && p.carryHg == 1000);
    p = Get(SPECIES_TAUROS);
    assert(p.heightDm == 14 && p.massHg == 884 && p.carryHg == 1200);
    p = Get(SPECIES_RAPIDASH);
    assert(p.heightDm == 17 && p.massHg == 950 && p.carryHg == 1200);
    p = Get(SPECIES_AGGRON);
    assert(p.heightDm == 21 && p.massHg == 3600);
    assert(p.abilities == ATLAS_TRANSPORT_GROUND && !p.carryModes && !p.carryHg);
    p = Get(SPECIES_MAGIKARP);
    assert(p.heightDm == 9 && p.massHg == 100);
    assert(p.abilities == (ATLAS_TRANSPORT_GROUND | ATLAS_TRANSPORT_WATER));
    assert(!p.carryModes && !p.carryHg && p.groundPace == ATLAS_TRANSPORT_PACE_WALK);
    p = Get(SPECIES_LAPRAS);
    assert(p.heightDm == 25 && p.massHg == 2200);
    assert(p.abilities == (ATLAS_TRANSPORT_GROUND | ATLAS_TRANSPORT_WATER));
    assert(p.carryModes == ATLAS_TRANSPORT_WATER && p.minWaterDepthM == 2);
    p = Get(SPECIES_FLOATZEL);
    assert(p.heightDm == 11 && p.massHg == 335 && p.carryModes == ATLAS_TRANSPORT_WATER);
    p = Get(SPECIES_BRAVIARY);
    assert(p.heightDm == 15 && p.massHg == 410 && p.carryModes == ATLAS_TRANSPORT_SKY);
    p = Get(SPECIES_YANMEGA);
    assert(p.heightDm == 19 && p.massHg == 515 && p.carryModes == ATLAS_TRANSPORT_SKY);
    p = Get(SPECIES_CORVIKNIGHT);
    assert(p.heightDm == 22 && p.massHg == 750 && p.carryModes == ATLAS_TRANSPORT_SKY);
    p = Get(SPECIES_SNEASLER);
    assert(p.heightDm == 13 && p.massHg == 430 && p.traction == 3 && !p.carryModes);
    p = Get(SPECIES_MUDSDALE);
    assert(p.heightDm == 25 && p.massHg == 9200 && p.carryHg == 1800);
    assert(!AtlasTransport_Profile(SPECIES_NONE, &p) && ZeroProfile(&p));
    assert(!AtlasTransport_Profile(SPECIES_CYCLIZAR, NULL));
    assert(!AtlasTransport_Profile(SPECIES_BULBASAUR, &p) && ZeroProfile(&p));
    assert(!AtlasTransport_Profile(65535u, &p) && ZeroProfile(&p));
}

static void OrganicCarry(void)
{
    const struct AtlasTransportBody rider = {.heightDm = 14, .widthDm = 4, .lengthDm = 3, .massHg = 450};
    struct AtlasTransportTerrain t = {
        .clearanceWidthDm = ATLAS_TRANSPORT_CLEARANCE_OPEN,
        .clearanceLengthDm = ATLAS_TRANSPORT_CLEARANCE_OPEN,
        .clearanceHeightDm = ATLAS_TRANSPORT_CLEARANCE_OPEN,
        .supportHg = ATLAS_TRANSPORT_SUPPORT_UNLIMITED,
        .flags = ATLAS_TRANSPORT_VERIFIED | ATLAS_TRANSPORT_DRY | ATLAS_TRANSPORT_GRADE_KNOWN
    };
    struct AtlasTransportProfile p = Get(SPECIES_CYCLIZAR);
    struct AtlasTransportResult r = AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_GROUND);
    assert(r.state == ATLAS_TRANSPORT_COMFORTABLE && r.pace == p.groundPace);
    p = Get(SPECIES_AGGRON);
    r = AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_GROUND);
    assert(r.state == ATLAS_TRANSPORT_BLOCKED && r.reasons & ATLAS_TRANSPORT_REASON_CAPABILITY);
    p.maxDiveDepthM = 2;
    assert(!AtlasTransport_ProfileValid(&p));
    p = Get(SPECIES_MAGIKARP);
    p.maxDiveDepthM = 12;
    assert(!AtlasTransport_ProfileValid(&p));
    p = Get(SPECIES_MAGIKARP);
    r = AtlasTransport_EvaluateSelf(&p,&t,ATLAS_TRANSPORT_GROUND);
    assert(r.state == ATLAS_TRANSPORT_COMFORTABLE && r.pace == ATLAS_TRANSPORT_PACE_WALK);
    r = AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_GROUND);
    assert(r.state == ATLAS_TRANSPORT_BLOCKED && r.reasons & ATLAS_TRANSPORT_REASON_CAPABILITY);
    p = Get(SPECIES_FLOATZEL);
    r = AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_GROUND);
    assert(r.state == ATLAS_TRANSPORT_BLOCKED && r.reasons & ATLAS_TRANSPORT_REASON_CAPABILITY);
    t.flags = ATLAS_TRANSPORT_VERIFIED | ATLAS_TRANSPORT_WATER_MEDIUM;
    t.depthMeters = 5;
    r = AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_WATER);
    assert(r.state == ATLAS_TRANSPORT_COMFORTABLE && r.pace == p.waterPace);
    p.maxDiveDepthM = 2;
    assert(!AtlasTransport_ProfileValid(&p));
    p = Get(SPECIES_MAGIKARP);
    p.maxDiveDepthM = 12;
    assert(!AtlasTransport_ProfileValid(&p));
    p = Get(SPECIES_MAGIKARP);
    r = AtlasTransport_EvaluateSelf(&p,&t,ATLAS_TRANSPORT_WATER);
    assert(r.state == ATLAS_TRANSPORT_COMFORTABLE && r.pace == p.waterPace);
    r = AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_WATER);
    assert(r.state == ATLAS_TRANSPORT_BLOCKED && r.reasons & ATLAS_TRANSPORT_REASON_CAPABILITY);

    p = Get(SPECIES_BRAVIARY);
    t.flags = ATLAS_TRANSPORT_VERIFIED | ATLAS_TRANSPORT_AIR;
    r = AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_SKY);
    assert(r.state == ATLAS_TRANSPORT_COMFORTABLE && r.pace == p.skyPace);
    t.flags = ATLAS_TRANSPORT_VERIFIED | ATLAS_TRANSPORT_DRY | ATLAS_TRANSPORT_GRADE_KNOWN;
    r = AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_GROUND);
    assert(r.state == ATLAS_TRANSPORT_BLOCKED && r.reasons & ATLAS_TRANSPORT_REASON_CAPABILITY);
}

/* A reviewed flying species is not automatically a passenger carrier.
 * For each of the three reviewed sky carriers, verify the exact profile
 * against independent body/clearance/load outcomes. The live adapter
 * must still verify actual airspace, consent and landing. */
static void SkyCarry(void)
{
    const u16 carriers[] = {SPECIES_BRAVIARY, SPECIES_YANMEGA, SPECIES_CORVIKNIGHT};
    const u16 capacities[] = {1100, 1000, 1100};
    const u16 widths[] = {14, 12, 15}, lengths[] = {18, 21, 24};
    for (unsigned i=0; i<3; i++)
    {
        struct AtlasTransportProfile p=Get(carriers[i]);
        struct AtlasTransportBody rider={.heightDm=14,.widthDm=4,.lengthDm=3,.massHg=450};
        struct AtlasTransportTerrain t={
            .clearanceWidthDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,
            .clearanceLengthDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,
            .clearanceHeightDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,
            .flags=ATLAS_TRANSPORT_VERIFIED|ATLAS_TRANSPORT_AIR};
        assert(p.abilities == (ATLAS_TRANSPORT_GROUND|ATLAS_TRANSPORT_SKY)
            && p.carryModes == ATLAS_TRANSPORT_SKY && p.skyPace == ATLAS_TRANSPORT_PACE_QUICK
            && p.carryHg == capacities[i] && p.widthDm == widths[i] && p.lengthDm == lengths[i]);
        struct AtlasTransportResult r=AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_SKY);
        assert(r.state==ATLAS_TRANSPORT_COMFORTABLE && r.pace==p.skyPace);
        rider.massHg=p.carryHg+1;
        r=AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_SKY);
        assert(r.state==ATLAS_TRANSPORT_BLOCKED && !r.pace && r.reasons&ATLAS_TRANSPORT_REASON_OVERLOAD);
        rider.massHg=p.carryHg;
        r=AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_SKY);
        assert(r.state==ATLAS_TRANSPORT_IMPRACTICAL && r.pace==p.skyPace-1 && r.reasons&ATLAS_TRANSPORT_REASON_LOAD_MARGIN);
        rider.massHg=450;
        t.clearanceWidthDm=p.widthDm-1;
        r=AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_SKY);
        assert(r.state==ATLAS_TRANSPORT_BLOCKED && !r.pace && r.reasons&ATLAS_TRANSPORT_REASON_CLEARANCE);
        t.clearanceWidthDm=ATLAS_TRANSPORT_CLEARANCE_OPEN;
        t.clearanceLengthDm=p.lengthDm-1;
        r=AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_SKY);
        assert(r.state==ATLAS_TRANSPORT_BLOCKED && !r.pace && r.reasons&ATLAS_TRANSPORT_REASON_CLEARANCE);
        t.clearanceLengthDm=ATLAS_TRANSPORT_CLEARANCE_OPEN;
        t.clearanceHeightDm=p.heightDm+rider.heightDm-1;
        r=AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_SKY);
        assert(r.state==ATLAS_TRANSPORT_BLOCKED && !r.pace && r.reasons&ATLAS_TRANSPORT_REASON_CLEARANCE);
        t.clearanceHeightDm=ATLAS_TRANSPORT_CLEARANCE_OPEN;
        t.flags=ATLAS_TRANSPORT_VERIFIED; // no verified air medium
        r=AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_SKY);
        assert(r.state==ATLAS_TRANSPORT_BLOCKED && !r.pace && r.reasons&ATLAS_TRANSPORT_REASON_DOMAIN);
    }
    const u16 selfOnly[]={SPECIES_PIDGEOT,SPECIES_STARAPTOR,SPECIES_SKARMORY,
        SPECIES_FLYGON,SPECIES_GLIGAR,SPECIES_GLISCOR};
    struct AtlasTransportBody rider={14,4,3,450};
    struct AtlasTransportTerrain t={
        .clearanceWidthDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,
        .clearanceLengthDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,
        .clearanceHeightDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,
        .flags=ATLAS_TRANSPORT_VERIFIED|ATLAS_TRANSPORT_AIR};
    for(unsigned i=0;i<sizeof(selfOnly)/sizeof(selfOnly[0]);i++)
    {
        struct AtlasTransportProfile p=Get(selfOnly[i]);
        assert(p.abilities&ATLAS_TRANSPORT_SKY);
        assert(!(p.carryModes&ATLAS_TRANSPORT_SKY) && !p.carryHg);
        struct AtlasTransportResult r=AtlasTransport_EvaluateSelf(&p,&t,ATLAS_TRANSPORT_SKY);
        assert(r.state==ATLAS_TRANSPORT_COMFORTABLE && r.pace==p.skyPace);
        r=AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_SKY);
        assert(r.state==ATLAS_TRANSPORT_BLOCKED && !r.pace && r.reasons&ATLAS_TRANSPORT_REASON_CAPABILITY);
    }
}

/* The move is separate from physical passenger carrying. The reviewed
 * spatial policy requires source authorization and a verified known
 * destination. A successful spatial result has no stride pace. */
static void SpatialCarry(void)
{
    struct AtlasTransportProfile p=Get(SPECIES_XATU);
    assert(p.heightDm==15 && p.massHg==150 && p.widthDm==6 && p.lengthDm==10);
    assert(p.abilities==ATLAS_TRANSPORT_SPATIAL && p.carryModes==ATLAS_TRANSPORT_SPATIAL && p.carryHg==850);
    assert(!p.skyPace && !p.waterPace && !p.groundPace);
    struct AtlasTransportBody rider={14,4,3,450};
    struct AtlasTransportTerrain t={
        .clearanceWidthDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,
        .clearanceLengthDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,
        .clearanceHeightDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,
        .supportHg=ATLAS_TRANSPORT_SUPPORT_UNLIMITED,
        .flags=ATLAS_TRANSPORT_VERIFIED|ATLAS_TRANSPORT_DRY|ATLAS_TRANSPORT_KNOWN_DESTINATION};
    struct AtlasTransportResult r=AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_SPATIAL);
    assert(r.state==ATLAS_TRANSPORT_COMFORTABLE && !r.pace);
    const unsigned flags=t.flags;
    t.flags=flags&~ATLAS_TRANSPORT_KNOWN_DESTINATION;
    r=AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_SPATIAL);
    assert(r.state==ATLAS_TRANSPORT_BLOCKED && !r.pace && r.reasons&ATLAS_TRANSPORT_REASON_DESTINATION);
    t.flags=flags&~ATLAS_TRANSPORT_DRY;
    r=AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_SPATIAL);
    assert(r.state==ATLAS_TRANSPORT_BLOCKED && !r.pace && r.reasons&ATLAS_TRANSPORT_REASON_DOMAIN);
    t.flags=flags|ATLAS_TRANSPORT_TERRAIN_BLOCKED;
    r=AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_SPATIAL);
    assert(r.state==ATLAS_TRANSPORT_BLOCKED && !r.pace && r.reasons&ATLAS_TRANSPORT_REASON_BLOCKED_TERRAIN);
    t.flags=flags&~ATLAS_TRANSPORT_VERIFIED;
    r=AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_SPATIAL);
    assert(r.state==ATLAS_TRANSPORT_BLOCKED && !r.pace && r.reasons&ATLAS_TRANSPORT_REASON_UNVERIFIED);
    t.flags=flags;
    rider.massHg=p.carryHg+1;
    r=AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_SPATIAL);
    assert(r.state==ATLAS_TRANSPORT_BLOCKED && !r.pace && r.reasons&ATLAS_TRANSPORT_REASON_OVERLOAD);
    rider.massHg=p.carryHg;
    r=AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_SPATIAL);
    assert(r.state==ATLAS_TRANSPORT_IMPRACTICAL && !r.pace && r.reasons&ATLAS_TRANSPORT_REASON_LOAD_MARGIN);
    rider.massHg=450;
    t.supportHg=p.massHg+rider.massHg-1;
    r=AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_SPATIAL);
    assert(r.state==ATLAS_TRANSPORT_BLOCKED && !r.pace && r.reasons&ATLAS_TRANSPORT_REASON_SUPPORT);
    t.supportHg=ATLAS_TRANSPORT_SUPPORT_UNLIMITED;
    const u16 selfOnly[]={SPECIES_NATU,SPECIES_CLAYDOL};
    for(unsigned i=0;i<sizeof(selfOnly)/sizeof(selfOnly[0]);i++)
    {
        p=Get(selfOnly[i]);
        assert(p.abilities==ATLAS_TRANSPORT_SPATIAL && !p.carryModes && !p.carryHg);
        r=AtlasTransport_EvaluateSelf(&p,&t,ATLAS_TRANSPORT_SPATIAL);
        assert(r.state==ATLAS_TRANSPORT_COMFORTABLE && !r.pace);
        r=AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_SPATIAL);
        assert(r.state==ATLAS_TRANSPORT_BLOCKED && !r.pace && r.reasons&ATLAS_TRANSPORT_REASON_CAPABILITY);
    }
    p=Get(SPECIES_CYCLIZAR);
    r=AtlasTransport_Evaluate(&rider,&p,&t,ATLAS_TRANSPORT_SPATIAL);
    assert(r.state==ATLAS_TRANSPORT_BLOCKED && !r.pace && r.reasons&ATLAS_TRANSPORT_REASON_CAPABILITY);
}

int main(void)
{
    unsigned count = 0, ground = 0, water = 0, sky = 0, spatial = 0, spatialSelf = 0, noncarrier = 0, dive = 0;
    ExactProfiles();
    OrganicCarry();
    SkyCarry();
    SpatialCarry();
    for (u32 id = 0; id <= 65535; id++)
    {
        struct AtlasTransportProfile p = {0};
        p.massHg = 65535;
        if (!AtlasTransport_Profile(id, &p))
        {
            assert(ZeroProfile(&p));
            continue;
        }
        assert(AtlasTransport_ProfileValid(&p) && id < NUM_SPECIES);
        assert(!!(p.abilities & ATLAS_TRANSPORT_SPATIAL) == (id==SPECIES_XATU || id==SPECIES_NATU || id==SPECIES_CLAYDOL));
        assert(!!(p.carryModes & ATLAS_TRANSPORT_SPATIAL) == (id==SPECIES_XATU));
        count++;
        ground += !!(p.carryModes & ATLAS_TRANSPORT_GROUND);
        water += !!(p.carryModes & ATLAS_TRANSPORT_WATER);
        sky += !!(p.carryModes & ATLAS_TRANSPORT_SKY);
        spatial += !!(p.carryModes & ATLAS_TRANSPORT_SPATIAL);
        spatialSelf += !!(p.abilities & ATLAS_TRANSPORT_SPATIAL);
        noncarrier += !p.carryModes;
        dive += !!p.maxDiveDepthM;
        assert(p.maxDiveDepthM == (id == SPECIES_FLOATZEL ? 12 : id == SPECIES_LAPRAS ? 80 : id == SPECIES_MANTINE ? 60 : 0));
    }
    assert(count == 48 && ground == 11 && water == 3 && sky == 3 && spatial == 1 && spatialSelf == 3 && noncarrier == 30 && dive == 3);
    printf("PASS transport profile: %u reviewed active species, %u ground/%u water/%u sky/%u spatial passenger estimates, %u noncarriers; 65536 lookup IDs checked\n",count,ground,water,sky,spatial,noncarrier);
    return 0;
}
