/*
 * Copyright (c) 2026 OpenAI
 * SPDX-License-Identifier: MIT
 *
 * Yau consonant input. A consonant key stores a pending consonant.
 * The keycode listener combines it with ordinary key presses, including
 * key presses emitted by Launcher macros, so vowels remain normal/editable.
 */
#define DT_DRV_COMPAT zmk_behavior_yau

#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <drivers/behavior.h>
#include <dt-bindings/zmk/keys.h>
#include <dt-bindings/zmk/hid_usage_pages.h>
#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/hid.h>
#include <zmk/events/keycode_state_changed.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

enum yau_row {
    ROW_K, ROW_S, ROW_T, ROW_N, ROW_H, ROW_M, ROW_Y,
    ROW_R, ROW_W, ROW_G, ROW_Z, ROW_D, ROW_B, ROW_P,
    ROW_COUNT
};

static const char row_prefix[ROW_COUNT] = {
    'k', 's', 't', 'n', 'h', 'm', 'y',
    'r', 'w', 'g', 'z', 'd', 'b', 'p'
};

static int pending_row = -1;
static bool pending_yoon = false;
static bool swallowed_release[256];

static int yau_listener(const zmk_event_t *eh);

ZMK_LISTENER(yau_listener, yau_listener);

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
    default: return 0;
    }
}

/*
 * Re-raise generated letters after this listener. This lets the normal HID
 * listener handle them without recursively feeding them back into Yau.
 */
static void emit_char_raw(char c, int64_t timestamp) {
    uint32_t code = ascii_keycode(c);
    if (!code) {
        return;
    }
    ZMK_EVENT_RAISE_AFTER(
        zmk_keycode_state_changed_from_encoded(code, true, timestamp), yau_listener);
    k_msleep(5);
    ZMK_EVENT_RAISE_AFTER(
        zmk_keycode_state_changed_from_encoded(code, false, timestamp), yau_listener);
    k_msleep(5);
}

static void emit_text(const char *text, int64_t timestamp) {
    /* Keep the whole romaji sequence lowercase even if Shift is held by a macro. */
    zmk_hid_masked_modifiers_set(MOD_LSFT | MOD_RSFT);
    for (const char *p = text; *p; p++) {
        emit_char_raw(*p, timestamp);
    }
    zmk_hid_masked_modifiers_clear();
}

static void emit_pending_prefix(int64_t timestamp) {
    if (pending_row < 0) {
        return;
    }
    char text[3] = {row_prefix[pending_row], pending_yoon ? 'y' : '\0', '\0'};
    emit_text(text, timestamp);
    pending_row = -1;
    pending_yoon = false;
}

static char vowel_for_keycode(uint32_t keycode) {
    switch (keycode) {
    case HID_USAGE_KEY_KEYBOARD_A: return 'a';
    case HID_USAGE_KEY_KEYBOARD_I: return 'i';
    case HID_USAGE_KEY_KEYBOARD_U: return 'u';
    case HID_USAGE_KEY_KEYBOARD_E: return 'e';
    case HID_USAGE_KEY_KEYBOARD_O: return 'o';
    default: return 0;
    }
}

static int yau_listener(const zmk_event_t *eh) {
    const struct zmk_keycode_state_changed *ev = as_zmk_keycode_state_changed(eh);
    if (!ev) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    if (ev->usage_page != HID_USAGE_KEY || ev->keycode > 0xFF) {
        if (ev->state && pending_row >= 0) {
            emit_pending_prefix(ev->timestamp);
        }
        return ZMK_EV_EVENT_BUBBLE;
    }

    uint8_t code = (uint8_t)ev->keycode;

    /* Release events for source keys whose presses were consumed above. */
    if (!ev->state) {
        if (swallowed_release[code]) {
            swallowed_release[code] = false;
            return ZMK_EV_EVENT_HANDLED;
        }
        return ZMK_EV_EVENT_BUBBLE;
    }

    if (pending_row < 0) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    /*
     * Launcher text macros send uppercase letters as separate Shift-down /
     * Shift-up events. Keep the pending consonant through those events so a
     * macro with content "YO" can still produce "kyo".
     */
    if (code == HID_USAGE_KEY_KEYBOARD_LEFTSHIFT ||
        code == HID_USAGE_KEY_KEYBOARD_RIGHTSHIFT) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    /* Shift alone is harmless for romaji; Ctrl/Alt/GUI commands flush it. */
    zmk_mod_flags_t active_modifiers = zmk_hid_get_explicit_mods();
    if (((ev->implicit_modifiers | ev->explicit_modifiers | active_modifiers) &
         (uint8_t)~(MOD_LSFT | MOD_RSFT)) != 0) {
        emit_pending_prefix(ev->timestamp);
        return ZMK_EV_EVENT_BUBBLE;
    }

    char vowel = vowel_for_keycode(code);
    if (vowel) {
        char text[4] = {row_prefix[pending_row], pending_yoon ? 'y' : vowel,
                        pending_yoon ? vowel : '\0', '\0'};
        emit_text(text, ev->timestamp);
        pending_row = -1;
        pending_yoon = false;
        swallowed_release[code] = true;
        return ZMK_EV_EVENT_HANDLED;
    }

    /* Y followed by a vowel forms a yoon sequence, e.g. K + Launcher macro YO = kyo. */
    if (code == HID_USAGE_KEY_KEYBOARD_Y) {
        pending_yoon = true;
        swallowed_release[code] = true;
        return ZMK_EV_EVENT_HANDLED;
    }

    emit_pending_prefix(ev->timestamp);
    return ZMK_EV_EVENT_BUBBLE;
}

static int behavior_yau_init(const struct device *dev) {
    return 0;
}

static int on_yau_pressed(struct zmk_behavior_binding *binding,
                          struct zmk_behavior_binding_event event) {
    uint32_t code = binding->param1;
    if (code < 10 || code > 23) {
        return 0;
    }

    int new_row = (int)(code - 10);

    if (pending_row >= 0) {
        if (pending_row == new_row) {
            /*
             * Repeating the same consonant creates the user's requested
             * "ka + pending k" sequence: K, K, I -> kaki.
             * Emit the first consonant with "a", then keep the second K
             * pending so the following vowel completes it.
             */
            char repeated[3] = {row_prefix[pending_row], 'a', '\0'};
            emit_text(repeated, event.timestamp);
            pending_row = new_row;
            pending_yoon = false;
            return 0;
        }

        emit_pending_prefix(event.timestamp);
    }

    pending_row = new_row;
    pending_yoon = false;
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

ZMK_SUBSCRIPTION(yau_listener, zmk_keycode_state_changed);
