/* Core viewport rectangle and archive offset helpers. */
#include "common.h"
#include "core_utils.h"

void ViewportRect_InitDefault(MichRectConfig *rect) {
    rect->origin_x = 0;
    rect->origin_y = 0;
    rect->width = 60;
    rect->height = 79;
    rect->flags = 0;
}

u32 Archive_GetEntryOffset(const MichArchiveHeader *archive, s32 index) {
    if (index < 0 || (u32)index >= archive->entry_count) {
        return 0;
    }
    return archive->entries[index].entry_offset;
}
