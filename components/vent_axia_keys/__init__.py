"""Vent-Axia Sentinel Kinetic: records what the wired remote sends and, if forward_to is set, hands it on to the MVHR.

With forward_to it can also press the four panel buttons for Home Assistant."""
import esphome.codegen as cg
from esphome.components import button, text_sensor, uart
import esphome.config_validation as cv
from esphome.const import CONF_ID

DEPENDENCIES = ["uart"]
AUTO_LOAD = ["button", "text_sensor"]

ns = cg.esphome_ns.namespace("vent_axia_keys")
VentAxiaKeys = ns.class_("VentAxiaKeys", cg.Component, uart.UARTDevice)
KeyButton = ns.class_("KeyButton", button.Button)

CONF_LAST_PRESS = "last_press"
CONF_FORWARD_TO = "forward_to"
BUTTONS = {"boost": 0x08, "down": 0x01, "up": 0x02, "set": 0x04}  # read from this panel, 27 Dec 2026


def _buttons_need_forward(config):
    if any(k in config for k in BUTTONS) and CONF_FORWARD_TO not in config:
        raise cv.Invalid("buttons need forward_to")
    return config


CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(VentAxiaKeys),
            cv.Required(CONF_LAST_PRESS): text_sensor.text_sensor_schema(),
            cv.Optional(CONF_FORWARD_TO): cv.use_id(uart.UARTComponent),
            **{cv.Optional(k): button.button_schema(KeyButton) for k in BUTTONS},
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(uart.UART_DEVICE_SCHEMA),
    _buttons_need_forward,
)

FINAL_VALIDATE_SCHEMA = uart.final_validate_device_schema(
    "vent_axia_keys", baud_rate=9600, require_rx=True, data_bits=8, parity="NONE", stop_bits=1
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)
    if CONF_FORWARD_TO in config:
        cg.add(var.set_forward_to(await cg.get_variable(config[CONF_FORWARD_TO])))
    cg.add(var.set_last_press(await text_sensor.new_text_sensor(config[CONF_LAST_PRESS])))
    for name, key in BUTTONS.items():
        if name in config:
            btn = await button.new_button(config[name])
            cg.add(btn.setup_key(var, key))
