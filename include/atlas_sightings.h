#ifndef GUARD_ATLAS_SIGHTINGS_H
#define GUARD_ATLAS_SIGHTINGS_H

#include <stdbool.h>
#include <stdint.h>

// Pagination is rank-based over recorded National Dex identities only;
// holes, forms and the total unobserved catalogue never become rows.
#define ATLAS_SIGHTINGS_PER_PAGE 10
static inline unsigned AtlasSightings_Pages(unsigned count)
{
    return count ? (count - 1) / ATLAS_SIGHTINGS_PER_PAGE + 1 : 1;
}

static inline unsigned AtlasSightings_MovePage(unsigned page, unsigned count, int direction)
{
    unsigned last = AtlasSightings_Pages(count) - 1;
    if (page > last) page = last;
    if (direction < 0 && page) page--;
    if (direction > 0 && page < last) page++;
    return page;
}

typedef bool (*AtlasSightingsSeen)(unsigned dex, void *context);

// Call only after snapshotting the same paused seen count. Reads only the
// supplied predicate, never dex0 or any entry beyond the catalogue bound.
// A page beyond that snapshot is empty, not an unchecked multiplication.
static inline unsigned AtlasSightings_Collect(unsigned limit, unsigned count,
    unsigned page, AtlasSightingsSeen seen, void *context,
    uint16_t out[ATLAS_SIGHTINGS_PER_PAGE])
{
    if (!count || count > limit || page >= AtlasSightings_Pages(count) || limit > UINT16_MAX)
        return 0;
    unsigned skip = page * ATLAS_SIGHTINGS_PER_PAGE;
    unsigned used = 0;
    for (unsigned dex = 1; dex <= limit && used < ATLAS_SIGHTINGS_PER_PAGE; dex++)
    {
        if (!seen(dex, context)) continue;
        if (skip) { skip--; continue; }
        out[used++] = dex;
    }
    return used;
}

/* Two-column page selection, no jump across missing cells. */
static inline unsigned AtlasSightings_MoveCell(unsigned used,unsigned cell,int dx,int dy)
{
    if (!used || used>ATLAS_SIGHTINGS_PER_PAGE) return 0;
    if (cell>=used) cell=used-1;
    if ((dx && dy) || dx<-1 || dx>1 || dy<-1 || dy>1) return cell;
    int target=(int)cell+2*dy+dx;
    if ((dx<0 && !(cell&1)) || (dx>0 && (cell&1))
        || target<0 || target>=(int)used) return cell;
    return (unsigned)target;
}

void CB2_AtlasSightings(void);
#endif
