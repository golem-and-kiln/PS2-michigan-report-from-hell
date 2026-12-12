/* Event script bytecode reader, command queue, timer, and tag name lookup. */
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "game_protos.h"
#include "event/cutscene_seq.h"
#include "event/event_script.h"

#define EVENT_DEG_TO_RAD_F 0.017453292f
#define EVENT_CMD_QUEUE_CAP 32
#define EVENT_LABEL_STACK_CAP 32
#define EVENT_TAG_COUNT 0xF2U

static s16 event_read_s16(MichEventScriptCtx *self) {
    s16 *stream = event_unpack_ptr(self->script_data_ptr);
    s16 val = stream[self->script_pc];
    self->script_pc++;
    return val;
}

static f32 event_read_f32(MichEventScriptCtx *self) {
    s16 *stream = event_unpack_ptr(self->script_data_ptr);
    f32 result;

    g_EventBuffer_001[0] = (u16)stream[self->script_pc];
    g_EventState_001 = (u16)stream[self->script_pc + 1];
    memcpy(&result, g_EventBuffer_001, sizeof(result));
    self->script_pc += 2;
    return result;
}

static void event_read_tag_string(MichEventScriptCtx *self, char *out_buf) {
    u8 ch0 = (u8)event_read_s16(self);
    u8 ch1 = (u8)event_read_s16(self);
    u8 ch2 = (u8)event_read_s16(self);
    u8 ch3 = (u8)event_read_s16(self);
    u8 ch4 = (u8)event_read_s16(self);
    u8 ch5 = (u8)event_read_s16(self);
    u8 ch6 = (u8)event_read_s16(self);
    u8 ch7 = (u8)event_read_s16(self);

    g_EventState_002 = ch0;
    g_EventState_003 = ch1;
    g_EventState_004 = ch2;
    g_EventState_005 = ch3;
    g_EventState_006 = ch4;
    g_EventState_007 = ch5;
    g_EventState_008 = ch6;
    g_EventState_009 = ch7;

    out_buf[0] = (char)ch0;
    out_buf[1] = (char)ch1;
    out_buf[2] = (char)ch2;
    out_buf[3] = (char)ch3;
    out_buf[4] = (char)ch4;
    out_buf[5] = (char)ch5;
    out_buf[6] = (char)ch6;
    out_buf[7] = (char)ch7;
    out_buf[8] = '\0';
    out_buf[9] = '\0';
}

static s32 event_is_queued_opcode(s16 opcode) {
    switch (opcode) {
    case 2:
    case 3:
    case 4:
    case 5:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 30:
    case 31:
    case 32:
    case 33:
    case 34:
    case 36:
    case 41:
    case 43:
    case 47:
    case 49:
    case 51:
    case 52:
    case 53:
    case 54:
    case 55:
    case 56:
    case 57:
    case 58:
    case 73:
    case 74:
    case 75:
    case 85:
    case 86:
    case 94:
    case 97:
    case 99:
    case 140:
    case 143:
    case 144:
    case 145:
    case 146:
    case 147:
    case 148:
    case 149:
    case 150:
    case 151:
    case 152:
    case 153:
    case 154:
    case 156:
    case 160:
    case 161:
    case 166:
    case 167:
    case 168:
    case 171:
    case 172:
    case 173:
    case 174:
    case 176:
    case 177:
    case 178:
    case 179:
    case 180:
    case 184:
    case 185:
    case 186:
    case 187:
    case 188:
    case 189:
    case 190:
    case 191:
    case 192:
    case 193:
    case 194:
    case 195:
    case 196:
    case 197:
    case 198:
    case 199:
    case 200:
    case 201:
    case 202:
    case 203:
    case 204:
    case 205:
    case 206:
    case 207:
    case 208:
    case 209:
    case 213:
    case 214:
    case 215:
    case 216:
    case 218:
    case 221:
    case 222:
    case 223:
    case 224:
    case 225:
    case 229:
    case 230:
    case 231:
    case 232:
    case 233:
    case 234:
    case 235:
    case 236:
    case 237:
    case 238:
    case 239:
    case 240:
    case 241:
        return 1;
    default:
        return 0;
    }
}

