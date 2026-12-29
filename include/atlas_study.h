#ifndef GUARD_ATLAS_STUDY_H
#define GUARD_ATLAS_STUDY_H

/* Called only for the player's explicit FIELD STUDY menu choice. Returns
 * text for the existing field message box; a qualifying native sighting
 * may set the ordinary species seen flag, never a caught or trust flag. */
const u8 *AtlasStudy_RecordFacing(void);
#endif
