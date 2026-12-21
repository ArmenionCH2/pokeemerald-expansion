#include "global.h"
#include "atlas_plan.h"
#include "atlas_climate.h"

static EWRAM_DATA struct {s32 latitude,belt,supply,recycling;u16 row;bool8 valid;} sRow={0};
static s32 Latitude(u16 row)
{
    if(sRow.valid && sRow.row==row)return sRow.latitude;
    s32 distance=(s32)row*2-(ATLAS_PLAN_HEIGHT-1);
    if (distance<0) distance=-distance;
    s32 latitude=distance*90/(ATLAS_PLAN_HEIGHT-1);
    sRow.row=row;sRow.latitude=latitude;sRow.valid=TRUE;
    sRow.supply=230-latitude*140/90;
    sRow.belt=latitude<30?60-latitude*105/30
        :latitude<55?-45+(latitude-30)*65/25
        :20-(latitude-55)*50/35;
    // Broad wet-season convergence and temperate storm tracks. Cache
    // their latitude envelope independently of which generation is active.
    s32 tropical=latitude<14 ? 22+latitude : 36-3*(latitude-14);
    s32 temperate=latitude<49 ? 32-2*(49-latitude) : 32-2*(latitude-49);
    s32 strength=tropical>temperate ? tropical : temperate;
    sRow.recycling=strength>0 ? strength : 0;
    return latitude;
}
u8 AtlasClimate_Upwind(u16 row)
{
    s32 latitude=Latitude(row);
    // Trade winds and polar easterlies; mid-latitude westerlies.
    return latitude>=30 && latitude<60?1:0;
}
void AtlasClimate_Transport(u16 row,u8 height,u8 upstreamHeight,u8 upstreamVapor,
    bool8 dryRow,u8 *vapor,u8 *rain)
{
    AtlasClimate_TransportVersion(32,row,height,upstreamHeight,upstreamVapor,dryRow,vapor,rain);
}
void AtlasClimate_TransportVersion(u16 generation,u16 row,u8 height,u8 upstreamHeight,
    u8 upstreamVapor,bool8 dryRow,u8 *vapor,u8 *rain)
{
    s32 rise=(s32)height-upstreamHeight;
    Latitude(row);
    s32 supply,precipitation,belt;
    bool8 modern=generation>=33 && !dryRow && height>=ATLAS_PLAN_SEA;
    if (dryRow) upstreamVapor=12;
    if (height<ATLAS_PLAN_SEA) supply=sRow.supply;
    else
    {
        supply=(s32)upstreamVapor-4;
        // Wet vegetation returns moisture to the next downwind cell.
        // Loss remains at least two units, preserving inland drying.
        if (modern && upstreamVapor>128) supply+=sRow.recycling>>4;
        if (rise>0) supply-=rise/2; // windward condensation removes lee-side vapor
        if (supply<12 || dryRow) supply=12;
    }
    // Smooth circulation envelopes avoid abrupt horizontal biome stripes.
    // Equatorial ascent, subtropical subsidence, storm belt and polar dryness.
    belt=sRow.belt;
    precipitation=35+supply/2+belt*supply/230;
    if (height>=ATLAS_PLAN_SEA && rise>0) precipitation+=rise*upstreamVapor/230;
    if (modern && supply>96)
    {
        // Moisture-limited rainfall. Suppress the local bonus on the
        // descending lee of a range while retaining vapor for later cells.
        s32 strength=sRow.recycling;
        if (rise<0) strength+=rise/2;
        if (strength>0) precipitation+=((supply-96)*strength)>>7;
    }
    *vapor=supply;
    *rain=precipitation<0?0:precipitation>255?255:precipitation;
}
