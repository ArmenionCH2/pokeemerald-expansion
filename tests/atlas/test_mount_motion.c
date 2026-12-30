#include "global.h"
#include "atlas_mount_motion.h"
#include <assert.h>
#include <stdio.h>

static const struct AtlasTransportBody sRider={14,4,3,450};
static const unsigned sReady=ATLAS_TRANSPORT_READ_VALID|ATLAS_TRANSPORT_READ_DRY
    |ATLAS_TRANSPORT_READ_FLOOR_KNOWN|ATLAS_TRANSPORT_READ_CORRIDOR_KNOWN;

static struct AtlasTransportProfile Profile(unsigned traction)
{
    return (struct AtlasTransportProfile){.heightDm=14,.widthDm=7,.lengthDm=16,
        .massHg=712,.carryHg=850,.abilities=ATLAS_TRANSPORT_GROUND,
        .carryModes=ATLAS_TRANSPORT_GROUND,.traction=traction,.groundPace=2};
}

static void Blocked(struct AtlasTransportResult r,s8 grade,u16 reason)
{
    assert(r.state==ATLAS_TRANSPORT_BLOCKED && !r.pace && !grade);
    assert(r.reaction==ATLAS_TRANSPORT_REACTION_STOP && (r.reasons&reason));
}

static unsigned Policy(void)
{
    unsigned cases=0;
    // Every possible native readout flag combination, signed grade,
    // corridor width and traction from low to sure-footed. Independent
    // expected admission uses the defined gate semantics, not art IDs.
    for (unsigned flags=0;flags<4096;flags++)
    for (int incline=-2;incline<=2;incline++)
    for (unsigned width=0;width<5;width++)
    for (unsigned traction=0;traction<4;traction++)
    {
        struct AtlasTransportProfile p=Profile(traction);
        struct AtlasTransportReadout read={.flags=flags,.grade=incline,.corridorWidth=width};
        bool8 gradeKnown=!!(flags&ATLAS_TRANSPORT_READ_GRADE_KNOWN);
        bool8 levelKnown=!!(flags&ATLAS_TRANSPORT_READ_LEVEL_MODEL);
        bool8 hazard=!!(flags&(ATLAS_TRANSPORT_READ_BLOCKED|ATLAS_TRANSPORT_READ_CAVE
                       |ATLAS_TRANSPORT_READ_SWIM|ATLAS_TRANSPORT_READ_FORD|ATLAS_TRANSPORT_READ_ICE));
        unsigned magnitude=incline<0?-incline:incline;
        bool8 allowed=(flags&sReady)==sReady && !hazard && (gradeKnown||levelKnown)
                      && (gradeKnown||!incline) && magnitude<=1 && magnitude<=traction
                      && width>=1 && width<=3;
        s8 receipt=99;
        struct AtlasTransportResult r=AtlasMount_GroundPolicy(&sRider,&p,&read,&receipt);
        assert(allowed==(r.state!=ATLAS_TRANSPORT_BLOCKED));
        assert(receipt==(allowed?incline:0));
        assert((!!r.pace)==allowed);
        if (allowed)
        {
            bool8 marginal=incline && magnitude==traction;
            // A 7dm body in a 10dm lane and 450hg rider on an 850hg
            // capacity are below their respective 75% strain thresholds.
            assert(r.state==(marginal?ATLAS_TRANSPORT_IMPRACTICAL:ATLAS_TRANSPORT_COMFORTABLE));
            assert(r.reasons==(marginal?ATLAS_TRANSPORT_REASON_INCLINE_MARGIN:0));
            assert(r.pace==(marginal?1:2));
            assert(r.reaction==(marginal?ATLAS_TRANSPORT_REACTION_STRAIN:ATLAS_TRANSPORT_REACTION_READY));
        }
        else assert(r.reaction==ATLAS_TRANSPORT_REACTION_STOP);
        r=AtlasMount_GroundPolicy(&sRider,&p,&read,NULL);
        assert((r.state!=ATLAS_TRANSPORT_BLOCKED)==(allowed&&!incline));
        cases+=2;
    }
    struct AtlasTransportProfile p=Profile(3);
    struct AtlasTransportReadout read={.flags=sReady|ATLAS_TRANSPORT_READ_GRADE_KNOWN,.grade=1,.corridorWidth=1};
    s8 receipt=99;
    p.widthDm=11;
    struct AtlasTransportResult r=AtlasMount_GroundPolicy(&sRider,&p,&read,&receipt);
    Blocked(r,receipt,ATLAS_TRANSPORT_REASON_CLEARANCE);
    read.corridorWidth=2;
    r=AtlasMount_GroundPolicy(&sRider,&p,&read,&receipt);
    assert(r.state!=ATLAS_TRANSPORT_BLOCKED && receipt==1);
    p.carryHg=449;
    r=AtlasMount_GroundPolicy(&sRider,&p,&read,&receipt);
    Blocked(r,receipt,ATLAS_TRANSPORT_REASON_OVERLOAD);
    p.carryHg=0;p.carryModes=0;
    r=AtlasMount_GroundPolicy(&sRider,&p,&read,&receipt);
    Blocked(r,receipt,ATLAS_TRANSPORT_REASON_CAPABILITY);
    r=AtlasMount_GroundPolicy(&sRider,&p,NULL,&receipt);
    Blocked(r,receipt,ATLAS_TRANSPORT_REASON_UNVERIFIED);
    return cases+5;
}

