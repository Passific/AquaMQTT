from pathlib import Path

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.core import CORE
from esphome.const import CONF_ID, CONF_NUMBER

from esphome import pins
from esphome.components import (binary_sensor, button, esp32, number, select,
                                sensor, switch, text_sensor, time)

DEPENDENCIES = ["esp32"]
AUTO_LOAD = [
    "binary_sensor",
    "button",
    "number",
    "select",
    "sensor",
    "switch",
    "text_sensor",
    "time",
]

aqua_mitm_ns = cg.esphome_ns.namespace("aqua_mitm")
AquaMITMComponent = aqua_mitm_ns.class_("AquaMITMComponent", cg.Component)
AquaMITMSelect = aqua_mitm_ns.class_("AquaMITMSelect", select.Select)
AquaMITMTargetNumber = aqua_mitm_ns.class_("AquaMITMTargetNumber", number.Number)
AquaMITMResetButton = aqua_mitm_ns.class_("AquaMITMResetButton", button.Button)
AquaMITMControlSwitch = aqua_mitm_ns.class_("AquaMITMControlSwitch", switch.Switch)

SENSORS = {
    "water_temperature": (0, "°C", "temperature", 1, "measurement"),
    "supply_air_temperature": (1, "°C", "temperature", 1, "measurement"),
    "evaporator_upper_temperature": (2, "°C", "temperature", 1, "measurement"),
    "evaporator_lower_temperature": (3, "°C", "temperature", 1, "measurement"),
    "compressor_outlet_temperature": (4, "°C", "temperature", 1, "measurement"),
    "water_upper_temperature": (5, "°C", "temperature", 1, "measurement"),
    "water_lower_temperature": (6, "°C", "temperature", 1, "measurement"),
    "target_temperature": (7, "°C", "temperature", 1, "measurement"),
    "total_heatpump_hours": (8, "h", None, 0, "total"),
    "total_heating_element_hours": (9, "h", None, 0, "total"),
    "total_hours": (10, "h", None, 0, "total"),
    "total_energy": (11, "Wh", "energy", 0, "total"),
    "power_heatpump": (12, "W", "power", 0, "measurement"),
    "power_heating_element": (13, "W", "power", 0, "measurement"),
    "power_total": (14, "W", "power", 0, "measurement"),
    "total_water_production": (15, "L", "water", 0, "total_increasing"),
}

BINARY_SENSORS = {
    "heating_element_active": 0,
    "heatpump_active": 1,
    "external_boiler_active": 2,
    "fan_active": 3,
    "defrost_active": 4,
    "emergency_mode": 5,
    "heating_element_allowed": 6,
}

TEXT_SENSORS = {
    "operation_mode": 0,
    "operation_type": 1,
    "protocol_version": 2,
}

CONTROL_KEYS = (
    "operation_mode_control",
    "operation_type_control",
    "target_temperature_control",
    "reset_overrides",
    "pv_heatpump_override",
    "pv_heating_element_override",
    "heating_element_control",
    "emergency_mode_control",
)

CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(AquaMITMComponent),
            cv.Optional("mode", default="mitm"): cv.one_of(
                "mitm", "listener", lower=True
            ),
            # Auto preserves runtime detection; fixed values compile one codec.
            cv.Optional("protocol", default="auto"): cv.one_of(
                "auto", "legacy", "next", "odyssee", lower=True
            ),
            cv.Optional("hardware", default="nano_esp32"): cv.one_of(
                "nano_esp32", "esp32_devkit", "custom", lower=True
            ),
            cv.Optional("stop_bits", default=2): cv.one_of(1, 2, int=True),
            cv.Optional("time_id"): cv.use_id(time.RealTimeClock),
            cv.Optional("main_rx_pin"): pins.internal_gpio_input_pin_schema,
            cv.Optional("main_tx_pin"): pins.internal_gpio_output_pin_schema,
            cv.Optional("hmi_rx_pin"): pins.internal_gpio_input_pin_schema,
            cv.Optional("hmi_tx_pin"): pins.internal_gpio_output_pin_schema,
            cv.Optional("enable_tx_main_pin"): pins.internal_gpio_output_pin_schema,
            cv.Optional("enable_tx_hmi_pin"): pins.internal_gpio_output_pin_schema,
            **{
                cv.Optional(key): sensor.sensor_schema(
                    unit_of_measurement=unit,
                    accuracy_decimals=accuracy,
                    state_class=state_class,
                    **(
                        {"device_class": device_class}
                        if device_class is not None
                        else {}
                    ),
                )
                for key, (
                    _,
                    unit,
                    device_class,
                    accuracy,
                    state_class,
                ) in SENSORS.items()
            },
            **{
                cv.Optional(key): binary_sensor.binary_sensor_schema()
                for key in BINARY_SENSORS
            },
            **{
                cv.Optional(key): text_sensor.text_sensor_schema()
                for key in TEXT_SENSORS
            },
            cv.Optional("operation_mode_control"): select.select_schema(
                AquaMITMSelect, entity_category="config"
            ),
            cv.Optional("operation_type_control"): select.select_schema(
                AquaMITMSelect, entity_category="config"
            ),
            cv.Optional("target_temperature_control"): number.number_schema(
                AquaMITMTargetNumber,
                unit_of_measurement="°C",
                entity_category="config",
            ),
            cv.Optional("reset_overrides"): button.button_schema(
                AquaMITMResetButton, entity_category="config"
            ),
            cv.Optional("pv_heatpump_override"): switch.switch_schema(
                AquaMITMControlSwitch,
                entity_category="config",
                default_restore_mode="DISABLED",
            ),
            cv.Optional("pv_heating_element_override"): switch.switch_schema(
                AquaMITMControlSwitch,
                entity_category="config",
                default_restore_mode="DISABLED",
            ),
            cv.Optional("heating_element_control"): switch.switch_schema(
                AquaMITMControlSwitch,
                entity_category="config",
                default_restore_mode="DISABLED",
            ),
            cv.Optional("emergency_mode_control"): switch.switch_schema(
                AquaMITMControlSwitch,
                entity_category="config",
                default_restore_mode="DISABLED",
            ),
        }
    ).extend(cv.COMPONENT_SCHEMA),
    cv.only_on_esp32,
)


def validate_mode(config):
    if config["mode"] == "listener" and any(key in config for key in CONTROL_KEYS):
        raise cv.Invalid("AquaMITM controls are only available in MITM mode")
    custom_pin_keys = (
        "main_rx_pin",
        "main_tx_pin",
        "hmi_rx_pin",
        "hmi_tx_pin",
        "enable_tx_main_pin",
        "enable_tx_hmi_pin",
    )
    if config["hardware"] == "custom":
        required_pins = ["main_rx_pin"]
        if config["mode"] == "mitm":
            required_pins.extend(
                [
                    "main_tx_pin",
                    "hmi_rx_pin",
                    "hmi_tx_pin",
                    "enable_tx_main_pin",
                    "enable_tx_hmi_pin",
                ]
            )
        missing_pins = [key for key in required_pins if key not in config]
        if missing_pins:
            raise cv.Invalid(f"Custom hardware requires pins: {', '.join(missing_pins)}")
    elif any(key in config for key in custom_pin_keys):
        raise cv.Invalid("Custom pin options require hardware: custom")

    if config["mode"] == "mitm":
        return esp32.only_on_variant(
            supported=[esp32.VARIANT_ESP32S3],
            msg_prefix="AquaMITM MITM mode",
        )(config)
    return config