static s32 event_commit_cmd_slot(MichEventScriptCtx *self, s32 opcode) {
    if (self->enqueue_enabled == 0) {
        return 0;
    }

    if (event_is_queued_opcode((s16)opcode)) {
        if (self->cmd_count + 1 < EVENT_CMD_QUEUE_CAP) {
            self->cmd_queue[self->cmd_count + 1].opcode = -1;
        }
        self->cmd_count++;
    } else {
        self->cmd_queue[self->cmd_count].opcode = -1;
    }

    if (self->cmd_count >= EVENT_CMD_QUEUE_CAP) {
        scePrintf("Script Error!!  Stack OverFlow!!\n");
    }
    return 0;
}

static const char *event_lookup_tag_name(s16 tag_id) {
    if ((u32)(s32)tag_id >= EVENT_TAG_COUNT) {
        return "NOT_TAG";
    }

    switch (tag_id) {
    case 0: return "ATTACH_MOTION";
    case 1: return "DETACH_MOTION";
    case 2: return "PLAY_MOTION";
    case 3: return "STOP_MOTION";
    case 4: return "PAUSE_MOTION";
    case 5: return "START_MOTION";
    case 6: return "END_MOTION";
    case 7: return "\x94\xF1\x90\x84\x8F\xA7PLAY_NODE_MOTION";
    case 8: return "PLAY_NODE_MOTION2";
    case 9: return "PLAY_CAMERA_MOTION";
    case 10: return "PLAY_CAMERA_MOTION2";
    case 11: return "PAUSE_NODE_MOTION";
    case 20: return "DISP_PFOG";
    case 21: return "SET_PFOG_POS";
    case 22: return "SET_PFOG_ROT";
    case 23: return "MOVE_PFOG";
    case 24: return "SET_PFOG_SPEED";
    case 30: return "SET_CHAR_POS";
    case 31: return "SET_CHAR_ROT";
    case 32: return "MOVE_CHAR";
    case 33: return "VISIBLE_CHAR";
    case 34: return "NPC_CTRLMODE";
    case 35: return "NPC_SET_PASSMOVE";
    case 36: return "NPC_MOVE_FOCUS";
    case 37: return "NPC_SET_FOCUS";
    case 38: return "NPC_SET_POS";
    case 39: return "NPC_SET_DIR";
    case 40: return "NPC_SET_MOT";
    case 41: return "NPC_WARP_FOCUS";
    case 42: return "NPC_CHECK_PASSMOVE";
    case 43: return "NPC_CHECK_POS";
    case 44: return "NPC_SET_STATE";
    case 45: return "NPC_END_TASK";
    case 46: return "CHAR_TURN";
    case 47: return "NPC_RUN_MOVE_FOCUS";
    case 48: return "CHAR_GAZE";
    case 49: return "NPC_FOCUS_MOVE_MODE";
    case 50: return "NPC_CHECK_MOVE_MODE";
    case 51: return "NPC_USER_MOVE_FOCUS";
    case 52: return "NPC_SET_SHOTGUN";
    case 53: return "NPC_RESET_SHOTGUN";
    case 54: return "NPC_CHECK_SHOTGUN";
    case 55: return "NPC_DEFAULT_MOVE";
    case 56: return "NPC_STAY_RIMIT";
    case 57: return "SET_SIGHT";
    case 58: return "NPC_NON_DEFAULT_MOTION";
    case 70: return "PLAY_PCM";
    case 71: return "STOP_PCM";
    case 72: return "PLAY_SE";
    case 73: return "STOP_SE";
    case 74: return "PLAY_SE2";
    case 75: return "STOP_SE2";
    case 77: return "PLAY_VOICE";
    case 79: return "PLAY_BGM_ST";
    case 80: return "STOP_BGM_ST";
    case 81: return "PLAY_BGM_MN";
    case 82: return "STOP_BGM_MN";
    case 84: return "CHECK_VOICE_RANGE";
    case 85: return "SET_VOICE_POS";
    case 86: return "SET_BGM_VOLUME";
    case 90: return "SET_CAMERA_MODE";
    case 91: return "SET_CAMERA_POS";
    case 92: return "SET_CAMERA_ROT";
    case 93: return "START_CAMERA";
    case 94: return "END_CAMERA";
    case 95: return "SET_CAMERA_LOOP";
    case 96: return "SET_CAMERA_HEIGHT";
    case 97: return "RESET_CAMERA";
    case 98: return "SET_ZOOM";
    case 99: return "CHECK_CAMERA_HEIGHT";
    case 100: return "LOAD_CHAR";
    case 101: return "RELEASE_CHAR";
    case 102: return "LOAD_MAP";
    case 103: return "RELEASE_MAP";
    case 104: return "LOAD_MOTION";
    case 105: return "RELEASE_MOTION";
    case 106: return "LOAD_FACE";
    case 107: return "RELEASE_FACE";
    case 108: return "LOAD_CAMERA";
    case 109: return "RELEASE_CAMERA";
    case 110: return "LOAD_SE";
    case 111: return "RELEASE_SE";
    case 112: return "SCR_LOADSCRIPT";
    case 120: return "SET_FOG_COLOR";
    case 121: return "SET_FOG_DIST";
    case 122: return "SET_BG_COLOR";
    case 123: return "SET_PFOG_COLOR";
    case 124: return "SET_LIGHT_COLOR";
    case 125: return "SET_AMBIENT_COLOR";
    case 126: return "START_DFADE";
    case 127: return "SET_DFADE_COLOR";
    case 128: return "SET_DFADE_TIME";
    case 129: return "NEGA_SCREEN";
    case 140: return "OPEN_DOOR";
    case 141: return "ADD_ITEM";
    case 142: return "CHECK_ITEM";
    case 143: return "SET_FLAG";
    case 144: return "CHECK_FLAG";
    case 145: return "PLAY_MOVIE";
    case 146: return "MAKE_ENEMY";
    case 147: return "KILL_ENEMY";
    case 148: return "SET_EVEND";
    case 149: return "DEMO";
    case 150: return "\x94\xF1\x90\x84\x8F\xA7VISIBLE_NODE";
    case 151: return "VISIBLE_NODE2";
    case 152: return "TRICK_EVENT";
    case 153: return "MOVE_MAP";
    case 154: return "VALID_COLLISION";
    case 155: return "CHECK_SKILL";
    case 156: return "MAKE_OUT_ENEMY";
    case 157: return "KILL_OUT_ENEMY";
    case 158: return "SET_RIDE";
    case 159: return "CHECK_RIDE";
    case 160: return "CLEAR_FLAG";
    case 161: return "CLEAR_EVEND";
    case 162: return "OTHERS";
    case 163: return "ZOOM_FOCUS";
    case 164: return "SET_FOCUS";
    case 165: return "ADD_PARTY";
    case 166: return "PAD_MODE";
    case 167: return "SET_MESH_TYPE";
    case 168: return "PLAY_MOTION2";
    case 171: return "VALID_FOCUS";
    case 172: return "EVENT_TIMER";
    case 173: return "END_NODE_MOTION";
    case 174: return "SET_EV_RND";
    case 175: return "SET_GAMEOVER";
    case 176: return "PLAY_EFFECT";
    case 177: return "CHECK_DOOR";
    case 178: return "PLAY_EFFECT2";
    case 179: return "PASS_ENABLE";
    case 180: return "COLSE_HALFDOOR";
    case 181: return "START_PAD_MOTOR1";
    case 182: return "START_PAD_MOTOR2";
    case 183: return "STOP_PAD_MOTOR";
    case 184: return "SET_SCOOP_POINT";
    case 185: return "SET_BRISCOFLAG";
    case 186: return "SET_MONITOR_TYPE";
    case 187: return "CHANGE_PASS_PRIORITY";
    case 188: return "SET_SURVEILLANCE_POS";
    case 189: return "SET_SURVEILLANCE_ANGLE";
    case 190: return "SET_SURVEILLANCE_MODE";
    case 191: return "SET_SURVEILLANCE_POS";
    case 192: return "SET_AREA_ID";
    case 193: return "SET_DEMO_ID";
    case 194: return "SET_GEMO_FLAG";
    case 195: return "VISIBLE_BURIMIKE";
    case 196: return "CHECK_REPORTER2";
    case 197: return "CHECK_KICK2REPO2";
    case 198: return "VISIBLE_REPOMIKE";
    case 199: return "SET_RECMES";
    case 200: return "CHECK_MOVIE_FRAME";
    case 201: return "VALID_KICK";
    case 202: return "VISIBLE_SHADOW";
    case 203: return "ENABLE_SHOT";
    case 204: return "SCR_ATTACH_OBJECT";
    case 205: return "SCR_VISIBLE_OBJECT";
    case 206: return "SCR_DETTACH_OBJECT";
    case 207: return "SCR_KILL_MAN";
    case 208: return "SCR_SET_NEXTMAP";
    case 209: return "SCR_SET_RETRYDATA";
    case 210: return "SCR_CHECK_KICK2BURI";
    case 211: return "SCR_CHECK_KICKPOWER";
    case 213: return "SCR_CHECK_LOCKFRAME";
    case 214: return "CALL_SAVE";
    case 215: return "PLAY_MOVIE2";
    case 216: return "KEY_DOOR";
    case 218: return "MOVE_CHAR_EXT";
    case 219: return "WAIT_MOVE";
    case 220: return "DEMO2";
    case 221: return "SIGHT_FOCUS";
    case 222: return "GET_JOYTOY_CARD";
    case 223: return "SET_GAME_CLEAR";
    case 224: return "GET_GAME_CLEAR";
    case 225: return "IS_ENABLE_JOYTOY_CARD";
    case 228: return "RESET_SCANMODE";
    case 229: return "SET_LOADSCREEN";
    case 230: return "SCR_CHECK_JOYTOYCARD";
    case 231: return "GET_JOYTOY_KEY";
    case 232: return "IS_JOYTOY_KEY";
    case 233: return "SET_JOYTOY_SHOW";
    case 234: return "ADD_JOYTOY_SHOW_COUNT";
    case 235: return "IS_COUNT_JOYTOY_SHOW_COUNT";
    case 236: return "SET_MOVIE_ID";
    case 237: return "CHECK_KICKPOWER2";
    case 238: return "IS_RANDOM_ODD_EVEN";
    case 239: return "KILL_JUSTIN";
    case 240: return "START_RADIO";
    case 241: return "END_RADIO";
    default: return "NOT_TAG";
    }
}

