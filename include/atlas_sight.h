#ifndef GUARD_ATLAS_SIGHT_H
#define GUARD_ATLAS_SIGHT_H

#include <stdbool.h>

/* Six Manhattan tiles, including both sides of the facing half-plane.
 * Supply a cardinal unit facing and target offsets from the observer.
 * The callback checks all touched tiles except the origin, including the
 * target and both neighbors of any corner. Treat unknown tiles as blocked. */
bool AtlasSight_Visible(int dx, int dy, int facingX, int facingY,
                        bool (*blocked)(int offsetX, int offsetY, void *context),
                        void *context);

/* One screen is 15x10 field tiles. This is a radius measured from the
 * observer, independent of camera position, not a social or attack range. */
enum { ATLAS_EYE_RADIUS=30 };
bool AtlasSight_InRange(int dx,int dy);
bool AtlasSight_Clash(int dx,int dy,bool (*opaque)(int,int,void *),void *context);

/* Evidence is intentionally not a decision to interrupt the observer. The
 * physical ray is shared, but other actors' legacy sight contracts are intact. */
unsigned AtlasSight_Evidence(int dx,int dy,int fx,int fy,bool moving,bool concealed,
                             bool (*opaque)(int,int,void *),void *context);
/* Short physical sounds: no facing requirement; every solid crossing uses
 * one tile of the acoustic budget. Streaming validity belongs to the caller. */
bool AtlasSight_LocalSound(int dx,int dy,int reach,bool (*opaque)(int,int,void *),void *context);
/* Completed footfalls only. A wall attenuates the sound; it never makes an
 * opaque cell visually transparent. The caller retains only a bearing. */
bool AtlasSight_Footstep(int dx,int dy,bool running,bool (*opaque)(int,int,void *),void *context);
#endif
