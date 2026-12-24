#include "global.h"
#include "atlas_transport.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>

static const unsigned sAbilities[] = {
    ATLAS_TRANSPORT_GROUND, ATLAS_TRANSPORT_WATER, ATLAS_TRANSPORT_SKY, ATLAS_TRANSPORT_SPATIAL
};

static struct AtlasTransportProfile Model(unsigned abilities, unsigned modes)
{
    return (struct AtlasTransportProfile){
        .heightDm=16,.widthDm=10,.lengthDm=22,.massHg=2000,
        .carryHg=modes?800:0,.abilities=abilities,.carryModes=modes,
        .traction=abilities&ATLAS_TRANSPORT_GROUND?2:0,
        .groundPace=abilities&ATLAS_TRANSPORT_GROUND?3:0,
        .waterPace=abilities&ATLAS_TRANSPORT_WATER?2:0,
        .skyPace=abilities&ATLAS_TRANSPORT_SKY?4:0,
        .minWaterDepthM=abilities&ATLAS_TRANSPORT_WATER?3:0,
    };
}
static struct AtlasTransportTerrain Open(unsigned ability)
{
    unsigned flags=ATLAS_TRANSPORT_VERIFIED;
    if(ability==ATLAS_TRANSPORT_GROUND)flags|=ATLAS_TRANSPORT_DRY|ATLAS_TRANSPORT_GRADE_KNOWN;
    if(ability==ATLAS_TRANSPORT_WATER)flags|=ATLAS_TRANSPORT_WATER_MEDIUM;
    if(ability==ATLAS_TRANSPORT_SKY)flags|=ATLAS_TRANSPORT_AIR;
    if(ability==ATLAS_TRANSPORT_SPATIAL)flags|=ATLAS_TRANSPORT_DRY|ATLAS_TRANSPORT_KNOWN_DESTINATION;
    return (struct AtlasTransportTerrain){
        .clearanceWidthDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,
        .clearanceLengthDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,
        .clearanceHeightDm=ATLAS_TRANSPORT_CLEARANCE_OPEN,
        .depthMeters=100,.supportHg=ATLAS_TRANSPORT_SUPPORT_UNLIMITED,.flags=flags,
    };
}
static const struct AtlasTransportBody sRider={.heightDm=14,.widthDm=4,.lengthDm=3,.massHg=450};

static void Expect(struct AtlasTransportResult got, unsigned state, unsigned reasons, unsigned pace)
{
    assert(got.state==state);
    assert(got.reasons==reasons);
    assert(got.pace==pace);
    unsigned reaction=state==ATLAS_TRANSPORT_BLOCKED?ATLAS_TRANSPORT_REACTION_STOP:
        state==ATLAS_TRANSPORT_IMPRACTICAL?ATLAS_TRANSPORT_REACTION_STRAIN:ATLAS_TRANSPORT_REACTION_READY;
    assert(got.reaction==reaction);
}

