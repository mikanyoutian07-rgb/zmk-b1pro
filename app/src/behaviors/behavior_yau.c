/*
 * Copyright (c) 2026 OpenAI
 * SPDX-License-Identifier: MIT
 *
 * Yau row-column input for Keychron B1 Pro JIS.
 * Emits ordinary roman letters so Microsoft IME's built-in romaji input
 * performs kana conversion. No host-side custom romaji table is required.
 */
#define DT_DRV_COMPAT zmk_behavior_yau

#include <zephyr/device.h>
#include <zephyr/logging/log.h>
#include <drivers/behavior.h>
#include <dt-bindings/zmk/keys.h>
#include <zmk/behavior.h>
#include <zmk/behavior_queue.h>
#include <zmk/keymap.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

enum yau_row {
    ROW_K, ROW_S, ROW_T, ROW_N, ROW_H, ROW_M, ROW_Y,
    ROW_R, ROW_W, ROW_G, ROW_Z, ROW_D, ROW_B, ROW_P,
    ROW_COUNT
};

static int pending_row = -1;

static void queue_key(uint32_t position, uint32_t keycode) {
    const struct zmk_behavior_binding key = {
        .behavior_dev = "KEY_PRESS",
        .param1 = keycode,
        .param2 = 0,
    };
    int ret = zmk_behavior_queue_add(position, key, true, 5);
    if (ret < 0) {
        LOG_ERR("Yau key press queue failed: %d", ret);
        return;
    }
    ret = zmk_behavior_queue_add(position, key, false, 5);
    if (ret < 0) {
        LOG_ERR("Yau key release queue failed: %d", ret);
    }
}

static uint32_t ascii_keycode(char c) {
    switch (c) {
    case 'a': return A; case 'b': return B; case 'c': return C;
    case 'd': return D; case 'e': return E; case 'f': return F;
    case 'g': return G; case 'h': return H; case 'i': return I;
    case 'j': return J; case 'k': return K; case 'l': return L;
    case 'm': return M; case 'n': return N; case 'o': return O;
    case 'p': return P; case 'q': return Q; case 'r': return R;
    case 's': return S; case 't': return T; case 'u': return U;
    case 'v': return V; case 'w': return W; case 'x': return X;
    case 'y': return Y; case 'z': return Z;
    case '0': return N0; case '1': return N1; case '2': return N2;
    case '3': return N3; case '4': return N4; case '5': return N5;
    case '6': return N6; case '7': return N7; case '8': return N8;
    case '9': return N9;
    case ',': return COMMA; case '.': return DOT; case '-': return MINUS;
    case '/': return FSLH; case '[': return RBKT; case ']': return NUHS;
    case '{': return LS(RBKT); case '}': return LS(NUHS);
    case '(': return LS(N9); case ')': return LS(N0);
    case '!': return LS(N1); case '?': return LS(FSLH);
    case '%': return LS(N5); case '~': return LS(EQUAL);
    default: return 0;
    }
}

static void queue_text(uint32_t position, const char *text) {
    for (const char *p = text; *p; ++p) {
        uint32_t keycode = ascii_keycode(*p);
        if (keycode) {
            queue_key(position, keycode);
        } else {
            LOG_WRN("Unsupported Yau output character: 0x%02x", (unsigned char)*p);
        }
    }
}

static const char *const syllables[ROW_COUNT][5] = {
    {"ka", "ki", "ku", "ke", "ko"},
    {"sa", "shi", "su", "se", "so"},
    {"ta", "chi", "tsu", "te", "to"},
    {"na", "ni", "nu", "ne", "no"},
    {"ha", "hi", "fu", "he", "ho"},
    {"ma", "mi", "mu", "me", "mo"},
    {"ya", "!", "yu", "?", "yo"},
    {"ra", "ri", "ru", "re", "ro"},
    {"wa", "wyi", "uxinn", "wye", "wo"},
    {"ga", "gi", "gu", "ge", "go"},
    {"za", "ji", "zu", "ze", "zo"},
    {"da", "di", "du", "de", "do"},
    {"ba", "bi", "bu", "be", "bo"},
    {"pa", "pi", "pu", "pe", "po"},
};

static const char *const yoon[ROW_COUNT][3] = {
    {"kya", "kyu", "kyo"},
    {"sha", "shu", "sho"},
    {"cha", "chu", "cho"},
    {"nya", "nyu", "nyo"},
    {"hya", "hyu", "hyo"},
    {"mya", "myu", "myo"},
    {"~", "/", "%"},
    {"rya", "ryu", "ryo"},
    {"wann", "uxenn", "uxonn"},
    {"gya", "gyu", "gyo"},
    {"ja", "ju", "jo"},
    {"dya", "dhu", "dyo"},
    {"bya", "byu", "byo"},
    {"pya", "pyu", "pyo"},
};

static const char *const extended[ROW_COUNT][5] = {
    {"kuxa", "kuxi", "kuxu", "kuxe", "kuxo"},
    {NULL, "suxi", NULL, "she", NULL},
    {"tsa", "thi", "twu", "che", "tso"},
    {"1", "2", "3", "4", "5"},
    {"fa", "fi", "fyu", "fe", "fo"},
    {"[", "{", "(", "[", "{"},
    {"]", "}", ")", "]", "}"},
    {"6", "7", "8", "9", "0"},
    {"uxa", "uxi", "xwa", "uxe", "uxo"},
    {"guxa", "guxi", "guxu", "guxe", "guxo"},
    {NULL, "zuxi", NULL, "je", NULL},
    {"duxa", "dhi", "dwu", "dye", "duxo"},
    {"vuxa", "vuxi", "vu", "vuxe", "vuxo"},
    {"pann", "pinn", "punn", "penn", "ponn"},
};