s32 Event_GetOrSetField_001(s32 val_a) {
    /* Tail-forwards sub-object at +0x80 to actor brief-string length helper. */
    (void)val_a;
    return 0;
}

void Event_UpdateHelper_001(void *obj_a) {
    MichEventScriptCtx *self = obj_a;

    self->active_flags[0] = self->saved_flags[0];
    self->active_flags[1] = self->saved_flags[1];
    self->active_flags[2] = self->saved_flags[2];
    self->active_flags[3] = self->saved_flags[3];
}

void Event_UpdateHelper_002(void *obj_a) {
    MichEventScriptCtx *self = obj_a;

    self->saved_flags[0] = self->active_flags[0];
    self->saved_flags[1] = self->active_flags[1];
    self->saved_flags[2] = self->active_flags[2];
    self->saved_flags[3] = self->active_flags[3];
}

void Event_GetOrSetField_002(void) {
}

void Event_UpdateHelper_003(s32 val_a, s32 val_b) {
    MichEventScriptCtx *self = event_unpack_ptr(val_a);

    Event_UpdateHelper_006(self, val_b, -1, -1);
    scePrintf("%s\n", event_lookup_tag_name((s16)val_b));
}

s32 Event_ProcessStep_001(void *obj_a, s32 val_b) {
    MichEventScriptCtx *self = obj_a;
    s16 cmd_id = event_read_s16(self);

    scePrintf("%s  %d\n", event_lookup_tag_name((s16)val_b), cmd_id);
    return Event_UpdateHelper_006(self, val_b, cmd_id, -1);
}

