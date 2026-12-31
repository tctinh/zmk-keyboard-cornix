# Frame around the shift symbol on the dongle screen while auto shift is on.
if(CONFIG_ZMK_DISPLAY)
  zephyr_library()
  zephyr_library_include_directories(${ZEPHYR_LVGL_MODULE_DIR} ${ZEPHYR_BASE}/lib/gui/lvgl/ ${CMAKE_SOURCE_DIR}/include)
  zephyr_library_sources(autoshift_icon.c)
endif()