static void Profiles(void)
{
    unsigned valid=0;
    for(unsigned abilities=0;abilities<16;abilities++)
    for(unsigned modes=0;modes<16;modes++)
    {
        struct AtlasTransportProfile p=Model(abilities,modes);
        bool8 expected=!(modes&~abilities);
        assert(AtlasTransport_ProfileValid(&p)==expected);
        valid+=expected;
        for(unsigned i=0;i<sizeof(sAbilities)/sizeof(sAbilities[0]);i++)
        {
            unsigned a=sAbilities[i];
            struct AtlasTransportTerrain t=Open(a);
            struct AtlasTransportResult mounted=AtlasTransport_Evaluate(&sRider,&p,&t,a);
            struct AtlasTransportResult self=AtlasTransport_EvaluateSelf(&p,&t,a);
            unsigned pace=a==ATLAS_TRANSPORT_GROUND?3:a==ATLAS_TRANSPORT_WATER?2:a==ATLAS_TRANSPORT_SKY?4:0;
            if(!expected)
            {
                Expect(mounted,ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_INVALID,0);
                Expect(self,ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_INVALID,0);
            }
            else if(!(abilities&a))
            {
                assert(mounted.state==ATLAS_TRANSPORT_BLOCKED && (mounted.reasons&ATLAS_TRANSPORT_REASON_CAPABILITY));
                Expect(self,ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_CAPABILITY,0);
            }
            else
            {
                Expect(self,ATLAS_TRANSPORT_COMFORTABLE,0,pace);
                if(modes&a)Expect(mounted,ATLAS_TRANSPORT_COMFORTABLE,0,pace);
                else assert(mounted.state==ATLAS_TRANSPORT_BLOCKED && (mounted.reasons&ATLAS_TRANSPORT_REASON_CAPABILITY));
            }
        }
    }
    assert(valid==81); // 3 choices per mode: absent, self, self+carry.
    struct AtlasTransportProfile p=Model(15,15);
    assert(!AtlasTransport_ProfileValid(NULL));
    assert(!AtlasTransport_ProfileValid(&(struct AtlasTransportProfile){0}));
#define INVALID_FIELD(field, value) do {struct AtlasTransportProfile q=p;q.field=value;assert(!AtlasTransport_ProfileValid(&q));} while(0)
    INVALID_FIELD(heightDm,0);INVALID_FIELD(widthDm,0);INVALID_FIELD(lengthDm,0);INVALID_FIELD(massHg,0);
    INVALID_FIELD(abilities,16);INVALID_FIELD(carryModes,16);INVALID_FIELD(carryHg,0);
    INVALID_FIELD(traction,9);INVALID_FIELD(groundPace,6);INVALID_FIELD(waterPace,255);INVALID_FIELD(skyPace,0);
    INVALID_FIELD(minWaterDepthM,0);INVALID_FIELD(carryModes,0);
    INVALID_FIELD(groundPace,0);INVALID_FIELD(waterPace,0);
#undef INVALID_FIELD
    // Self-only records may have meaningful dimensions/abilities and zero
    // carrying capacity. This is how a small but mobile Pokémon behaves.
    p=Model(ATLAS_TRANSPORT_GROUND|ATLAS_TRANSPORT_WATER,0);p.groundPace=1;p.waterPace=3;
    assert(AtlasTransport_ProfileValid(&p));
    struct AtlasTransportTerrain t=Open(ATLAS_TRANSPORT_GROUND);
    Expect(AtlasTransport_EvaluateSelf(&p,&t,ATLAS_TRANSPORT_GROUND),ATLAS_TRANSPORT_COMFORTABLE,0,1);
    struct AtlasTransportResult r=AtlasTransport_Evaluate(&sRider,&p,&t,ATLAS_TRANSPORT_GROUND);
    assert(r.state==ATLAS_TRANSPORT_BLOCKED && r.reasons==(ATLAS_TRANSPORT_REASON_CAPABILITY|ATLAS_TRANSPORT_REASON_OVERLOAD));
    printf("PASS 256 profile capability combinations, %u valid; self mobility does not confer carrying permission\n",valid);
}