s32 Event_ProcessStep_002(void *obj_a, s32 val_b) {
    MichEventScriptCtx *self = obj_a;
    s16 cmd_id = event_read_s16(self);
    s16 cmd_sub = event_read_s16(self);

    scePrintf("%s  %d  %d\n", event_lookup_tag_name((s16)val_b), cmd_id, cmd_sub);
    return Event_UpdateHelper_006(self, val_b, cmd_id, cmd_sub);
}

s32 Event_ProcessStep_003(void *obj_a, s32 val_b) {
    MichEventScriptCtx *self = obj_a;
    f32 vec[4];

    vec[0] = event_read_f32(self);
    vec[1] = event_read_f32(self);
    vec[2] = event_read_f32(self);
    vec[3] = event_read_f32(self);

    scePrintf(
        "%s  %f  %f  %f  %f\n",
        event_lookup_tag_name((s16)val_b),
        (f64)vec[0],
        (f64)vec[1],
        (f64)vec[2],
        (f64)vec[3]);

    if ((s16)val_b == 0x5C) {
        vec[0] *= EVENT_DEG_TO_RAD_F;
        vec[1] *= EVENT_DEG_TO_RAD_F;
        vec[2] = -(vec[2] * EVENT_DEG_TO_RAD_F);
    }

    return Event_ProcessStep_011(self, val_b, -1, -1, vec);
}

