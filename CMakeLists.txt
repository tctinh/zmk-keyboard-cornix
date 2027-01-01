if((NOT CONFIG_ZMK_SPLIT) OR CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
  target_include_directories(app PRIVATE include)
  target_sources(app PRIVATE src/behavior_os_key.c)
endif()
