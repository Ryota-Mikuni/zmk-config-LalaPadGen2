/*
 * os-scroll-invert: 接続先が Windows のときだけスクロールの向きを反転する input processor（REQ-210）
 *
 * Mac はナチュラルスクロールで向きが OS 側で反転されるため、同じ指の動きでも Windows では
 * 逆向きに動く。Windows 接続のあいだだけ REL_WHEEL（縦）と REL_HWHEEL（横）の符号を反転し、
 * Mac での操作感に揃える。接続先の判定は os-morph と同じ（lalapad_os_is_windows()）。
 *
 * ピンチ（2本指の開閉）も ZMK には REL_WHEEL として届き、修飾キー（Mac ⌘ / Windows Ctrl）と
 * 組み合わせて拡大縮小に使っている。拡大縮小の向きは変えないため、ピンチ中
 * （INPUT_BTN_7 が押されてから離されるまで）の REL_WHEEL は反転しない。
 * そのため、この processor は INPUT_BTN_7 を消費する trackpad_key_behaviors より前に置く。
 * ピンチ中かどうかは listener ごと（右手・左手のトラックパッドごと）に覚える。
 */

#define DT_DRV_COMPAT lalapad_input_processor_os_scroll_invert

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/input/input.h>
#include <drivers/input_processor.h>
#include <zephyr/logging/log.h>
#include <lalapad/os_detect.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

#define OS_SCROLL_INVERT_MAX_LISTENERS 8

struct os_scroll_invert_data {
    bool pinching[OS_SCROLL_INVERT_MAX_LISTENERS];
};

static int os_scroll_invert_handle_event(const struct device *dev, struct input_event *event,
                                         uint32_t param1, uint32_t param2,
                                         struct zmk_input_processor_state *state) {
    struct os_scroll_invert_data *data = dev->data;
    const uint8_t idx = state ? state->input_device_index : 0;
    const bool idx_ok = idx < OS_SCROLL_INVERT_MAX_LISTENERS;

    if (event->type == INPUT_EV_KEY && event->code == INPUT_BTN_7) {
        if (idx_ok) {
            data->pinching[idx] = (event->value != 0);
        }
        return ZMK_INPUT_PROC_CONTINUE;
    }

    if (event->type != INPUT_EV_REL) {
        return ZMK_INPUT_PROC_CONTINUE;
    }

    bool invert = false;
    if (event->code == INPUT_REL_WHEEL) {
        invert = IS_ENABLED(CONFIG_LALAPAD_OS_SCROLL_INVERT_VERTICAL) &&
                 !(idx_ok && data->pinching[idx]);
    } else if (event->code == INPUT_REL_HWHEEL) {
        invert = IS_ENABLED(CONFIG_LALAPAD_OS_SCROLL_INVERT_HORIZONTAL);
    }

    if (invert && lalapad_os_is_windows()) {
        event->value = -event->value;
    }

    return ZMK_INPUT_PROC_CONTINUE;
}

static struct zmk_input_processor_driver_api os_scroll_invert_driver_api = {
    .handle_event = os_scroll_invert_handle_event,
};

#define OS_SCROLL_INVERT_INST(n)                                                                   \
    static struct os_scroll_invert_data os_scroll_invert_data_##n = {};                            \
    DEVICE_DT_INST_DEFINE(n, NULL, NULL, &os_scroll_invert_data_##n, NULL, POST_KERNEL,            \
                          CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &os_scroll_invert_driver_api);

DT_INST_FOREACH_STATUS_OKAY(OS_SCROLL_INVERT_INST)

#endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */
