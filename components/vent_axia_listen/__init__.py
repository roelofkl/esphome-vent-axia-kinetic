"""Vent-Axia Sentinel Kinetic, listen only: reads the display text the MVHR sends to its wired remote."""
import esphome.codegen as cg
from esphome.components import binary_sensor, sensor, text_sensor, uart
import esphome.config_validation as cv
from esphome.const import (
    CONF_ID,
    DEVICE_CLASS_CONNECTIVITY,
    ENTITY_CATEGORY_DIAGNOSTIC,
    STATE_CLASS_MEASUREMENT,
    UNIT_PERCENT,
    UNIT_SECOND,
)

DEPENDENCIES = ["uart"]
AUTO_LOAD = ["binary_sensor", "sensor", "text_sensor"]

ns = cg.esphome_ns.namespace("vent_axia_listen")
VentAxiaListen = ns.class_("VentAxiaListen", cg.Component, uart.UARTDevice)

CONF_LINE_1 = "line_1"
CONF_LINE_2 = "line_2"
CONF_AIRFLOW = "airflow"
CONF_CONNECTED = "connected"
CONF_LAST_PAUSE = "last_pause"
CONF_UNREAD = "unread"

CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(VentAxiaListen),
            cv.Optional(CONF_LINE_1): text_sensor.text_sensor_schema(),
            cv.Optional(CONF_LINE_2): text_sensor.text_sensor_schema(),
            cv.Optional(CONF_AIRFLOW): sensor.sensor_schema(
                unit_of_measurement=UNIT_PERCENT,
                accuracy_decimals=0,
                state_class=STATE_CLASS_MEASUREMENT,
            ),
            cv.Optional(CONF_UNREAD): text_sensor.text_sensor_schema(
                entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
            ),
            cv.Optional(CONF_LAST_PAUSE): sensor.sensor_schema(
                unit_of_measurement=UNIT_SECOND,
                accuracy_decimals=1,
                entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
            ),
            cv.Optional(CONF_CONNECTED): binary_sensor.binary_sensor_schema(
                device_class=DEVICE_CLASS_CONNECTIVITY,
                entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
            ),
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(uart.UART_DEVICE_SCHEMA)
)

FINAL_VALIDATE_SCHEMA = uart.final_validate_device_schema(
    "vent_axia_listen", baud_rate=9600, require_rx=True, data_bits=8, parity="NONE", stop_bits=1
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)
    for key, new in (
        (CONF_LINE_1, text_sensor.new_text_sensor),
        (CONF_LINE_2, text_sensor.new_text_sensor),
        (CONF_AIRFLOW, sensor.new_sensor),
        (CONF_LAST_PAUSE, sensor.new_sensor),
        (CONF_UNREAD, text_sensor.new_text_sensor),
        (CONF_CONNECTED, binary_sensor.new_binary_sensor),
    ):
        if conf := config.get(key):
            cg.add(getattr(var, f"set_{key}")(await new(conf)))
