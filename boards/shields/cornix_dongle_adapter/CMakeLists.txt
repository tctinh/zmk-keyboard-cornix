# Extras for the dongle screen: a frame around the shift symbol while auto shift
# is on, and a cat animation for each layer.
if(CONFIG_ZMK_DISPLAY)
  zephyr_library()
  zephyr_library_include_directories(${ZEPHYR_LVGL_MODULE_DIR} ${ZEPHYR_BASE}/lib/gui/lvgl/ ${CMAKE_SOURCE_DIR}/include)
  zephyr_library_sources(autoshift_icon.c cat_scenes.c dongle_cat.c)
endif()
