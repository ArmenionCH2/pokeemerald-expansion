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

#endif