static struct AtlasTransportProfile WaterProfile(unsigned width,unsigned draft)
{
    return (struct AtlasTransportProfile){.heightDm=14,.widthDm=width,.lengthDm=16,
        .massHg=407,.carryHg=1100,.abilities=ATLAS_TRANSPORT_WATER,
        .carryModes=ATLAS_TRANSPORT_WATER,.waterPace=3,.minWaterDepthM=draft};
}

static unsigned WaterPolicy(void)
{
    unsigned cases=0;
    const unsigned ready=ATLAS_TRANSPORT_READ_VALID|ATLAS_TRANSPORT_READ_SWIM
        |ATLAS_TRANSPORT_READ_DEPTH_KNOWN|ATLAS_TRANSPORT_READ_WATER_EDGE_KNOWN;
    const unsigned hazardous=ATLAS_TRANSPORT_READ_DRY|ATLAS_TRANSPORT_READ_FORD
        |ATLAS_TRANSPORT_READ_ICE|ATLAS_TRANSPORT_READ_CAVE;
    struct AtlasTransportProfile p=WaterProfile(8,1);
    // Native ordinary wet readouts can have the raw walk-collision bit.
    // Requiring SWIM, depth and the cardinal stencil is independent of
    // all gaps/malformed water flags; neither DRY nor a ford is admissible.
    for (unsigned flags=0;flags<8192;flags++)
    {
        struct AtlasTransportReadout r={.flags=flags,.sourceDepthMeters=4,.depthMeters=4,
            .leftDepthMeters=4,.rightDepthMeters=4};
        struct AtlasTransportResult result=AtlasMount_WaterPolicy(&sRider,&p,&r);
        bool8 allowed=(flags&ready)==ready && !(flags&hazardous);
        assert((result.state!=ATLAS_TRANSPORT_BLOCKED)==allowed);
        assert(!!result.pace==allowed);
        if(allowed)
            assert(result.state==ATLAS_TRANSPORT_COMFORTABLE && !result.reasons && result.pace==3);
        else
            assert(result.reaction==ATLAS_TRANSPORT_REACTION_STOP);
        cases++;
    }
    const unsigned widths[]={8,15,22};
    // Independent cartesian oracle: minimum depth at both centers;
    // lateral slots count only when their full left/right lane has draft.
    for (unsigned width=0;width<3;width++)
    for (unsigned draft=1;draft<=3;draft++)
    for (unsigned src=0;src<=4;src++)
    for (unsigned dest=0;dest<=4;dest++)
    for (unsigned left=0;left<=4;left++)
    for (unsigned right=0;right<=4;right++)
    for (unsigned raw=0;raw<2;raw++)
    {
        p=WaterProfile(widths[width],draft);
        struct AtlasTransportReadout r={.flags=ready|(raw?ATLAS_TRANSPORT_READ_BLOCKED:0),
            .sourceDepthMeters=src,.depthMeters=dest,.leftDepthMeters=left,.rightDepthMeters=right};
        struct AtlasTransportResult result=AtlasMount_WaterPolicy(&sRider,&p,&r);
        unsigned low=src<dest?src:dest;
        unsigned span=10*(1+(left>=draft)+(right>=draft));
        unsigned reasons=!low?ATLAS_TRANSPORT_REASON_UNVERIFIED:0;
        if(low)
        {
            reasons|=low<draft?ATLAS_TRANSPORT_REASON_DEPTH:
                low<=draft+1?ATLAS_TRANSPORT_REASON_DEPTH_MARGIN:0;
            reasons|=widths[width]>span?ATLAS_TRANSPORT_REASON_CLEARANCE:
                widths[width]>span*3/4?ATLAS_TRANSPORT_REASON_SPACE_MARGIN:0;
        }
        bool8 blocked=!low || low<draft || widths[width]>span;
        assert(result.reasons==reasons);
        assert(result.state==(blocked?ATLAS_TRANSPORT_BLOCKED:
            reasons?ATLAS_TRANSPORT_IMPRACTICAL:ATLAS_TRANSPORT_COMFORTABLE));
        assert(result.pace==(blocked?0:reasons?2:3));
        assert(result.reaction==(blocked?ATLAS_TRANSPORT_REACTION_STOP:
            reasons?ATLAS_TRANSPORT_REACTION_STRAIN:ATLAS_TRANSPORT_REACTION_READY));
        cases++;
    }
    struct AtlasTransportReadout r={.flags=ready,.sourceDepthMeters=4,.depthMeters=4,
        .leftDepthMeters=4,.rightDepthMeters=4};
    p=WaterProfile(8,1);
    p.carryHg=449;
    Blocked(AtlasMount_WaterPolicy(&sRider,&p,&r),0,ATLAS_TRANSPORT_REASON_OVERLOAD);
    p.carryModes=0;p.carryHg=0;
    Blocked(AtlasMount_WaterPolicy(&sRider,&p,&r),0,ATLAS_TRANSPORT_REASON_CAPABILITY);
    Blocked(AtlasMount_WaterPolicy(&sRider,&p,NULL),0,ATLAS_TRANSPORT_REASON_UNVERIFIED);
    Blocked(AtlasMount_WaterPolicy(&sRider,NULL,&r),0,ATLAS_TRANSPORT_REASON_INVALID);
    return cases+4;
}

