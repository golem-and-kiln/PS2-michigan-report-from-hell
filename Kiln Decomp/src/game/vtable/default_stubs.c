/* Default vtable stubs, event flag dispatchers, and rational B-spline evaluator methods. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "game_protos.h"
#include "vtable/default_stubs.h"

static s32 DefaultVtable_DispatchEventFlag(s32 flag_id) {
    MichDefaultVtableAddr addr_conv;
    MichDefaultVtableWork *work;
    s32 target_handle;

    addr_conv.raw_addr = (uintptr_t)(u32)Field_GetOrSetField_015((s32)(uintptr_t)g_MenuRenderWork);
    work = addr_conv.raw_ptr;
    target_handle = work->target_handle;
    if (Audio_UpdateHelper_046(target_handle, flag_id) != 0) {
        return 0;
    }
    if (Actor_UpdateHelper_035(target_handle) == 0) {
        addr_conv.raw_addr = (uintptr_t)(u32)target_handle;
        Audio_UpdateHelper_045(addr_conv.raw_ptr, flag_id);
    } else {
        Audio_ProcessStep_064(target_handle, flag_id);
    }
    return 1;
}

static void *Spline_AllocWorkBuffer(s32 byte_size) {
    MichDefaultVtableAddr addr_conv;

    addr_conv.raw_addr = (uintptr_t)(u32)Boot_ProcessStep_008(byte_size);
    return addr_conv.raw_ptr;
}

static void Spline_FreeWorkBuffer(void *buffer_ptr) {
    Boot_ProcessStep_009((s32)(uintptr_t)buffer_ptr);
}

static void Spline_EvalCoxDeBoorBasis(
    s32 spline_order,
    s32 knot_span,
    const f32 *knots,
    f32 param_u,
    f32 *basis_table,
    f32 *basis_row
) {
    s32 stride;
    s32 order_idx;
    s32 copy_idx;
    s32 last_row_offset;

    memset(basis_table, 0, (size_t)((spline_order + 1) * (spline_order + 1)) * sizeof(f32));
    basis_table[spline_order - 1] = 1.0f;

    if (spline_order >= 2) {
        stride = spline_order + 1;
        for (order_idx = 1; order_idx < spline_order; order_idx++) {
            s32 knot_idx = knot_span - order_idx;
            s32 col_idx = (spline_order - 1) - order_idx;

            while (knot_idx <= knot_span) {
                s32 row_cur = (order_idx * stride) + col_idx;
                s32 row_prev = ((order_idx - 1) * stride) + col_idx;

                if (knots[knot_idx] != knots[knot_idx + order_idx]) {
                    f32 span_left = knots[knot_idx + order_idx] - knots[knot_idx];
                    f32 weight_left = (param_u - knots[knot_idx]) / span_left;
                    basis_table[row_cur] = weight_left * basis_table[row_prev];
                }
                if (knots[knot_idx + 1] != knots[knot_idx + order_idx + 1]) {
                    f32 span_right = knots[knot_idx + order_idx + 1] - knots[knot_idx + 1];
                    f32 weight_right = (knots[knot_idx + order_idx + 1] - param_u) / span_right;
                    basis_table[row_cur] += weight_right * basis_table[row_prev + 1];
                }
                knot_idx += 1;
                col_idx += 1;
            }
        }
    }

    if (spline_order > 0 && basis_row != NULL) {
        last_row_offset = (spline_order - 1) * (spline_order + 1);
        for (copy_idx = 0; copy_idx < spline_order; copy_idx++) {
            basis_row[copy_idx] = basis_table[last_row_offset + copy_idx];
        }
    }
}

s32 Vtable_ReturnZeroOrVoid_633(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_634(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_635(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_636(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_637(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_638(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_639(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_640(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_641(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_642(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_643(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_644(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_645(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_646(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_647(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_648(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_649(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_650(void) { return 0; }
s32 Vtable_ReturnZeroOrVoid_651(void) { return 0; }

s32 Vtable_DestroyOrDispatch_043(void) { return DefaultVtable_DispatchEventFlag(0x227); }
s32 Vtable_ReturnZeroOrVoid_652(void) { return 0; }
s32 Vtable_DestroyOrDispatch_044(void) { return DefaultVtable_DispatchEventFlag(0x228); }
s32 Vtable_ReturnZeroOrVoid_653(void) { return 0; }
s32 Vtable_DestroyOrDispatch_045(void) { return DefaultVtable_DispatchEventFlag(0x229); }
s32 Vtable_ReturnZeroOrVoid_654(void) { return 0; }
s32 Vtable_DestroyOrDispatch_046(void) { return DefaultVtable_DispatchEventFlag(0x22A); }
s32 Vtable_ReturnZeroOrVoid_655(void) { return 0; }
s32 Vtable_DestroyOrDispatch_047(void) { return DefaultVtable_DispatchEventFlag(0x22B); }
s32 Vtable_ReturnZeroOrVoid_656(void) { return 0; }
s32 Vtable_DestroyOrDispatch_048(void) { return DefaultVtable_DispatchEventFlag(0x22C); }
s32 Vtable_ReturnZeroOrVoid_657(void) { return 0; }
s32 Vtable_DestroyOrDispatch_049(void) { return DefaultVtable_DispatchEventFlag(0x22D); }

void Vtable_LeafAccessor_001(void *obj_a) {
    MichSplineEvaluator *self = obj_a;

    self->samples = self->inline_samples;
}

s32 Vtable_DestroyOrDispatch_050(void *obj_a, void *obj_b) {
    MichSplineEvaluator *self = obj_a;
    MichSplineDesc *desc = obj_b;

    self->spline_desc = desc;
    self->ctrl_count = desc->ctrl_count;
    self->knot_count = desc->knot_count;
    self->ctrl_points = desc->ctrl_points;
    self->knots = desc->knots;
    return 0;
}

s32 Vtable_DestroyOrDispatch_051(void *obj_a) {
    MichSplineEvaluator *self = obj_a;

    if (self->current_index == (s16)(self->sample_count - 1)) {
        return 0;
    }
    return (s16)(self->current_index + 1);
}

s32 Vtable_DestroyOrDispatch_052(void *obj_a) {
    MichSplineEvaluator *self = obj_a;

    if (self->current_index == 0) {
        return (s16)(self->sample_count - 1);
    }
    return (s16)(self->current_index - 1);
}

s32 Vtable_DestroyOrDispatch_053(void *obj_a) {
    MichSplineEvaluator *self = obj_a;

    if (self->current_index < self->sample_count - 1) {
        self->current_index += 1;
        return 0;
    }
    self->at_end_flag = 1;
    return 1;
}

s32 Vtable_DestroyOrDispatch_054(void *obj_a) {
    MichSplineEvaluator *self = obj_a;

    if (self->current_index > 0) {
        self->current_index -= 1;
        return 0;
    }
    self->at_end_flag = 1;
    return 1;
}

s32 Vtable_DestroyOrDispatch_055(void *obj_a) {
    MichSplineEvaluator *self = obj_a;

    if (self->current_index < self->sample_count - 1) {
        return 0;
    }
    self->at_end_flag = 1;
    return 1;
}

s32 Vtable_DestroyOrDispatch_056(void *obj_a) {
    MichSplineEvaluator *self = obj_a;

    if (self->current_index > 0) {
        return 0;
    }
    self->at_end_flag = 1;
    return 1;
}

s32 Vtable_LeafAccessor_002(void *obj_a) {
    MichSplineEvaluator *self = obj_a;

    return self->at_end_flag == 1;
}

s32 Vtable_DestroyOrDispatch_057(void *obj_a, s32 val_b, void *obj_c) {
    MichSplineEvaluator *self = obj_a;
    MichVec4 *out_vec = obj_c;
    s16 sample_index = (s16)val_b;

    *out_vec = self->samples[sample_index];
    return 0;
}

s32 Vtable_DestroyOrDispatch_058(void *obj_a, void *obj_b) {
    MichSplineEvaluator *self = obj_a;
    MichVec4 *out_vec = obj_b;

    *out_vec = self->samples[self->current_index];
    return 0;
}

s32 Vtable_DestroyOrDispatch_059(void *obj_a) {
    MichSplineEvaluator *self = obj_a;
    s32 spline_order;
    MichVec4 *weighted_pts;
    f32 *basis_row;
    f32 *basis_table;
    s32 ctrl_idx;
    s32 sample_idx;
    f32 param_u;
    f32 param_step;
    s32 knot_span;
    s32 basis_idx;
    f32 weight_sum;

    spline_order = (s32)self->knot_count - (s32)self->ctrl_count;
    weighted_pts = Spline_AllocWorkBuffer((s32)self->ctrl_count << 4);
    basis_row = Spline_AllocWorkBuffer(spline_order << 2);
    basis_table = Spline_AllocWorkBuffer(((spline_order + 1) * (spline_order + 1)) << 2);

    for (ctrl_idx = 0; ctrl_idx < self->ctrl_count; ctrl_idx++) {
        f32 point_weight = self->ctrl_points[ctrl_idx].w;
        weighted_pts[ctrl_idx].x = self->ctrl_points[ctrl_idx].x * point_weight;
        weighted_pts[ctrl_idx].y = self->ctrl_points[ctrl_idx].y * point_weight;
        weighted_pts[ctrl_idx].z = self->ctrl_points[ctrl_idx].z * point_weight;
    }

    self->sample_count = (s16)((self->ctrl_count - 1) * (s32)self->subdiv_steps);
    param_u = self->knots[0];
    param_step = self->knots[self->knot_count - 1] / (f32)self->sample_count;

    if (self->sample_count >= 0) {
        for (sample_idx = 0; sample_idx <= self->sample_count; sample_idx++) {
            for (knot_span = 0; knot_span < self->knot_count; knot_span++) {
                if (self->knots[knot_span] <= param_u && param_u < self->knots[knot_span + 1]) {
                    break;
                }
            }

            Spline_EvalCoxDeBoorBasis(spline_order, knot_span, self->knots, param_u,
                                      basis_table, basis_row);

            self->samples[sample_idx].x = 0.0f;
            self->samples[sample_idx].y = 0.0f;
            self->samples[sample_idx].z = 0.0f;
            weight_sum = 0.0f;

            if (spline_order > 0) {
                s32 span_ctrl_idx = knot_span - spline_order + 1;
                for (basis_idx = 0; basis_idx < spline_order; basis_idx++) {
                    f32 basis_val = basis_row[basis_idx];
                    self->samples[sample_idx].x += basis_val * weighted_pts[span_ctrl_idx].x;
                    self->samples[sample_idx].y += basis_val * weighted_pts[span_ctrl_idx].y;
                    self->samples[sample_idx].z += basis_val * weighted_pts[span_ctrl_idx].z;
                    weight_sum += basis_val * self->ctrl_points[span_ctrl_idx].w;
                    span_ctrl_idx += 1;
                }
            }

            param_u += param_step;
            self->samples[sample_idx].x /= weight_sum;
            self->samples[sample_idx].y /= weight_sum;
            self->samples[sample_idx].z /= weight_sum;
        }
    }

    Spline_FreeWorkBuffer(basis_table);
    Spline_FreeWorkBuffer(basis_row);
    Spline_FreeWorkBuffer(weighted_pts);
    self->at_end_flag = 0;
    return 0;
}

s32 Vtable_DestroyOrDispatch_060(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    MichDefaultVtableAddr knots_conv;
    MichDefaultVtableAddr table_conv;

    /* Note: game_protos.h omits PS2 EABI $t0 (basis_row) and $f12 (param_u);
     * Vtable_DestroyOrDispatch_059 calls Spline_EvalCoxDeBoorBasis directly. */
    knots_conv.raw_addr = (uintptr_t)(u32)val_c;
    table_conv.raw_addr = (uintptr_t)(u32)val_d;
    Spline_EvalCoxDeBoorBasis(val_a, val_b, knots_conv.raw_ptr, 0.0f, table_conv.raw_ptr, NULL);
    return 0;
}

s32 Vtable_DestroyOrDispatch_061(s32 val_a, s32 val_b) {
    if (val_a != 0 && (s16)val_b > 0) {
        SCE__RunGlobalCtors();
    }
    return val_a;
}

s32 Vtable_DestroyOrDispatch_062(void *obj_a) {
    MichSplineEvaluator *self = obj_a;

    self->subdiv_steps = SPLINE_DEFAULT_SUBDIV_STEPS;
    self->samples = self->inline_samples;
    return (s32)(uintptr_t)self;
}
