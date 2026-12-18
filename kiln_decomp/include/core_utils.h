#ifndef CORE_UTILS_H
#define CORE_UTILS_H

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

void ViewportRect_InitDefault(MichRectConfig *rect);
u32 Archive_GetEntryOffset(const MichArchiveHeader *archive, s32 index);

#endif /* CORE_UTILS_H */
