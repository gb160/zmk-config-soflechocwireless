# Custom code built into the firmware (this repo is also a ZMK module,
# see zephyr/module.yml).
target_sources_ifdef(CONFIG_ZMK_RGB_IDLE_POWER_CUT app PRIVATE src/rgb_idle_power_cut.c)
