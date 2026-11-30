# 接続先 OS で割当を切り替える behavior（REQ-195）と、Windows 接続時のスクロール反転（REQ-210）、
# Mac 接続時だけの速度調整（REQ-219）。
# キーマップとトラックパッドの listener を持つ側（split の central＝右手）だけで使う。
if ((NOT CONFIG_ZMK_SPLIT) OR CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
  target_include_directories(app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
  target_sources_ifdef(CONFIG_ZMK_BEHAVIOR_OS_MORPH app PRIVATE src/behaviors/behavior_os_morph.c)
  target_sources_ifdef(CONFIG_LALAPAD_OS_SCROLL_INVERT app PRIVATE src/pointing/input_processor_os_scroll_invert.c)
  target_sources_ifdef(CONFIG_LALAPAD_OS_MAC_SCALER app PRIVATE src/pointing/input_processor_os_mac_scaler.c)
endif()