static unsigned DivePolicy(void)
{
    unsigned cases=0;
    const unsigned ready=ATLAS_TRANSPORT_READ_VALID|ATLAS_TRANSPORT_READ_SWIM
        |ATLAS_TRANSPORT_READ_DEPTH_KNOWN|ATLAS_TRANSPORT_READ_DIVE_EDGE_KNOWN;
    const unsigned hazard=ATLAS_TRANSPORT_READ_DRY|ATLAS_TRANSPORT_READ_FORD
        |ATLAS_TRANSPORT_READ_ICE|ATLAS_TRANSPORT_READ_CAVE;
    struct AtlasTransportProfile p=WaterProfile(8,1);
    p.maxDiveDepthM=12;
    for (unsigned flags=0;flags<16384;flags++)
    {
        struct AtlasTransportReadout r={.flags=flags,.sourceDepthMeters=4,.depthMeters=4,
            .leftDepthMeters=4,.leftMaxDepthMeters=5,.rightDepthMeters=4,.rightMaxDepthMeters=5};
        struct AtlasTransportResult result=AtlasMount_DivePolicy(&sRider,&p,&r);
        assert((result.state!=ATLAS_TRANSPORT_BLOCKED)==((flags&ready)==ready && !(flags&hazard)));
        cases++;
    }
    const unsigned widths[]={8,15,22}, caps[]={12,80,60};
    const unsigned depths[]={0,1,2,3,6,12,13,60,61,80,81,65535};
    for(unsigned i=0;i<3;i++)
    for(unsigned a=0;a<(sizeof(depths)/sizeof(depths[0]));a++)
    for(unsigned b=0;b<(sizeof(depths)/sizeof(depths[0]));b++)
    for(unsigned c=0;c<(sizeof(depths)/sizeof(depths[0]));c++)
    for(unsigned d=c;d<(sizeof(depths)/sizeof(depths[0]));d++)
    {
        unsigned src=depths[a],dst=depths[b],sideLow=depths[c],sideHigh=depths[d];
        p=WaterProfile(widths[i],i?2:1);
        p.maxDiveDepthM=caps[i];
        struct AtlasTransportReadout r={.flags=ready|ATLAS_TRANSPORT_READ_BLOCKED,
            .sourceDepthMeters=src,.depthMeters=dst,.leftDepthMeters=sideLow,
            .leftMaxDepthMeters=sideHigh,.rightDepthMeters=sideLow,.rightMaxDepthMeters=sideHigh};
        unsigned span=10*(1+2*(sideLow>=ATLAS_DIVE_MIN_METERS && sideHigh<=caps[i]));
        bool8 allowed=src>=ATLAS_DIVE_MIN_METERS && dst>=ATLAS_DIVE_MIN_METERS
            && src<=caps[i] && dst<=caps[i] && (!!sideLow==!!sideHigh) && widths[i]<=span;
        struct AtlasTransportResult result=AtlasMount_DivePolicy(&sRider,&p,&r);
        assert((result.state!=ATLAS_TRANSPORT_BLOCKED)==allowed);
        assert(!!result.pace==allowed);
        cases++;
    }
    struct AtlasTransportReadout r={.flags=ready,.sourceDepthMeters=4,.depthMeters=4,
        .leftDepthMeters=4,.leftMaxDepthMeters=4,.rightDepthMeters=4,.rightMaxDepthMeters=4};
    p=WaterProfile(8,1);
    Blocked(AtlasMount_DivePolicy(&sRider,&p,&r),0,ATLAS_TRANSPORT_REASON_CAPABILITY);
    p.maxDiveDepthM=12;
    p.carryHg=449;
    Blocked(AtlasMount_DivePolicy(&sRider,&p,&r),0,ATLAS_TRANSPORT_REASON_OVERLOAD);
    p.carryHg=1100;
    Blocked(AtlasMount_WaterPolicy(&sRider,&p,&r),0,ATLAS_TRANSPORT_REASON_UNVERIFIED);
    r.leftMaxDepthMeters=3;
    Blocked(AtlasMount_DivePolicy(&sRider,&p,&r),0,ATLAS_TRANSPORT_REASON_UNVERIFIED);
    return cases+4;
}

