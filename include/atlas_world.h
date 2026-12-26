#ifndef GUARD_ATLAS_WORLD_H
#define GUARD_ATLAS_WORLD_H
#define ATLAS_CHUNK_SIZE 20
#define ATLAS_WORLD_WIDTH 40075000
#define ATLAS_WORLD_HALF_HEIGHT 10001500
#define ATLAS_WORLD_SIZE ATLAS_WORLD_WIDTH
#define ATLAS_GENERATION_VERSION 54
#define ATLAS_GENERATION_OCEAN_BALANCE 4
#define ATLAS_GENERATION_LEGACY 3
#define ATLAS_SAVE_MAGIC 0xA756
enum AtlasBiome { ATLAS_OCEAN, ATLAS_JUNGLE, ATLAS_FOREST, ATLAS_GRASSLAND, ATLAS_SAVANNA, ATLAS_DESERT, ATLAS_TAIGA, ATLAS_TUNDRA, ATLAS_WETLAND };
enum AtlasWaterform { ATLAS_DRY, ATLAS_SEA, ATLAS_RIVER, ATLAS_LAKE };
enum AtlasLandform { ATLAS_PLAIN, ATLAS_HILL, ATLAS_MOUNTAIN, ATLAS_COAST, ATLAS_DUNE, ATLAS_DUNE_CREST, ATLAS_MESA, ATLAS_ROCK_COAST, ATLAS_SINKHOLE, ATLAS_CANYON, ATLAS_BACKSWAMP, ATLAS_LEVEE, ATLAS_KNOLL, ATLAS_FALL_LIP, ATLAS_FALL_FACE, ATLAS_FALL_FOAM, ATLAS_RAPID, ATLAS_HYDRAULIC_WALL, ATLAS_HYDRAULIC_SHOULDER, ATLAS_SMALL_FALL_LIP, ATLAS_SMALL_FALL_FACE, ATLAS_SMALL_FALL_FOOT,
    ATLAS_GORGE_WALL, ATLAS_GORGE_BENCH, ATLAS_GORGE_FLANK, ATLAS_GORGE_RAMP, ATLAS_PLUNGE_POOL };
struct AtlasCell { u8 elevation, temperature, moisture, biome, landform, humidity, seasonalRange, waterform, valley; };
/* New gorge benches and ramps are ordinary walkable hydraulic shelves
 * for habitat and place selection. FLANK is an internal bank-fit role
 * and must resolve back to the actual ordinary landform; designated
 * walls are never included. Older worlds never emit the appended values. */
static inline bool8 AtlasLandform_IsOpenHydraulicShoulder(u8 landform)
{
    return landform == ATLAS_HYDRAULIC_SHOULDER
        || landform == ATLAS_GORGE_BENCH || landform == ATLAS_GORGE_RAMP;
}
struct AtlasPlanSample;
u8 AtlasTerrain_KnollRise(s32 x,s32 y,const struct AtlasPlanSample *plan,u8 ground);
void AtlasTerrain_Sample(s32 x, s32 y, struct AtlasCell *cell);
/* Gen52 conservative raw and full-shear clearance; no actual water fitting. */
bool8 AtlasTerrain_BeachClear52(s32 x,s32 y,const struct AtlasCell *cell,unsigned radius);
u16 AtlasTerrain_Tile(s32 x, s32 y);
bool8 AtlasTerrain_Fill(u16 *map, s32 width, s32 height, s32 chunkX, s32 chunkY);
bool8 AtlasTerrain_FindNewGameSpawn(s32 *x,s32 *y);
bool8 AtlasTerrain_FindSpawn(s32 *x, s32 *y);
bool8 AtlasTerrain_RepairLanding(s32 *x,s32 *y);
s32 AtlasTerrain_FloorDiv(s32 n, s32 d);
bool8 AtlasWorld_InCave(void);
/* Exact surface entrance identity plus local cave coordinates, active cave only. */
bool8 AtlasWorld_GetCavePosition(s32 *anchorX,s32 *anchorY,s32 *localX,s32 *localY);
/* Poll ordinary directed field input; a completed north step can enter/exit. */
bool8 AtlasWorld_TryCaveStep(u8 direction, bool8 mayStep);
bool8 AtlasWorld_IsActive(void);
/* Gen46 dive-only presentation; never a saved regional weather state. */
bool8 AtlasWorld_UnderwaterAtmosphere(void);
bool8 AtlasWorld_SaveValid(void);
u16 AtlasWorld_Generation(void);
/* Select only before AtlasPlan_Begin, never during live traversal. Fresh
 * worlds use the current version; earlier saved versions retain their terrain rules. */