CONFIG_SCHEMA = cv.All(CONFIG_SCHEMA, validate_mode)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    component_dir = Path(__file__).resolve().parent
    include_dir = (component_dir / "protocol" / "include").as_posix()
    if CORE.using_toolchain_esp_idf:
        esp32.add_src_cmake(
            f'target_include_directories(${{COMPONENT_LIB}} PRIVATE "{component_dir.as_posix()}" "{include_dir}")'
        )
    else:
        cg.add_build_flag(f'-I"{component_dir.as_posix()}"')
        cg.add_build_flag(f'-I"{include_dir}"')

    if config["mode"] == "listener":
        cg.add_define("AQUAMITM_ESPHOME_LISTENER_MODE")
    # These defines are shared with protocol_sources.cpp and Factory.h.
    cg.add_define(f"AQUAMITM_PROTOCOL_{config['protocol'].upper()}")
    if config["hardware"] == "esp32_devkit":
        cg.add_define("ENV_DEVKIT_ESP32")
    if config["stop_bits"] == 1:
        cg.add_define("AQUAMITM_STOP_BITS_1")
    if config["hardware"] == "custom":
        cg.add_define("AQUAMITM_CUSTOM_PIN_MAP")
        custom_pin_macros = (
            ("main_rx_pin", "AQUAMITM_CUSTOM_GPIO_MAIN_RX"),
            ("main_tx_pin", "AQUAMITM_CUSTOM_GPIO_MAIN_TX"),
            ("hmi_rx_pin", "AQUAMITM_CUSTOM_GPIO_HMI_RX"),
            ("hmi_tx_pin", "AQUAMITM_CUSTOM_GPIO_HMI_TX"),
            ("enable_tx_main_pin", "AQUAMITM_CUSTOM_GPIO_ENABLE_TX_MAIN"),
            ("enable_tx_hmi_pin", "AQUAMITM_CUSTOM_GPIO_ENABLE_TX_HMI"),
        )
        for key, macro in custom_pin_macros:
            pin_number = config[key][CONF_NUMBER] if key in config else -1
            cg.add_define(macro, pin_number)

    if "time_id" in config:
        time_source = await cg.get_variable(config["time_id"])
        cg.add(var.set_time_source(time_source))

    for key, (index, _, _, _, _) in SENSORS.items():
        if key in config:
            entity = await sensor.new_sensor(config[key])
            cg.add(var.set_sensor(index, entity))

    for key, index in BINARY_SENSORS.items():
        if key in config:
            entity = await binary_sensor.new_binary_sensor(config[key])
            cg.add(var.set_binary_sensor(index, entity))

    for key, index in TEXT_SENSORS.items():
        if key in config:
            entity = await text_sensor.new_text_sensor(config[key])
            cg.add(var.set_text_sensor(index, entity))

    if mode_config := config.get("operation_mode_control"):
        entity = await select.new_select(
            mode_config,
            var,
            0,
            options=["Auto", "Boost", "Eco active", "Eco inactive", "Absence"],
        )
        cg.add(var.set_operation_mode_select(entity))

    if type_config := config.get("operation_type_control"):
        entity = await select.new_select(
            type_config, var, 1, options=["Always on", "Time window", "Off-peak hours"]
        )
        cg.add(var.set_operation_type_select(entity))

    if target_config := config.get("target_temperature_control"):
        entity = await number.new_number(
            target_config, var, min_value=20.0, max_value=62.0, step=1.0
        )
        cg.add(var.set_target_temperature_number(entity))

    if reset_config := config.get("reset_overrides"):
        entity = await button.new_button(reset_config, var)
        cg.add(var.set_reset_overrides_button(entity))

    for key, index, setter in (
        ("pv_heatpump_override", 0, "set_pv_heatpump_switch"),
        ("pv_heating_element_override", 1, "set_pv_heating_element_switch"),
        ("heating_element_control", 2, "set_heating_element_control_switch"),
        ("emergency_mode_control", 3, "set_emergency_mode_control_switch"),
    ):
        if entity_config := config.get(key):
            entity = await switch.new_switch(entity_config, var, index)
            cg.add(getattr(var, setter)(entity))