static struct AtlasTransportProfile SkyProfile(unsigned width,unsigned payload)
{
    return (struct AtlasTransportProfile){.heightDm=17,.widthDm=width,.lengthDm=18,
        .massHg=410,.carryHg=payload,.abilities=ATLAS_TRANSPORT_SKY,
        .carryModes=payload?ATLAS_TRANSPORT_SKY:0,.skyPace=3};
}

static unsigned SkyPolicy(void)
{
    unsigned cases=0;
    const unsigned valid=ATLAS_TRANSPORT_READ_VALID,air=ATLAS_TRANSPORT_READ_AIR_EDGE_KNOWN;
    const unsigned pad=ATLAS_TRANSPORT_READ_SKY_PAD_KNOWN,dry=ATLAS_TRANSPORT_READ_DRY;
    const unsigned walkBlocked=ATLAS_TRANSPORT_READ_BLOCKED;
    struct AtlasTransportProfile p=SkyProfile(14,1100);
    // Every possible 16-bit receipt flag composition; cross-layer and
    // inconsistent dry/pad/air evidence cannot authorize a bypass.
    for(unsigned flags=0;flags<65536;flags++)
    for(unsigned ground=0;ground<2;ground++)
    {
        struct AtlasTransportReadout read={.flags=flags,.corridorWidth=3,
            .skyPadWidth=(flags&pad)?2:0};
        struct AtlasTransportResult r=AtlasMount_SkyPolicy(&sRider,&p,&read,ground);
        bool8 expected=(flags&(valid|air))==(valid|air)
            && !(flags&~(valid|air|pad|dry|walkBlocked))
            && (flags&(dry|walkBlocked))!=(dry|walkBlocked)
            && (!(flags&pad)||(flags&dry))
            && (!ground||(flags&pad));
        assert((r.state!=ATLAS_TRANSPORT_BLOCKED)==expected);
        assert(!!r.pace==expected);
        cases++;
    }
    // Independent air and touchdown corridors: two side cells occupied
    // on the surface must not reduce flying width, and airborne width
    // must not authorize a landing on a one-tile pad.
    const unsigned sizes[]={3,7,14,22,31},payloads[]={0,449,450,500,1100};
    for(unsigned a=0;a<5;a++)for(unsigned b=0;b<5;b++)
    for(unsigned sky=0;sky<5;sky++)for(unsigned ground=0;ground<5;ground++)
    for(unsigned usePad=0;usePad<2;usePad++)
    {
        p=SkyProfile(sizes[a],payloads[b]);
        struct AtlasTransportReadout read={.flags=valid|air|(ground?(dry|pad):walkBlocked),
            .corridorWidth=sky,.skyPadWidth=ground};
        struct AtlasTransportResult r=AtlasMount_SkyPolicy(&sRider,&p,&read,usePad);
        unsigned span=10*(usePad?ground:sky);
        unsigned width=sizes[a]>sRider.widthDm?sizes[a]:sRider.widthDm;
        bool8 expected=sky>=1 && sky<=3 && ground<=sky && (!usePad||ground)
            && payloads[b]>=sRider.massHg && width<=span;
        assert((r.state!=ATLAS_TRANSPORT_BLOCKED)==expected);
        assert(!!r.pace==expected);
        if(expected)
        {
            unsigned reasons=(width>3*span/4?ATLAS_TRANSPORT_REASON_SPACE_MARGIN:0)
                |(sRider.massHg>3*payloads[b]/4?ATLAS_TRANSPORT_REASON_LOAD_MARGIN:0);
            assert(r.reasons==reasons && r.pace==(reasons?2:3));
            assert(r.state==(reasons?ATLAS_TRANSPORT_IMPRACTICAL:ATLAS_TRANSPORT_COMFORTABLE));
        }
        cases++;
    }
    struct AtlasTransportReadout read={.flags=valid|air|walkBlocked,.corridorWidth=3};
    p=SkyProfile(14,1100);
    Blocked(AtlasMount_SkyPolicy(&sRider,&p,&read,TRUE),0,ATLAS_TRANSPORT_REASON_BLOCKED_TERRAIN);
    Blocked(AtlasMount_SkyPolicy(&sRider,&p,NULL,FALSE),0,ATLAS_TRANSPORT_REASON_UNVERIFIED);
    Blocked(AtlasMount_SkyPolicy(&sRider,NULL,&read,FALSE),0,ATLAS_TRANSPORT_REASON_INVALID);
    assert(AtlasMount_SkyPolicy(&sRider,&p,&read,FALSE).pace==3);
    return cases+4;
}

