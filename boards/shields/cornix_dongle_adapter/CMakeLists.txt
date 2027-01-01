# Extras for the dongle screen: a frame around the shift symbol while auto shift
# is on, and a cat animation for each layer.
if(CONFIG_ZMK_DISPLAY)
  zephyr_library()
  zephyr_library_include_directories(${ZEPHYR_LVGL_MODULE_DIR} ${ZEPHYR_BASE}/lib/gui/lvgl/ ${CMAKE_SOURCE_DIR}/include)
  zephyr_library_include_directories(../../../include)
  zephyr_library_sources(autoshift_icon.c cat_scenes.c dongle_cat.c linux_icons.c)
endif()

zephyr_library_named(cornix_number_mode)
zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
zephyr_library_sources(number_mode.c)

if(CONFIG_ZMK_SPLIT_PERIPHERAL_HID_INDICATORS)
  zephyr_library_named(cornix_lang_sync)
  zephyr_library_include_directories(${CMAKE_SOURCE_DIR}/include)
  zephyr_library_sources(lang_sync.c)
  zephyr_link_libraries(-Wl,--wrap=zmk_split_central_update_hid_indicator)
endif()