static void Boundaries(void)
{
    struct AtlasTransportProfile p=Model(15,15);
    struct AtlasTransportBody rider=sRider;
    struct AtlasTransportTerrain t=Open(ATLAS_TRANSPORT_GROUND);
    unsigned g=ATLAS_TRANSPORT_GROUND,w=ATLAS_TRANSPORT_WATER,s=ATLAS_TRANSPORT_SKY,sp=ATLAS_TRANSPORT_SPATIAL;

    // 75% load comfort boundary, then progressive strain and hard limit.
    rider.massHg=600;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_COMFORTABLE,0,3);
    rider.massHg=601;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_IMPRACTICAL,ATLAS_TRANSPORT_REASON_LOAD_MARGIN,2);
    rider.massHg=800;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_IMPRACTICAL,ATLAS_TRANSPORT_REASON_LOAD_MARGIN,2);
    rider.massHg=801;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_OVERLOAD,0);
    rider.massHg=601;
    for(unsigned pace=1;pace<=5;pace++)
    {
        p.groundPace=pace;
        Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_IMPRACTICAL,
            ATLAS_TRANSPORT_REASON_LOAD_MARGIN,pace>1?pace-1:1);
    }
    p.groundPace=3;rider=sRider;
    t.supportHg=2450;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_IMPRACTICAL,ATLAS_TRANSPORT_REASON_SUPPORT_MARGIN,2);
    t.supportHg--;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_SUPPORT,0);
    t.supportHg=3267;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_COMFORTABLE,0,3);
    t.supportHg=3266;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_IMPRACTICAL,ATLAS_TRANSPORT_REASON_SUPPORT_MARGIN,2);
    t=Open(g);t.clearanceHeightDm=40;
    // Rider+carrier height is 30dm; exact 75% margin comfortable.
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_COMFORTABLE,0,3);
    t.clearanceHeightDm=39;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_IMPRACTICAL,ATLAS_TRANSPORT_REASON_SPACE_MARGIN,2);
    t.clearanceHeightDm=30;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_IMPRACTICAL,ATLAS_TRANSPORT_REASON_SPACE_MARGIN,2);
    t.clearanceHeightDm=29;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_CLEARANCE,0);
    t=Open(g);t.clearanceWidthDm=9;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_CLEARANCE,0);
    t=Open(g);t.clearanceLengthDm=21;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_CLEARANCE,0);
    t=Open(g);rider.widthDm=12;t.clearanceWidthDm=11;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_CLEARANCE,0);
    rider=sRider;
    t=Open(g);t.grade=2;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_IMPRACTICAL,ATLAS_TRANSPORT_REASON_INCLINE_MARGIN,2);
    t.grade=-2;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_IMPRACTICAL,ATLAS_TRANSPORT_REASON_INCLINE_MARGIN,2);
    t.grade=3;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_INCLINE,0);
    t=Open(g);t.flags &= ~ATLAS_TRANSPORT_GRADE_KNOWN;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_UNVERIFIED,0);
    t=Open(w);t.depthMeters=2;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,w),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_DEPTH,0);
    t.depthMeters=3;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,w),ATLAS_TRANSPORT_IMPRACTICAL,ATLAS_TRANSPORT_REASON_DEPTH_MARGIN,1);
    t.depthMeters=4;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,w),ATLAS_TRANSPORT_IMPRACTICAL,ATLAS_TRANSPORT_REASON_DEPTH_MARGIN,1);
    t.depthMeters=5;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,w),ATLAS_TRANSPORT_COMFORTABLE,0,2);
    p.minWaterDepthM=255;t.depthMeters=256;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,w),ATLAS_TRANSPORT_IMPRACTICAL,ATLAS_TRANSPORT_REASON_DEPTH_MARGIN,1);
    t.depthMeters=257;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,w),ATLAS_TRANSPORT_COMFORTABLE,0,2);
    p.minWaterDepthM=3;
    t=Open(s);t.flags &= ~ATLAS_TRANSPORT_AIR;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,s),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_DOMAIN,0);
    t=Open(sp);t.flags &= ~ATLAS_TRANSPORT_KNOWN_DESTINATION;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,sp),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_DESTINATION,0);
    t=Open(sp);t.supportHg=0;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,sp),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_SUPPORT,0);
    t=Open(sp);t.flags &= ~ATLAS_TRANSPORT_DRY;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,sp),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_DOMAIN,0);
    t=Open(g);t.flags |= ATLAS_TRANSPORT_TERRAIN_BLOCKED;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_BLOCKED_TERRAIN,0);
    t.flags &= ~ATLAS_TRANSPORT_VERIFIED;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_UNVERIFIED,0);
    t=Open(g);t.clearanceHeightDm=0;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_CLEARANCE,0);
    // Unknown/invalid request, data or mode cannot produce usable pace.
    t=Open(g);
    Expect(AtlasTransport_Evaluate(NULL,&p,&t,g),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_INVALID,0);
    Expect(AtlasTransport_Evaluate(&rider,NULL,&t,g),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_INVALID,0);
    Expect(AtlasTransport_Evaluate(&rider,&p,NULL,g),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_INVALID,0);
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,0),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_INVALID,0);
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g|w),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_INVALID,0);
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,UINT_MAX),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_INVALID,0);
    rider.massHg=0;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_INVALID,0);
    rider=sRider;t.flags|=128;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_INVALID,0);
    // Extreme u16 body sum >65535 and max u32 support are well-defined.
    p.heightDm=p.widthDm=p.lengthDm=p.massHg=p.carryHg=65535;
    rider.heightDm=rider.widthDm=rider.lengthDm=rider.massHg=65535;
    t=Open(g);t.supportHg=UINT_MAX-1u;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_IMPRACTICAL,ATLAS_TRANSPORT_REASON_LOAD_MARGIN,2);
    t.clearanceHeightDm=65534;
    Expect(AtlasTransport_Evaluate(&rider,&p,&t,g),ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_LOAD_MARGIN|ATLAS_TRANSPORT_REASON_CLEARANCE,0);
    printf("PASS exact mass/load/clearance/support/incline/depth/medium/known destination boundaries and wide arithmetic\n");
}

