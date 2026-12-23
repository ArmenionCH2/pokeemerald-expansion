#ifndef GUARD_ATLAS_STATE_H
#define GUARD_ATLAS_STATE_H

/* Fixed save budget. Permanent coarse history is separate from a bounded
 * exact-tile journal. Unknown versions are rejected, never silently reset. */
#define ATLAS_JOURNAL_CHUNKS 24
#define ATLAS_VISIT_BYTES 50
#define ATLAS_JOURNAL_BYTES 1440
#define ATLAS_JOURNAL_MAX_CHUNKS (ATLAS_JOURNAL_BYTES / 11) // legacy v2
#define ATLAS_STATE_MAGIC 0x41544C53u
#define ATLAS_STATE_VERSION 3

enum AtlasDiscoveryLayer { ATLAS_DISCOVERY_SURFACE, ATLAS_DISCOVERY_UNDERWATER, ATLAS_DISCOVERY_CAVE, ATLAS_DISCOVERY_LAYER_COUNT };
enum AtlasDiscoveryStatus { ATLAS_DISCOVERY_UNKNOWN, ATLAS_DISCOVERY_COARSE, ATLAS_DISCOVERY_EXACT };
#define ATLAS_HISTORY_WIDTH 48
#define ATLAS_HISTORY_HEIGHT 24
#define ATLAS_HISTORY_BYTES (ATLAS_HISTORY_WIDTH * ATLAS_HISTORY_HEIGHT / 8)
#define ATLAS_MAP_PIN_COUNT 4
#define ATLAS_PIN_NONE 255
#define ATLAS_PIN_BYTES 10
#define ATLAS_DISCOVERY_BYTES (ATLAS_JOURNAL_BYTES - ATLAS_HISTORY_BYTES * ATLAS_DISCOVERY_LAYER_COUNT - ATLAS_MAP_PIN_COUNT * ATLAS_PIN_BYTES - 1)
#define ATLAS_DISCOVERY_MAX_CHUNKS (ATLAS_DISCOVERY_BYTES / 11)
#define ATLAS_HISTORY_OFFSET ATLAS_DISCOVERY_BYTES
#define ATLAS_PIN_OFFSET (ATLAS_HISTORY_OFFSET + ATLAS_HISTORY_BYTES * ATLAS_DISCOVERY_LAYER_COUNT)
#define ATLAS_DESTINATION_OFFSET (ATLAS_PIN_OFFSET + ATLAS_MAP_PIN_COUNT * ATLAS_PIN_BYTES)

struct AtlasVisitedChunk
{
    s32 x, y;
    u8 tiles[ATLAS_VISIT_BYTES];
};
/* Surface/underwater use chunk indices, cave uses exact world entrance tile. */
struct AtlasDiscoveryChunk
{
    s32 x, y;
    u8 layer;
    u8 tiles[ATLAS_VISIT_BYTES];
};
/* Surface/underwater x/y are world tiles, cave x/y are local 0..19 and
 * caveX/caveY identify the exact cave entrance in the surface world. */
struct AtlasMapPin
{
    s32 x, y, caveX, caveY;
    u8 layer;
};
struct AtlasSaveState
{
    u32 magic, seed, seconds;
    u16 version;
    u8 frames, count;
    union
    {
        struct AtlasVisitedChunk visited[ATLAS_JOURNAL_CHUNKS]; // v1 recovery layout
        u8 journal[ATLAS_JOURNAL_BYTES]; // v2 exact runs; v3 exact + history + pins
    };
};
_Static_assert(sizeof(struct AtlasSaveState) == 1456, "AtlasState save budget");
_Static_assert(ATLAS_DESTINATION_OFFSET + 1 == ATLAS_JOURNAL_BYTES, "Atlas map storage layout");

enum AtlasWeather { ATLAS_WEATHER_CLEAR, ATLAS_WEATHER_RAIN, ATLAS_WEATHER_SNOW, ATLAS_WEATHER_FOG };
void AtlasState_Init(struct AtlasSaveState *state, u32 seed);
bool8 AtlasState_Valid(const struct AtlasSaveState *state, u32 seed);
/* In-place validated v1/v2 migration. Every recorded visit retains coarse
 * history; exact records are kept as space permits (newest entries first).
 * Unknown versions fail without mutation. Allocation remains 1456 bytes. */
bool8 AtlasState_Upgrade(struct AtlasSaveState *state);
/* Compatibility surface-only exact-record enumeration, not mixed layer count. */
bool8 AtlasState_GetChunk(const struct AtlasSaveState *state, u8 index, struct AtlasVisitedChunk *out);
bool8 AtlasState_GetDiscoveryChunk(const struct AtlasSaveState *state, u8 index, struct AtlasDiscoveryChunk *out);
u16 AtlasState_UsedBytes(const struct AtlasSaveState *state);
bool8 AtlasState_Visit(struct AtlasSaveState *state, s32 x, s32 y);
bool8 AtlasState_Explored(const struct AtlasSaveState *state, s32 x, s32 y);
/* Queries are read-only. COARSE means something in this macro cell was
 * observed, not that this particular tile was. A cave-local query is exact
 * or unknown; regional cave-history cannot identify a particular cave. */
bool8 AtlasState_Mark(struct AtlasSaveState *state, u8 layer, s32 x, s32 y, s32 caveX, s32 caveY);
/* Merge a canonical chunk/anchor and its observed-tile mask once. */
bool8 AtlasState_MarkChunk(struct AtlasSaveState *state,const struct AtlasDiscoveryChunk *marked);
enum AtlasDiscoveryStatus AtlasState_Query(const struct AtlasSaveState *state, u8 layer, s32 x, s32 y, s32 caveX, s32 caveY);
bool8 AtlasState_History(const struct AtlasSaveState *state, u8 layer, s32 worldX, s32 worldY);
bool8 AtlasState_HistoryCell(const struct AtlasSaveState *state, u8 layer, u8 col, u8 row);

bool8 AtlasState_GetPin(const struct AtlasSaveState *state, u8 slot, struct AtlasMapPin *out);
bool8 AtlasState_SetPin(struct AtlasSaveState *state, u8 slot, const struct AtlasMapPin *pin);
bool8 AtlasState_ClearPin(struct AtlasSaveState *state, u8 slot);
u8 AtlasState_GetDestination(const struct AtlasSaveState *state);
bool8 AtlasState_SetDestination(struct AtlasSaveState *state, u8 slot);

void AtlasState_Tick(struct AtlasSaveState *state);
u8 AtlasState_Weather(const struct AtlasSaveState *state, s32 x, s32 y, u8 temperature, u8 humidity);
void CB2_AtlasMap(void);
#endif
