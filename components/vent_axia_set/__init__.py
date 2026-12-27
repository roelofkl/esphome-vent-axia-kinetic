"""Vent-Axia Sentinel Kinetic: sets Low Supply, Low Extract, Summer Bypass and Indoor Temp from Home Assistant."""
import esphome.codegen as cg
from esphome.components import button, number, select, text_sensor
import esphome.config_validation as cv
from esphome.const import (
    CONF_ID,
    CONF_MAX_VALUE,
    CONF_MIN_VALUE,
    ENTITY_CATEGORY_CONFIG,
    ENTITY_CATEGORY_DIAGNOSTIC,
    UNIT_CELSIUS,
    UNIT_PERCENT,
)

from ..vent_axia_keys import VentAxiaKeys
from ..vent_axia_listen import VentAxiaListen

DEPENDENCIES = ["vent_axia_keys", "vent_axia_listen"]
AUTO_LOAD = ["button", "number", "select", "text_sensor"]

ns = cg.esphome_ns.namespace("vent_axia_set")
VentAxiaSet = ns.class_("VentAxiaSet", cg.Component)
SetNumber = ns.class_("SetNumber", number.Number)
SetSelect = ns.class_("SetSelect", select.Select)
ReadButton = ns.class_("ReadButton", button.Button)

# The choices as this unit shows them, in its own order (stepped through on 27 Dec 2026).
BYPASS = ["Off", "Normal", "Evening Purge", "Night-time Purge"]
# key: (screen, in the commissioning menu, lowest, highest, unit)
NUMBERS = {
    "low_supply": ("Low Supply", True, 10, 40, UNIT_PERCENT),
    "low_extract": ("Low Extract", True, 10, 35, UNIT_PERCENT),
    "indoor_temp": ("Indoor Temp", False, 16, 40, UNIT_CELSIUS),
}


def _number(lo, hi, unit):
    return number.number_schema(
        SetNumber, unit_of_measurement=unit, entity_category=ENTITY_CATEGORY_CONFIG
    ).extend(
        {
            cv.Optional(CONF_MIN_VALUE, default=lo): cv.int_range(lo, hi),
            cv.Optional(CONF_MAX_VALUE, default=hi): cv.int_range(lo, hi),
        }
    )


CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(VentAxiaSet),
        cv.Required("keys_id"): cv.use_id(VentAxiaKeys),
        cv.Required("listen_id"): cv.use_id(VentAxiaListen),
        **{cv.Required(k): _number(lo, hi, u) for k, (_, _, lo, hi, u) in NUMBERS.items()},
        cv.Required("summer_bypass"): select.select_schema(SetSelect, entity_category=ENTITY_CATEGORY_CONFIG),
        cv.Required("read"): button.button_schema(ReadButton, entity_category=ENTITY_CATEGORY_CONFIG),
        cv.Required("status"): text_sensor.text_sensor_schema(entity_category=ENTITY_CATEGORY_DIAGNOSTIC),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_keys(await cg.get_variable(config["keys_id"])))
    cg.add(var.set_listen(await cg.get_variable(config["listen_id"])))
    for key, (screen, comm, _, _, _) in NUMBERS.items():
        conf = config[key]
        num = await number.new_number(
            conf, min_value=conf[CONF_MIN_VALUE], max_value=conf[CONF_MAX_VALUE], step=1
        )
        cg.add(var.add_number(num, screen, comm))
    sel = await select.new_select(config["summer_bypass"], options=BYPASS)
    cg.add(var.add_select(sel, "Summer Bypass", BYPASS))
    btn = await button.new_button(config["read"])
    cg.add(btn.set_parent(var))
    cg.add(var.set_status(await text_sensor.new_text_sensor(config["status"])))