static void Gradients(void)
{
    unsigned n=0;
    struct AtlasTransportTerrain t=Open(ATLAS_TRANSPORT_GROUND);
    struct AtlasTransportProfile p=Model(ATLAS_TRANSPORT_GROUND,ATLAS_TRANSPORT_GROUND);
    for(unsigned tr=0;tr<=8;tr++)
    for(int grade=-128;grade<=127;grade++)
    for(unsigned known=0;known<2;known++)
    {
        p.traction=tr;t.grade=grade;t.flags=ATLAS_TRANSPORT_VERIFIED|ATLAS_TRANSPORT_DRY|(known?ATLAS_TRANSPORT_GRADE_KNOWN:0);
        struct AtlasTransportResult r=AtlasTransport_Evaluate(&sRider,&p,&t,ATLAS_TRANSPORT_GROUND);
        unsigned a=grade<0?-grade:grade;
        if(!known)Expect(r,ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_UNVERIFIED,0);
        else if(a>8)Expect(r,ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_INVALID,0);
        else if(a>tr)Expect(r,ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_INCLINE,0);
        else if(a && a==tr)Expect(r,ATLAS_TRANSPORT_IMPRACTICAL,ATLAS_TRANSPORT_REASON_INCLINE_MARGIN,2);
        else Expect(r,ATLAS_TRANSPORT_COMFORTABLE,0,3);
        ++n;
    }
    assert(n==4608);
    printf("PASS all %u signed grade × traction × known combinations\n",n);
}

/* Independent reference uses 64-bit products and explicit envelope axes.
 * Exercise mixed valid data, including contradictory media, extremes,
 * margin composition and a varied set of self/carry modes. */
