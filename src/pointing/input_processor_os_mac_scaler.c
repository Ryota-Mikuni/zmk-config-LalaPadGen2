/*
 * os-mac-scaler: 接続先が Mac のときだけ移動量を param1/param2 倍にする input processor（REQ-219）
 *
 * 同じ倍率でも、Mac に接続するとカーソル移動・スクロールが Windows より速く感じられる
 * （2026-11-30 稜太の実機フィードバック）。Windows 側の倍率は変えず、Mac 接続のあいだだけ
 * さらに掛け算・割り算する。接続先の判定は os-morph と同じ（lalapad_os_is_windows()）。
 *
 * 割り算の余りは listener ごと・コードごとに持ち越すので、ゆっくり動かしても動きが消えない。
 * skip-pinch を付けたノードは、ピンチ中（INPUT_BTN_7 が押されてから離されるまで）の
 * REL_WHEEL を変えない（拡大縮小の効き方は Mac でもこれまでどおり）。BTN_7 を見るため、
 * INPUT_BTN_7 を消費する trackpad_key_behaviors より前に置く。
 */

#define DT_DRV_COMPAT lalapad_input_processor_os_mac_scaler

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/input/input.h>
#include <drivers/input_processor.h>
#include <zephyr/logging/log.h>
#include <lalapad/os_detect.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

#define OS_MAC_SCALER_MAX_LISTENERS 8
#define OS_MAC_SCALER_MAX_CODES 4

struct os_mac_scaler_config {
    uint8_t type;
    bool skip_pinch;
    size_t codes_len;
    uint16_t codes[OS_MAC_SCALER_MAX_CODES];
};

struct os_mac_scaler_data {
    bool pinching[OS_MAC_SCALER_MAX_LISTENERS];
    int32_t remainders[OS_MAC_SCALER_MAX_LISTENERS][OS_MAC_SCALER_MAX_CODES];
};

static int os_mac_scaler_code_index(const struct os_mac_scaler_config *cfg, uint16_t code) {
    for (size_t i = 0; i < cfg->codes_len; i++) {
        if (cfg->codes[i] == code) {
            return (int)i;
        }
    }
    return -1;
}

static int os_mac_scaler_handle_event(const struct device *dev, struct input_event *event,
                                      uint32_t param1, uint32_t param2,
                                      struct zmk_input_processor_state *state) {
    const struct os_mac_scaler_config *cfg = dev->config;
    struct os_mac_scaler_data *data = dev->data;
    const uint8_t idx = state ? state->input_device_index : 0;
    const bool idx_ok = idx < OS_MAC_SCALER_MAX_LISTENERS;

    if (cfg->skip_pinch && event->type == INPUT_EV_KEY && event->code == INPUT_BTN_7) {
        if (idx_ok) {
            data->pinching[idx] = (event->value != 0);
        }
        return ZMK_INPUT_PROC_CONTINUE;
    }

    if (event->type != cfg->type) {
        return ZMK_INPUT_PROC_CONTINUE;
    }

    const int code_idx = os_mac_scaler_code_index(cfg, event->code);
    if (code_idx < 0) {
        return ZMK_INPUT_PROC_CONTINUE;
    }

    if (cfg->skip_pinch && event->code == INPUT_REL_WHEEL && idx_ok && data->pinching[idx]) {
        return ZMK_INPUT_PROC_CONTINUE;
    }

    if (param2 == 0 || lalapad_os_is_windows()) {
        return ZMK_INPUT_PROC_CONTINUE;
    }

    int32_t value = (int32_t)event->value * (int32_t)param1;
    if (idx_ok) {
        value += data->remainders[idx][code_idx];
    }
    const int32_t scaled = value / (int32_t)param2;
    if (idx_ok) {
        data->remainders[idx][code_idx] = value - scaled * (int32_t)param2;
    }
    event->value = scaled;

    return ZMK_INPUT_PROC_CONTINUE;
}

static struct zmk_input_processor_driver_api os_mac_scaler_driver_api = {
    .handle_event = os_mac_scaler_handle_event,
};

#define OS_MAC_SCALER_INST(n)                                                                      \
    BUILD_ASSERT(DT_INST_PROP_LEN(n, codes) <= OS_MAC_SCALER_MAX_CODES,                            \
                 "os-mac-scaler: too many codes");                                                 \
    static struct os_mac_scaler_data os_mac_scaler_data_##n = {};                                  \
    static const struct os_mac_scaler_config os_mac_scaler_config_##n = {                          \
        .type = DT_INST_PROP(n, type),                                                             \
        .skip_pinch = DT_INST_PROP(n, skip_pinch),                                                 \
        .codes_len = DT_INST_PROP_LEN(n, codes),                                                   \
        .codes = DT_INST_PROP(n, codes),                                                           \
    };                                                                                             \
    DEVICE_DT_INST_DEFINE(n, NULL, NULL, &os_mac_scaler_data_##n, &os_mac_scaler_config_##n,       \
                          POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,                        \
                          &os_mac_scaler_driver_api);

DT_INST_FOREACH_STATUS_OKAY(OS_MAC_SCALER_INST)

#endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */
