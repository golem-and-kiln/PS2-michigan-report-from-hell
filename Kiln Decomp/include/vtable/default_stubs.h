#ifndef VTABLE_DEFAULT_STUBS_H
#define VTABLE_DEFAULT_STUBS_H

#include "common.h"
#include "types/all_types.h"

#define SPLINE_DEFAULT_SUBDIV_STEPS 32

typedef union MichDefaultVtableAddr {
    uintptr_t raw_addr;
    void *raw_ptr;
} MichDefaultVtableAddr;

typedef struct MichDefaultVtableWork {
    u8 work_prefix[0x2524];
    s32 target_handle;
} MichDefaultVtableWork;

typedef struct MichSplineDesc {
    s16 ctrl_count;
    s16 knot_count;
    MichVec4 *ctrl_points;
    f32 *knots;
} MichSplineDesc;

typedef struct MichSplineEvaluator {
    s16 current_index;
    s16 sample_count;
    s8 at_end_flag;
    s8 subdiv_steps;
    u8 header_reserved[0x0E];
    MichSplineDesc *spline_desc;
    u8 desc_reserved[0x04];
    s16 ctrl_count;
    s16 knot_count;
    f32 *knots;
    MichVec4 *ctrl_points;
    MichVec4 *samples;
    u8 sample_reserved[0x04];
    MichVec4 inline_samples[1];
} MichSplineEvaluator;

STATIC_ASSERT(offsetof(MichDefaultVtableWork, target_handle) == 0x2524,
              "MichDefaultVtableWork target_handle mismatch");
STATIC_ASSERT(offsetof(MichSplineDesc, ctrl_count) == 0x00, "MichSplineDesc ctrl_count mismatch");
STATIC_ASSERT(offsetof(MichSplineDesc, knot_count) == 0x02, "MichSplineDesc knot_count mismatch");
STATIC_ASSERT(offsetof(MichSplineEvaluator, current_index) == 0x00,
              "MichSplineEvaluator current_index mismatch");
STATIC_ASSERT(offsetof(MichSplineEvaluator, sample_count) == 0x02,
              "MichSplineEvaluator sample_count mismatch");
STATIC_ASSERT(offsetof(MichSplineEvaluator, at_end_flag) == 0x04,
              "MichSplineEvaluator at_end_flag mismatch");
STATIC_ASSERT(offsetof(MichSplineEvaluator, subdiv_steps) == 0x05,
              "MichSplineEvaluator subdiv_steps mismatch");

#endif /* VTABLE_DEFAULT_STUBS_H */