s32 Event_ProcessStep_004(void *obj_a, s32 val_b) {
    MichEventScriptCtx *self = obj_a;
    s16 cmd_id = event_read_s16(self);
    f32 vec[4];

    vec[0] = event_read_f32(self);
    vec[1] = event_read_f32(self);
    vec[2] = event_read_f32(self);
    vec[3] = event_read_f32(self);

    scePrintf(
        "%s  %d  %f  %f  %f  %f\n",
        event_lookup_tag_name((s16)val_b),
        cmd_id,
        (f64)vec[0],
        (f64)vec[1],
        (f64)vec[2],
        (f64)vec[3]);

    return Event_ProcessStep_011(self, val_b, cmd_id, -1, vec);
}

s32 Event_ProcessStep_005(void *obj_a, s32 val_b) {
    MichEventScriptCtx *self = obj_a;
    s16 cmd_id = event_read_s16(self);
    s16 cmd_sub = event_read_s16(self);
    f32 vec[4];

    vec[0] = event_read_f32(self);
    vec[1] = event_read_f32(self);
    vec[2] = event_read_f32(self);
    vec[3] = event_read_f32(self);

    scePrintf(
        "%s  %d  %d  %f  %f  %f  %f\n",
        event_lookup_tag_name((s16)val_b),
        cmd_id,
        cmd_sub,
        (f64)vec[0],
        (f64)vec[1],
        (f64)vec[2],
        (f64)vec[3]);

    return Event_ProcessStep_011(self, val_b, cmd_id, cmd_sub, vec);
}

s32 Event_ProcessStep_006(void *obj_a, s32 val_b) {
    MichEventScriptCtx *self = obj_a;
    s16 cmd_id = event_read_s16(self);
    char tag_buf[10];

    event_read_tag_string(self, tag_buf);
    scePrintf("%s   %d  %s\n", event_lookup_tag_name((s16)val_b), cmd_id, tag_buf);
    return Event_UpdateHelper_006(self, val_b, cmd_id, -1);
}