bool8 AtlasWorld_SetGeneration(u16 version);
bool8 AtlasWorld_RestoreGeneration(void);
const struct MapHeader *AtlasWorld_Header(const struct MapHeader *base);
void AtlasWorld_Fill(void);
void AtlasWorld_Tick(void);
void AtlasWorld_GetPosition(s32 *x, s32 *y);
void AtlasWildlife_Tick(void);
/* Notify the resident pool only after native ownership retirement is confirmed. */
void AtlasWildlife_OnNativeRetired(unsigned slot);
void AtlasWildlife_OnNativeClear(void);
/* Only relocated tracked wildlife has a newly retained local territory. */
bool8 AtlasWildlife_ExcursionStepAllowed(unsigned slot,s16 x,s16 y);
/* Field transition only, before changing dive state; may refuse a dive. */
bool8 AtlasWildlife_ChangeLayer(unsigned target);
void AtlasWorld_Move(u8 direction);
void AtlasWorld_NewGame(void);
bool8 AtlasStream_RestoreArt(u16 *map, s32 x, s32 y);
bool8 AtlasStream_Load(u16 *map, s32 x, s32 y);
void AtlasStream_Tick(s32 x, s32 y, s32 localX, s32 localY);
void AtlasStream_Reset(void);
/* Read an already rendered ring entry; never generate, schedule or mark a visit. */
bool8 AtlasStream_ReadSemantics(s32 x,s32 y,u16 *out);
/* Read native matching current backup grid; no generation or repair. */
enum AtlasOptics { ATLAS_OPTIC_UNKNOWN, ATLAS_OPTIC_SOLID, ATLAS_OPTIC_OPEN, ATLAS_OPTIC_COVER };
u8 AtlasStream_SightTile(const u16 *map,s32 x,s32 y,bool8 submerged);
bool8 AtlasStream_ReadLocalSemantics(const u16 *map,s32 x,s32 y,u16 *entry,u16 *semantics);
/* Verified current loaded vegetation, compressed leaf/invertebrate mask. */
u8 AtlasStream_LandFoodHabitat(const u16 *map,s32 x,s32 y);
extern u32 gAtlasCacheHits, gAtlasCacheMisses;
bool8 AtlasMountain_PassAxis(s32 x, s32 y, s32 *cx, s32 *cy);
u8 AtlasMountain_Relief(s32 x, s32 y, const struct AtlasCell *cell);
u8 AtlasMountain_Profile(s32 x, s32 y, const struct AtlasCell *cell, u8 *surface);
/* Gen48 renderer ownership of the new ordinary dry mountain profile. */
u8 AtlasMountain_ProfileArt48(s32 x,s32 y,const struct AtlasCell *cell,u8 *surface,bool8 *ordinary);
u8 AtlasTerrain_ScreeNoise(s32 x, s32 y);
/* Potential complete-crown clearance, independent of actual render order. */
bool8 AtlasTerrain_GroveClearance(s32 x,s32 y);
void AtlasMountain_Center(s32 x, s32 y, s32 *cx, s32 *cy);
u8 AtlasTerrain_ReliefNoise(s32 x, s32 y, bool8 broad);
bool8 AtlasMountain_Probe(s32 x, s32 y, u8 kind);
bool8 AtlasMountain_Foothill(s32 x, s32 y, const struct AtlasCell *cell);
u16 AtlasTiles_DescribeBiome(s32 x, s32 y, u16 *floor, u8 *biome);
u16 AtlasTiles_DescribeStream(s32 x,s32 y,u16 *floor,u8 *accent);
u16 AtlasTiles_Describe(s32 x, s32 y, u16 *floor);
u16 AtlasTiles_Render(u16 floor, const u16 *cells);
bool8 AtlasWater_Prewarm(s32 x, s32 y);
bool8 AtlasStream_CanStep(u8 direction);
extern u32 gAtlasStreamWaits;
#endif
