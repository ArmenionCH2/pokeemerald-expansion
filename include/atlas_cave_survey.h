#ifndef GUARD_ATLAS_CAVE_SURVEY_H
#define GUARD_ATLAS_CAVE_SURVEY_H
#include "atlas_discovery.h"

// One extra Manhattan ring beyond the ordinary passive cave radius2.
// Facing IDs are the native cardinal object directions 1..4.
struct AtlasCaveSurveyPoint {s8 dx,dy;};
struct AtlasCaveSurveyView
{
    struct AtlasCaveSurveyPoint points[3];
    u8 count;
    bool8 pending;
};

static inline struct AtlasCaveSurveyView AtlasCaveSurvey_Select(unsigned face,s32 screenX,s32 screenY,
    enum AtlasDiscoveryTile (*probe)(s32,s32,void *),void *context)
{
    struct AtlasCaveSurveyView out={0};
    if(face<1 || face>4 || !probe || screenX<16 || screenX>224 || screenY<24 || screenY>136)
        return out;
    static const s8 fx[5]={0,0,0,-1,1},fy[5]={0,1,-1,0,0};
    s32 forwardX=fx[face],forwardY=fy[face];
    for(unsigned i=0;i<3;i++)
    {
        s32 ahead=i?2:3,side=i==1?-1:i==2?1:0;
        s32 dx=forwardX*ahead-forwardY*side,dy=forwardY*ahead+forwardX*side;
        // A conservative margin accommodates the player's sprite anchor
        // versus the actual 16px tile centre; never scan off-screen rays.
        s32 px=screenX+dx*16,py=screenY+dy*16;
        if(px<16 || px>224 || py<24 || py>136)continue;
        enum AtlasDiscoverySight sight=AtlasDiscovery_CheckSight(dx,dy,TRUE,probe,context);
        if(sight==ATLAS_DISCOVERY_PENDING)out.pending=TRUE;
        if(sight==ATLAS_DISCOVERY_VISIBLE)
            out.points[out.count++]=(struct AtlasCaveSurveyPoint){dx,dy};
    }
    return out;
}

enum AtlasCaveSurveyResult
{
    ATLAS_CAVE_SURVEY_UNAVAILABLE, ATLAS_CAVE_SURVEY_BLOCKED, ATLAS_CAVE_SURVEY_KNOWN,
    ATLAS_CAVE_SURVEY_RECORDED, ATLAS_CAVE_SURVEY_REFUSED
};
// Explicit only, from the paused ordinary Field Study menu in a settled
// native cave. Uses actual loaded geometry, not a generated map query.
// Preview existing exact cave record without eviction; use the ordinary
// authoritative state merge once. Keep this cave-only declaration out of
// the ubiquitous save-layout header to avoid needless rebuilds.
struct AtlasSaveState;
struct AtlasDiscoveryChunk;
bool8 AtlasState_MarkCaveSurvey(struct AtlasSaveState *state,const struct AtlasDiscoveryChunk *marked);

enum AtlasCaveSurveyResult AtlasWorld_SurveyCave(void);
#endif