s32 Event_ProcessStep_007(void *obj_a, s32 val_b) {
    MichEventScriptCtx *self = obj_a;
    s16 cmd_id = event_read_s16(self);
    s16 cmd_sub = event_read_s16(self);
    char tag_buf[10];

    event_read_tag_string(self, tag_buf);
    scePrintf("%s   %d\t%d  %s\n", event_lookup_tag_name((s16)val_b), cmd_id, cmd_sub, tag_buf);
    return Event_UpdateHelper_006(self, val_b, cmd_id, cmd_sub);
}

s32 Event_GetOrSetField_003(void) {
    return event_pack_ptr(&g_EventState_002);
}

s32 Event_GetOrSetField_004(void *obj_a, s32 val_b, s32 val_c) {
    MichEventScriptCtx *self = obj_a;

    self->timer_active = 1;
    self->timer_seconds = val_b;
    self->timer_frames = 0;
    self->timer_target = val_c;
    return 0;
}

s32 Event_UpdateHelper_004(void *obj_a) {
    MichEventScriptCtx *self = obj_a;

    if (self->timer_active == 0) {
        return 0;
    }

    self->timer_frames++;
    if (self->timer_frames < 30) {
        return 0;
    }

    self->timer_frames = 0;
    self->timer_seconds--;
    if (self->timer_seconds > 0) {
        return 0;
    }

    self->timer_active = 0;
    return 1;
}

s32 Event_ProcessStep_008(s32 val_a, s32 val_b, s32 val_c) {
    void *actor_obj = event_unpack_ptr(val_a);
    s32 span = (val_c - val_b) + 1;
    s32 pick;

    Actor_ProcessStep_108(actor_obj);
    pick = rand();
    if (span != 0) {
        pick = val_b + (pick % span);
    } else {
        pick = val_b;
    }
    Actor_ProcessStep_109(actor_obj, (s16)pick);
    return Actor_GetOrSetField_033(actor_obj);
}

s32 Event_ProcessStep_009(s32 val_a, s32 val_b) {
    u8 *base = event_unpack_ptr(val_a);

    Actor_ProcessStep_104(base + 0x80, val_b);
    if (base[0x5F9] != 0) {
        Actor_ProcessStep_104(base + 0x310, val_b);
    }
    Audio_GetOrSetField_016(val_a + 0x610, val_b);
    Audio_GetOrSetField_018(val_a + 0x670, val_b);
    return Audio_GetOrSetField_014(val_a + 0x6D0, val_b);
}

void Event_UpdateHelper_005(s32 val_a, s32 val_b) {
    u8 *base = event_unpack_ptr(val_a);

    Actor_ProcessStep_104(base + 0x80, val_b);
    Audio_GetOrSetField_016(val_a + 0x610, val_b);
    Audio_GetOrSetField_018(val_a + 0x670, val_b);
    Audio_GetOrSetField_014(val_a + 0x6D0, val_b);
}

void Event_ProcessStep_010(void *obj_a, s32 val_b) {
    MichEventScriptCtx *self = obj_a;
    (void)val_b;

    self->cmd_count = 0;
    self->cmd_cursor = 0;
}

s32 Event_UpdateHelper_006(void *obj_a, s32 val_b, s32 val_c, s32 val_d) {
    MichEventScriptCtx *self = obj_a;
    MichEventCmdEntry *entry = &self->cmd_queue[self->cmd_count];

    entry->opcode = (s16)val_b;
    entry->cmd_id = (s16)val_c;
    entry->cmd_sub = (s16)val_d;
    return event_commit_cmd_slot(self, val_b);
}

s32 Event_ProcessStep_011(void *obj_a, s32 val_b, s32 val_c, s32 val_d, void *obj_e) {
    MichEventScriptCtx *self = obj_a;
    MichEventCmdEntry *entry = &self->cmd_queue[self->cmd_count];
    f32 *params = obj_e;

    entry->opcode = (s16)val_b;
    entry->cmd_id = (s16)val_c;
    entry->cmd_sub = (s16)val_d;
    entry->params[0] = params[0];
    entry->params[1] = params[1];
    entry->params[2] = params[2];
    entry->params[3] = params[3];
    return event_commit_cmd_slot(self, val_b);
}

