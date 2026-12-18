#ifndef SAVE_SAVE_PROFILE_H
#define SAVE_SAVE_PROFILE_H

#include <stdint.h>
#include <string.h>

#include "common.h"
#include "types/all_types.h"

#define SAVE_ICON_TITLE_SJIS \
    "\x81\x40\x81\x40\x81\x40\x81\x40" \
    "\x82\x6c\x82\x68\x82\x62\x82\x67\x82\x68\x82\x66\x82\x60\x82\x6d" \
    "\x81\x46\x81\x40\x81\x40\x81\x40" \
    "\x82\x71\x82\x64\x82\x6f\x82\x6e\x82\x71\x82\x73\x81\x40" \
    "\x82\x65\x82\x71\x82\x6e\x82\x6c\x81\x40" \
    "\x82\x67\x82\x64\x82\x6b\x82\x6b"

#define SAVE_MC_BUSY_RETRY_LIMIT 0x20U
#define SAVE_MC_FORMAT_DONE_FRAMES 0xB4U
#define SAVE_REQUIRED_SPACE_BYTES 0x9988

static inline s32 save_prof_pack_ptr(const void *ptr) {
    uintptr_t raw = 0;
    memcpy(&raw, &ptr, sizeof(raw));
    return (s32)(u32)raw;
}

#endif /* SAVE_SAVE_PROFILE_H */
