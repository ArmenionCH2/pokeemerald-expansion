#include "atlas_sight.h"

bool AtlasSight_Visible(int dx, int dy, int facingX, int facingY,
                        bool (*blocked)(int offsetX, int offsetY, void *context),
                        void *context)
{
    if (!blocked || dx < -6 || dx > 6 || dy < -6 || dy > 6)
        return false;
    if (!((facingX == 0 && (facingY == 1 || facingY == -1))
       || (facingY == 0 && (facingX == 1 || facingX == -1))))
        return false;

    int width = dx < 0 ? -dx : dx;
    int height = dy < 0 ? -dy : dy;
    if (width + height == 0 || width + height > 6 || dx * facingX + dy * facingY < 0)
        return false;

    int stepX = dx < 0 ? -1 : 1;
    int stepY = dy < 0 ? -1 : 1;
    int x = 0, y = 0;
    // Compare distances to the next vertical and horizontal grid lines.
    // Cross multiplication keeps the ray integer-only, even on the axes.
    int error = height - width;
    while (x != dx || y != dy)
    {
        if (error == 0 && (blocked(x + stepX, y, context) || blocked(x, y + stepY, context)))
            return false;
        int previous = error;
        if (previous <= 0)
        {
            x += stepX;
            error += 2 * height;
        }
        if (previous >= 0)
        {
            y += stepY;
            error -= 2 * width;
        }
        if (blocked(x, y, context))
            return false;
    }
    return true;
}
