/*
 * 接続先 OS の判定（REQ-195・REQ-210）。実装は src/behaviors/behavior_os_morph.c。
 *   USB（HID として認識）→ Windows（CONFIG_ZMK_BEHAVIOR_OS_MORPH_USB_IS_WINDOWS）
 *   Bluetooth で接続中、かつプロファイルが CONFIG_ZMK_BEHAVIOR_OS_MORPH_WIN_PROFILES に含まれる → Windows
 *   それ以外（BT 1〜3、未接続）→ Mac
 */
#pragma once

#include <stdbool.h>

bool lalapad_os_is_windows(void);