static void emit_row_column(uint32_t position, int row, int column) {
    if (row < 0 || row >= ROW_COUNT || column < 0 || column > 4) {
        return;
    }
    queue_text(position, syllables[row][column]);
}

static void emit_standalone(uint32_t position, uint32_t code) {
    switch (code) {
    case 1: queue_text(position, "a"); break;
    case 2: queue_text(position, "i"); break;
    case 3: queue_text(position, "u"); break;
    case 4: queue_text(position, "e"); break;
    case 5: queue_text(position, "o"); break;
    case 30: queue_text(position, "xa"); break;
    case 31: queue_text(position, "xi"); break;
    case 32: queue_text(position, "xu"); break;
    case 33: queue_text(position, "xe"); break;
    case 34: queue_text(position, "xo"); break;
    case 35: queue_text(position, "xya"); break;
    case 36: queue_text(position, "xyu"); break;
    case 37: queue_text(position, "xyo"); break;
    case 38: queue_text(position, "xtu"); break;
    case 39: queue_text(position, "nn"); break;
    case 40: queue_key(position, COMMA); break;
    case 41: queue_key(position, DOT); break;
    case 42: queue_key(position, INT1); break;
    case 43: queue_key(position, RBKT); break;
    case 44: queue_key(position, NUHS); break;
    case 45: queue_key(position, MINUS); break;
    case 46: queue_key(position, LS(EQUAL)); break;
    case 50: queue_key(position, SPACE); break;
    case 51: queue_key(position, BSPC); break;
    case 52: queue_key(position, RET); break;
    case 53: queue_key(position, TAB); break;
    case 54: queue_key(position, ESC); break;
    case 60: queue_key(position, N0); break;
    case 61: queue_key(position, N1); break;
    case 62: queue_key(position, N2); break;
    case 63: queue_key(position, N3); break;
    case 64: queue_key(position, N4); break;
    case 65: queue_key(position, N5); break;
    case 66: queue_key(position, N6); break;
    case 67: queue_key(position, N7); break;
    case 68: queue_key(position, N8); break;
    case 69: queue_key(position, N9); break;
    default: break;
    }
}

static void flush_pending(uint32_t position) {
    if (pending_row >= 0) {
        emit_row_column(position, pending_row, 0);
        pending_row = -1;
    }
}

static bool is_row(uint32_t code) {
    return code >= 10 && code <= 23;
}

static int row_from_code(uint32_t code) {
    return is_row(code) ? (int)(code - 10) : -1;
}

static void emit_row_special(uint32_t position, int row, uint32_t code) {
    if (code == 35 || code == 36 || code == 37) {
        queue_text(position, yoon[row][code - 35]);
        return;
    }
    if (code >= 30 && code <= 34) {
        const char *value = extended[row][code - 30];
        if (value) {
            queue_text(position, value);
        } else {
            emit_row_column(position, row, 0);
            emit_standalone(position, code);
        }
        return;
    }
    if (code == 39) {
        emit_row_column(position, row, 0);
        queue_text(position, "nn");
        return;
    }
    if (code == 38) {
        emit_row_column(position, row, 0);
        queue_text(position, "xtu");
        return;
    }
    emit_row_column(position, row, 0);
    emit_standalone(position, code);
}

static int behavior_yau_init(const struct device *dev) { return 0; }

static int on_yau_pressed(struct zmk_behavior_binding *binding,
                          struct zmk_behavior_binding_event event) {
    uint32_t code = binding->param1;
    int row = row_from_code(code);

    if (code == 80) {
        pending_row = -1;
        queue_key(event.position, INT2);
        zmk_keymap_layer_activate(6);
        return 0;
    }
    if (code == 81) {
        flush_pending(event.position);
        queue_key(event.position, INT5);
        zmk_keymap_layer_deactivate(6);
        return 0;
    }

    if (row >= 0) {
        if (pending_row >= 0) {
            emit_row_column(event.position, pending_row, 0);
        }
        pending_row = row;
        return 0;
    }

    if (code >= 1 && code <= 5) {
        if (pending_row >= 0) {
            emit_row_column(event.position, pending_row, (int)code - 1);
            pending_row = -1;
        } else {
            emit_standalone(event.position, code);
        }
        return 0;
    }

    if (code == 51 && pending_row >= 0) {
        pending_row = -1;
        return 0;
    }

    if (pending_row >= 0) {
        int old_row = pending_row;
        pending_row = -1;
        if ((code >= 30 && code <= 39)) {
            emit_row_special(event.position, old_row, code);
            return 0;
        }
        emit_row_column(event.position, old_row, 0);
    }
    emit_standalone(event.position, code);
    return 0;
}

static int on_yau_released(struct zmk_behavior_binding *binding,
                           struct zmk_behavior_binding_event event) {
    return 0;
}

static const struct behavior_driver_api behavior_yau_driver_api = {
    .binding_pressed = on_yau_pressed,
    .binding_released = on_yau_released,
};

#define YAU_INST(n) \
    DEVICE_DT_INST_DEFINE(n, behavior_yau_init, NULL, NULL, NULL, APPLICATION, \
                          CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &behavior_yau_driver_api);

DT_INST_FOREACH_STATUS_OKAY(YAU_INST)