#define HARD_MASK (ATLAS_TRANSPORT_REASON_INVALID|ATLAS_TRANSPORT_REASON_UNVERIFIED|ATLAS_TRANSPORT_REASON_CAPABILITY|ATLAS_TRANSPORT_REASON_OVERLOAD|ATLAS_TRANSPORT_REASON_CLEARANCE|ATLAS_TRANSPORT_REASON_INCLINE|ATLAS_TRANSPORT_REASON_SUPPORT|ATLAS_TRANSPORT_REASON_DEPTH|ATLAS_TRANSPORT_REASON_DOMAIN|ATLAS_TRANSPORT_REASON_DESTINATION|ATLAS_TRANSPORT_REASON_BLOCKED_TERRAIN)
static u16 OracleAxis(u32 req,u32 capacity,u32 unlimited,u16 blocked,u16 margin)
{
    if(capacity==unlimited)return 0;
    if(req>capacity)return blocked;
    return (u64)req*4>(u64)capacity*3?margin:0;
}
static void Compare(const struct AtlasTransportProfile *p,const struct AtlasTransportTerrain *t,const struct AtlasTransportBody *body,unsigned ability,bool8 passenger)
{
    struct AtlasTransportResult actual=passenger?AtlasTransport_Evaluate(body,p,t,ability):AtlasTransport_EvaluateSelf(p,t,ability);
    if(!(t->flags&ATLAS_TRANSPORT_VERIFIED))
    {
        Expect(actual,ATLAS_TRANSPORT_BLOCKED,ATLAS_TRANSPORT_REASON_UNVERIFIED,0);
        return;
    }
    u16 reasons=0;
    int pace=0;
    if(t->flags&ATLAS_TRANSPORT_TERRAIN_BLOCKED)reasons|=ATLAS_TRANSPORT_REASON_BLOCKED_TERRAIN;
    if(!(p->abilities&ability) || (passenger && !(p->carryModes&ability))) reasons|=ATLAS_TRANSPORT_REASON_CAPABILITY;
    unsigned height=p->heightDm,width=p->widthDm,length=p->lengthDm,mass=p->massHg;
    if(passenger)
    {
        height+=body->heightDm;
        width=width>body->widthDm?width:body->widthDm;
        length=length>body->lengthDm?length:body->lengthDm;
        mass+=body->massHg;
        reasons|=OracleAxis(body->massHg,p->carryHg,65536,ATLAS_TRANSPORT_REASON_OVERLOAD,ATLAS_TRANSPORT_REASON_LOAD_MARGIN);
    }
    reasons|=OracleAxis(height,t->clearanceHeightDm,65535,ATLAS_TRANSPORT_REASON_CLEARANCE,ATLAS_TRANSPORT_REASON_SPACE_MARGIN);
    reasons|=OracleAxis(width,t->clearanceWidthDm,65535,ATLAS_TRANSPORT_REASON_CLEARANCE,ATLAS_TRANSPORT_REASON_SPACE_MARGIN);
    reasons|=OracleAxis(length,t->clearanceLengthDm,65535,ATLAS_TRANSPORT_REASON_CLEARANCE,ATLAS_TRANSPORT_REASON_SPACE_MARGIN);
    if(ability==ATLAS_TRANSPORT_GROUND || ability==ATLAS_TRANSPORT_SPATIAL)
    {
        reasons|=OracleAxis(mass,t->supportHg,UINT_MAX,ATLAS_TRANSPORT_REASON_SUPPORT,ATLAS_TRANSPORT_REASON_SUPPORT_MARGIN);
        if(!(t->flags&ATLAS_TRANSPORT_DRY))reasons|=ATLAS_TRANSPORT_REASON_DOMAIN;
        if(ability==ATLAS_TRANSPORT_SPATIAL)
        {
            if(!(t->flags&ATLAS_TRANSPORT_KNOWN_DESTINATION))reasons|=ATLAS_TRANSPORT_REASON_DESTINATION;
        }
        else
        {
            pace=p->groundPace;
            if(!(t->flags&ATLAS_TRANSPORT_GRADE_KNOWN))reasons|=ATLAS_TRANSPORT_REASON_UNVERIFIED;
            else if(t->grade>p->traction || t->grade<-(int)p->traction)reasons|=ATLAS_TRANSPORT_REASON_INCLINE;
            else if(p->traction && (t->grade==p->traction || t->grade==-(int)p->traction))
                reasons|=ATLAS_TRANSPORT_REASON_INCLINE_MARGIN;
        }
    }
    else if(ability==ATLAS_TRANSPORT_WATER)
    {
        pace=p->waterPace;
        if(!(t->flags&ATLAS_TRANSPORT_WATER_MEDIUM))reasons|=ATLAS_TRANSPORT_REASON_DOMAIN;
        if(t->depthMeters<p->minWaterDepthM)reasons|=ATLAS_TRANSPORT_REASON_DEPTH;
        else if(p->minWaterDepthM && t->depthMeters-p->minWaterDepthM<=1)reasons|=ATLAS_TRANSPORT_REASON_DEPTH_MARGIN;
    }
    else
    {
        assert(ability==ATLAS_TRANSPORT_SKY);pace=p->skyPace;
        if(!(t->flags&ATLAS_TRANSPORT_AIR))reasons|=ATLAS_TRANSPORT_REASON_DOMAIN;
    }
    if(reasons&HARD_MASK)Expect(actual,ATLAS_TRANSPORT_BLOCKED,reasons,0);
    else if(reasons)Expect(actual,ATLAS_TRANSPORT_IMPRACTICAL,reasons,pace>1?pace-1:pace);
    else Expect(actual,ATLAS_TRANSPORT_COMFORTABLE,0,pace);
}
static u32 sRand=0x37F8A123u;
static u32 RandomWord(void)
{
    // deterministic xorshift, no dependence on host libc random.
    u32 w=sRand;w^=w<<13;w^=w>>17;w^=w<<5;return sRand=w;
}
static unsigned SmallOrWide(void)
{
    unsigned r=RandomWord();
    return r&1?r%128:r%65536;
}
static void Property(void)
{
    unsigned trials=300000;
    unsigned states[3]={0};
    for(unsigned i=0;i<trials;i++)
    {
        unsigned a=1u<<(RandomWord()%4);
        unsigned abilities=RandomWord()%16, modes=(RandomWord()%16)&abilities;
        struct AtlasTransportProfile p=Model(abilities,modes);
        p.heightDm=1+RandomWord()%65535;p.widthDm=1+SmallOrWide()%65535;p.lengthDm=1+SmallOrWide()%65535;
        p.massHg=1+RandomWord()%65535;
        p.carryHg=modes?1+RandomWord()%65535:0;
        if(abilities&ATLAS_TRANSPORT_GROUND){p.traction=RandomWord()%9;p.groundPace=1+RandomWord()%5;}
        if(abilities&ATLAS_TRANSPORT_WATER){p.minWaterDepthM=1+RandomWord()%255;p.waterPace=1+RandomWord()%5;}
        if(abilities&ATLAS_TRANSPORT_SKY)p.skyPace=1+RandomWord()%5;
        struct AtlasTransportBody b={1+SmallOrWide()%65535,1+SmallOrWide()%65535,1+SmallOrWide()%65535,1+RandomWord()%65535};
        struct AtlasTransportTerrain t=Open(a);
        // Randomly impose finite geometry and support; preserve a useful
        // distribution of open valid cases instead of testing only errors.
        unsigned mask=RandomWord();
        if(mask&1)t.clearanceWidthDm=SmallOrWide();
        if(mask&2)t.clearanceLengthDm=SmallOrWide();
        if(mask&4)t.clearanceHeightDm=SmallOrWide();
        if(mask&8)t.supportHg=RandomWord();
        if(mask&16)t.flags=RandomWord()%128;
        t.depthMeters=RandomWord()%65536;t.grade=(int)(RandomWord()%17)-8;
        bool8 passenger=!!(mask&32);
        Compare(&p,&t,&b,a,passenger);
        struct AtlasTransportResult old=passenger?AtlasTransport_Evaluate(&b,&p,&t,a):AtlasTransport_EvaluateSelf(&p,&t,a);
        assert(old.state<3);++states[old.state];
        // Removing an obstacle/clearance cap/support cap cannot make an
        // otherwise unchanged physical request less feasible or slower.
        struct AtlasTransportTerrain wide=t;
        wide.clearanceWidthDm=wide.clearanceLengthDm=wide.clearanceHeightDm=ATLAS_TRANSPORT_CLEARANCE_OPEN;
        wide.supportHg=ATLAS_TRANSPORT_SUPPORT_UNLIMITED;
        struct AtlasTransportResult more=passenger?AtlasTransport_Evaluate(&b,&p,&wide,a):AtlasTransport_EvaluateSelf(&p,&wide,a);
        assert(more.state>=old.state && more.pace>=old.pace);
        // Increasing rider load cannot improve physical result. Use wide
        // u16 limit boundary with saturation and never wrap input.
        if(passenger)
        {
            struct AtlasTransportBody heavy=b;
            if(heavy.massHg<65535)heavy.massHg++;
            struct AtlasTransportResult less=AtlasTransport_Evaluate(&heavy,&p,&t,a);
            assert(less.state<=old.state && less.pace<=old.pace);
        }
    }
    assert(states[0] && states[1] && states[2]);
    printf("PASS %u independent 64-bit reference replays and monotonic properties (%u blocked, %u strain, %u comfortable)\n",trials,states[0],states[1],states[2]);
}
int main(void)
{
    Profiles();Boundaries();Gradients();Property();
    return 0;
}
