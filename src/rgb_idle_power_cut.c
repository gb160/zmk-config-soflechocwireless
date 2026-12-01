/*
 * Turn the LEDs off while the keyboard is idle by cutting their power pin
 * directly, bypassing the ext-power driver so no "off" state is ever saved.
 * The underglow animation keeps running, so the LEDs pick up where they left
 * off as soon as power returns on the next keypress. Deep sleep is handled by
 * ZMK as normal (it cuts the same power and the board resets on wake).
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>

#include <drivers/ext_power.h>
#include <zmk/activity.h>
#include <zmk/event_manager.h>
#include <zmk/events/activity_state_changed.h>

LOG_MODULE_REGISTER(rgb_idle_power_cut, CONFIG_ZMK_LOG_LEVEL);

#define EXT_POWER_NODE DT_INST(0, zmk_ext_power_generic)

BUILD_ASSERT(DT_NODE_EXISTS(EXT_POWER_NODE), "No zmk,ext-power-generic node found");

static const struct device *const ext_power = DEVICE_DT_GET(EXT_POWER_NODE);

static const struct gpio_dt_spec control_pins[] = {
    DT_FOREACH_PROP_ELEM_SEP(EXT_POWER_NODE, control_gpios, GPIO_DT_SPEC_GET_BY_IDX, (, ))};

static bool power_cut = false;

static void set_control_pins(int value) {
    for (size_t i = 0; i < ARRAY_SIZE(control_pins); i++) {
        if (gpio_pin_set_dt(&control_pins[i], value)) {
            LOG_WRN("Failed to set LED power pin %d", (int)i);
        }
    }
}

static int rgb_idle_power_cut_listener(const zmk_event_t *eh) {
    const struct zmk_activity_state_changed *ev = as_zmk_activity_state_changed(eh);
    if (ev == NULL || !device_is_ready(ext_power)) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    switch (ev->state) {
    case ZMK_ACTIVITY_IDLE:
        /* Only act if the LEDs are actually powered (i.e. the user has them on). */
        if (!power_cut && ext_power_get(ext_power) > 0) {
            LOG_DBG("Idle: cutting LED power");
            set_control_pins(0);
            power_cut = true;
        }
        break;
    case ZMK_ACTIVITY_ACTIVE:
        if (power_cut) {
            /* Restore only if nothing turned ext power off in the meantime. */
            if (ext_power_get(ext_power) > 0) {
                LOG_DBG("Active: restoring LED power");
                set_control_pins(1);
            }
            power_cut = false;
        }
        break;
    default:
        /* ZMK_ACTIVITY_SLEEP: ZMK suspends ext power itself before deep sleep. */
        break;
    }

    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(rgb_idle_power_cut, rgb_idle_power_cut_listener);
ZMK_SUBSCRIPTION(rgb_idle_power_cut, zmk_activity_state_changed);