static unsigned Motion(void)
{
    const s8 rise[]={0,0,1,1,0,-1,-2,-3,-4,-4,-4,-3,-2,-1,-1,0,0};
    const s8 fall[]={0,0,-1,-1,-1,0,0,1,2,3,3,2,1,0,-1,0,0};
    unsigned cases=0;
    // Native action fields may belong to a different action at touchdown
    // or cancellation. In particular stale negative offsets cannot leak
    // into a later ordinary stride or be accidentally applied twice.
    for (unsigned action=0;action<256;action++)
    for (int step=-1;step<=3;step++)
    for (int grade=-2;grade<=2;grade++)
    for (int pixels=-1;pixels<=17;pixels++)
    {
        bool8 valid=action>=MOVEMENT_ACTION_WALK_SLOW_STAIRS_DOWN
                    && action<=MOVEMENT_ACTION_WALK_SLOW_STAIRS_RIGHT
                    && step==1 && pixels>=0 && pixels<16;
        s8 expected=valid?(grade==1?rise[pixels]:grade==-1?fall[pixels]:0):0;
        assert(AtlasMount_ClimbOffset(action,step,grade,pixels)==expected);
        cases++;
    }
    for (unsigned action=MOVEMENT_ACTION_WALK_SLOW_STAIRS_DOWN;
         action<=MOVEMENT_ACTION_WALK_SLOW_STAIRS_RIGHT;action++)
    for (int grade=-1;grade<=1;grade+=2)
    {
        unsigned pixels=0, ticks=0;
        s16 rider=-12;
        while (pixels<16)
        {
            unsigned before=pixels;
            if (grade<0 || AtlasClimb_Advance(ticks))pixels++;
            ticks++;
            // Apply native additive progression followed by the mount's
            // absolute projection. It must preserve the same native Y2
            // plus the rider seat height, even through paused ascent ticks.
            rider+=AtlasClimb_Offset(grade,pixels)-AtlasClimb_Offset(grade,before);
            s8 carrier=AtlasMount_ClimbOffset(action,pixels==16?2:1,grade,pixels);
            assert(rider==carrier-12);
            rider=carrier-12;
            // Unexpected carrier retirement releases only the seat height;
            // native cancellation can then undo the still-present offset.
            assert(carrier-AtlasClimb_Offset(grade,pixels)==0);
            cases++;
            assert(ticks<=27);
        }
        assert(ticks==(grade>0?27:16) && rider==-12);
    }
    return cases;
}