s32 Event_ProcessStep_012(void *obj_a, s32 val_b) {
    MichEventScriptCtx *self = obj_a;
    MichEventCmdEntry *out_cmd = event_unpack_ptr(val_b);

    if (self->cmd_count == 0) {
        return 0;
    }

    Event_UpdateHelper_007(out_cmd, &self->cmd_queue[self->cmd_cursor]);
    self->cmd_cursor++;
    if (self->cmd_cursor >= self->cmd_count) {
        Event_ProcessStep_010(self, 0);
        out_cmd->opcode = -1;
        out_cmd->cmd_id = -1;
        out_cmd->cmd_sub = -1;
    }
    return 1;
}

s32 Event_UpdateHelper_007(void *obj_a, void *obj_b) {
    MichEventCmdEntry *dst = obj_a;
    MichEventCmdEntry *src = obj_b;

    dst->opcode = src->opcode;
    dst->cmd_id = src->cmd_id;
    dst->cmd_sub = src->cmd_sub;
    dst->params[0] = src->params[0];
    dst->params[1] = src->params[1];
    dst->params[2] = src->params[2];
    dst->params[3] = src->params[3];
    return event_pack_ptr(dst);
}

void Event_GetOrSetField_005(void *obj_a) {
    MichEventScriptCtx *self = obj_a;

    self->stack_depth = 0;
}

s32 Event_UpdateHelper_008(void *obj_a, s32 val_b) {
    MichEventScriptCtx *self = obj_a;

    if (self->stack_depth < EVENT_LABEL_STACK_CAP) {
        self->label_stack[self->stack_depth] = (s16)val_b;
        self->stack_depth++;
        return 1;
    }

    scePrintf("Script Error!!  Stack OverFlow!!\n");
    return 0;
}

s32 Event_UpdateHelper_009(void *obj_a, void *obj_b) {
    MichEventScriptCtx *self = obj_a;
    s16 *out_val = obj_b;

    if (self->stack_depth <= 0) {
        return 0;
    }

    self->stack_depth--;
    *out_val = self->label_stack[self->stack_depth];
    return 1;
}

s32 Event_ProcessStep_013(s32 val_a, s32 val_b) {
    (void)val_a;
    return event_pack_ptr(event_lookup_tag_name((s16)val_b));
}

void Event_GetOrSetField_006(void *obj_a) {
    u32 *words = obj_a;

    words[0] = 0;
    words[1] = 0;
    words[2] = 0;
    words[3] = 0;
}

void Event_GetOrSetField_007(void *obj_a) {
    u32 *words = obj_a;

    words[0] = 0;
    words[1] = 0;
    words[2] = 0;
    words[3] = 0;
}

s32 Event_ProcessStep_014(void *obj_a) {
    MichCutsceneSeq *seq = obj_a;

    switch (seq->active_flag) {
    case 0:
        Event_ProcessStep_021(seq);
        break;
    case 1:
        Audio_ProcessStep_001(event_pack_ptr(seq));
        break;
    case 2:
        Audio_UpdateHelper_001(event_pack_ptr(seq));
        break;
    case 3:
        Audio_GetOrSetField_001(event_pack_ptr(seq));
        break;
    case 4:
        break;
    default:
        break;
    }
    return 0;
}

s32 Event_ProcessStep_015(void *obj_a) {
    MichCutsceneSeq *seq = obj_a;
    MichCutsceneCameraCfg *cfg = cutscene_unpack_ptr(seq->camera_cfg);

    switch (cfg->mode_id) {
    case 4:
        seq->seq_mode = 0;
        break;
    case 5:
        seq->seq_mode = 2;
        break;
    case 6:
        seq->seq_mode = 1;
        break;
    default:
        seq->seq_mode = 0;
        scePrintf("HideType = %d  akan!\n", cfg->mode_id);
        break;
    }

    seq->sub_id_a = (cfg->packed_flags >> 3) & 0xFFFFU;
    seq->sub_id_b = (cfg->packed_flags >> 19) & 0xFFU;
    return 0;
}