static unsigned LandingPresentation(void)
{
    const s8 expected[]={0,1,2,3,4,4,4,3,2,1,0,0};
    unsigned count=0;
    // Surface semantic water takes precedence over the raw walk block bit;
    // dry solid versus ordinary dry floor has distinct presentation.
    for(unsigned entry=0;entry<=0xFFFF;entry++)
    for(unsigned media=0;media<4;media++)
    {
        s16 p=AtlasMount_LandingStart(entry,media);
        assert(p==(media?12:(entry&0xC00)?-12:0));
        count++;
    }
    for(int sign=-1;sign<=1;sign+=2)
    for(unsigned cancel=0;cancel<=12;cancel++)
    {
        s16 p=12*sign;
        for(unsigned age=0;age<12;age++)
        {
            s8 off=AtlasMount_LandingOffset(&p,age!=cancel);
            assert(off==(age<cancel?expected[age]*sign:0));
            assert(p==(age<cancel?(11-(int)age)*sign:0));
            // Projection retains a 12-pixel rider/carrier spacing and
            // remains above the native floor even at the lowest dip.
            assert(-16+off<=-12&&-16+off>=-20);
            count++;
        }
        assert(!AtlasMount_LandingOffset(&p,TRUE)&&!p);
    }
    // Invalid/stale values cannot carry any displacement into a new stride.
    for(int p=-32768;p<=32767;p++)
    if(p<-12||p>12)
    {
        s16 phase=p;
        assert(!AtlasMount_LandingOffset(&phase,TRUE)&&!phase);
        count++;
    }
    return count;
}

static unsigned BankPresentation(void)
{
    const s8 expected[]={0,-1,-2,-3,-3,-3,-3,-3,-2,-1,0,0};
    unsigned cases=0;
    for(unsigned d=1;d<=4;d++)
    {
        s16 phase=0,latch=0;
        // A held direction can be polled every update indefinitely, yet
        // there is exactly one signed countdown and no below-floor lift.
        unsigned started=0;
        for(unsigned tick=0;tick<64;tick++)
        {
            AtlasMount_BankRefusalStart(&phase,&latch,d);
            if(phase==-12)started++;
            assert(AtlasMount_BankRefusalOffset(&phase,&latch,TRUE,TRUE)==(tick<12?expected[tick]:0));
            assert(latch==(s16)d);cases++;
        }
        assert(started==1&&!phase);
        assert(!AtlasMount_BankRefusalOffset(&phase,&latch,FALSE,TRUE)&&!latch);
        AtlasMount_BankRefusalStart(&phase,&latch,d);
        assert(phase==-12&&latch==(s16)d);
        // Release, then repress during the pulse: no restart.
        AtlasMount_BankRefusalOffset(&phase,&latch,FALSE,TRUE);
        assert(!latch&&phase==-11);
        AtlasMount_BankRefusalStart(&phase,&latch,d);
        assert(phase==-11&&latch==(s16)d);
        for(unsigned age=0;age<11;age++)
        {
            s16 p=phase,l=latch;
            assert(!AtlasMount_BankRefusalOffset(&p,&l,TRUE,FALSE)&&!p&&!l);
            assert(AtlasMount_BankRefusalOffset(&phase,&latch,TRUE,TRUE)==expected[age+1]);
            cases++;
        }
        assert(!phase&&latch==(s16)d);
    }
    for(unsigned d=0;d<=255;d++)
        if(d<1||d>4)
        {
            s16 phase=0,latch=0;
            AtlasMount_BankRefusalStart(&phase,&latch,d);
            assert(!phase&&!latch);cases++;
        }
    return cases;
}

int main(void)
{
    unsigned policy=Policy(), motion=Motion(), water=WaterPolicy(), dive=DivePolicy(), sky=SkyPolicy();
    printf("mount motion: %u checked terrain/traction/boarding gates; %u native stair offset/action/cadence checks\n",policy,motion);
    printf("surface mount motion: %u verified water-edge/depth/draft/corridor checks\n",water);
    printf("submerged mount motion: %u independently checked depth and lane envelope cases\n",dive);
    printf("sky mount motion: %u verified air/pad/capability/width cases\n",sky);
    printf("sky refused landing presentation: %u checked terrain classes, phase bounds and cancellation cases\n",LandingPresentation());
    printf("ground bank refusal: %u held/repress/motion/cancellation checks\n",BankPresentation());
    return 0;
}
