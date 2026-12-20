from pathlib import Path
from typing import NamedTuple

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.const import CONF_ID, CONF_NUMBER
from esphome.core import CORE

from esphome import pins
from esphome.components import (
    binary_sensor,
    button,
    esp32,
    number,
    select,
    sensor,
    switch,
    text_sensor,
    time,
)

DEPENDENCIES = ["esp32"]
CODEOWNERS = ["@Passific"]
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
AquaMITMTargetNumber = aqua_mitm_ns.class_(
    "AquaMITMTargetNumber", number.Number
)
AquaMITMResetButton = aqua_mitm_ns.class_("AquaMITMResetButton", button.Button)
AquaMITMControlSwitch = aqua_mitm_ns.class_(
    "AquaMITMControlSwitch", switch.Switch
)


class SensorDescription(NamedTuple):
    index: int
    unit_of_measurement: str
    device_class: str | None
    accuracy_decimals: int
    state_class: str
    icon: str
    disabled_by_default: bool


class BinarySensorDescription(NamedTuple):
    index: int
    device_class: str | None
    icon: str
    disabled_by_default: bool


class TextSensorDescription(NamedTuple):
    index: int
    icon: str


def _temperature_sensor(
    index: int, icon: str, *, disabled_by_default: bool = False
) -> SensorDescription:
    return SensorDescription(
        index=index,
        unit_of_measurement="°C",
        device_class="temperature",
        accuracy_decimals=1,
        state_class="measurement",
        icon=icon,
        disabled_by_default=disabled_by_default,
    )


def _duration_sensor(index: int, icon: str) -> SensorDescription:
    return SensorDescription(
        index=index,
        unit_of_measurement="h",
        device_class="duration",
        accuracy_decimals=0,
        state_class="total",
        icon=icon,
        disabled_by_default=True,
    )


def _power_sensor(
    index: int, icon: str, *, disabled_by_default: bool = True
) -> SensorDescription:
    return SensorDescription(
        index=index,
        unit_of_measurement="W",
        device_class="power",
        accuracy_decimals=0,
        state_class="measurement",
        icon=icon,
        disabled_by_default=disabled_by_default,
    )


def _binary_sensor_description(
    index: int,
    icon: str,
    *,
    device_class: str | None = "running",
    disabled_by_default: bool = False,
) -> BinarySensorDescription:
    return BinarySensorDescription(
        index=index,
        device_class=device_class,
        icon=icon,
        disabled_by_default=disabled_by_default,
    )


SENSORS: dict[str, SensorDescription] = {
    "water_temperature": _temperature_sensor(0, "mdi:thermometer-water"),
    "supply_air_temperature": _temperature_sensor(
        1, "mdi:thermometer", disabled_by_default=True
    ),
    "evaporator_upper_temperature": _temperature_sensor(
        2, "mdi:thermometer", disabled_by_default=True
    ),
    "evaporator_lower_temperature": _temperature_sensor(
        3, "mdi:thermometer", disabled_by_default=True
    ),
    "compressor_outlet_temperature": _temperature_sensor(
        4, "mdi:thermometer-high", disabled_by_default=True
    ),
    "water_upper_temperature": _temperature_sensor(
        5, "mdi:thermometer-water", disabled_by_default=True
    ),
    "water_lower_temperature": _temperature_sensor(
        6, "mdi:thermometer-water", disabled_by_default=True
    ),
    "target_temperature": _temperature_sensor(7, "mdi:thermostat"),
    "total_heatpump_hours": _duration_sensor(8, "mdi:heat-pump"),
    "total_heating_element_hours": _duration_sensor(9, "mdi:radiator"),
    "total_hours": _duration_sensor(10, "mdi:timer-outline"),
    "total_energy": SensorDescription(
        index=11,
        unit_of_measurement="Wh",
        device_class="energy",
        accuracy_decimals=0,
        state_class="total",
        icon="mdi:lightning-bolt",
        disabled_by_default=False,
    ),
    "power_heatpump": _power_sensor(12, "mdi:heat-pump"),
    "power_heating_element": _power_sensor(13, "mdi:radiator"),
    "power_total": _power_sensor(14, "mdi:flash", disabled_by_default=False),
    "total_water_production": SensorDescription(
        index=15,
        unit_of_measurement="L",
        device_class="volume",
        accuracy_decimals=0,
        state_class="total_increasing",
        icon="mdi:water",
        disabled_by_default=True,
    ),
}

BINARY_SENSORS: dict[str, BinarySensorDescription] = {
    "heating_element_active": _binary_sensor_description(0, "mdi:radiator"),
    "heatpump_active": _binary_sensor_description(1, "mdi:heat-pump"),
    "external_boiler_active": _binary_sensor_description(
        2, "mdi:water-boiler", disabled_by_default=True
    ),
    "fan_active": _binary_sensor_description(
        3, "mdi:fan", disabled_by_default=True
    ),
    "defrost_active": _binary_sensor_description(
        4, "mdi:snowflake", disabled_by_default=True
    ),
    "emergency_mode": _binary_sensor_description(
        5, "mdi:alert-circle", device_class="problem"
    ),
    "heating_element_allowed": _binary_sensor_description(
        6, "mdi:radiator", device_class=None
    ),
}

TEXT_SENSORS: dict[str, TextSensorDescription] = {
    "operation_mode": TextSensorDescription(index=0, icon="mdi:heat-pump"),
    "operation_type": TextSensorDescription(
        index=1, icon="mdi:calendar-clock"
    ),
    "protocol_version": TextSensorDescription(
        index=2, icon="mdi:tag-text-outline"
    ),
}


def _entity_schema(schema, key, disabled_by_default=False, name=None):
    if name is None:
        name = key.replace("_", " ").title().replace("Heatpump", "Heat Pump")
    return schema.extend(
        {
            cv.Optional("name", default=name): cv.string,
            cv.Optional(
                "disabled_by_default", default=disabled_by_default
            ): cv.boolean,
        }
    )


_ENTITY_CONFIG_SCHEMA = cv.Schema(
    {
        **{
            cv.Optional(key, default={}): _entity_schema(
                sensor.sensor_schema(
                    unit_of_measurement=description.unit_of_measurement,
                    accuracy_decimals=description.accuracy_decimals,
                    state_class=description.state_class,
                    entity_category="diagnostic",
                    icon=description.icon,
                    **(
                        {"device_class": description.device_class}
                        if description.device_class is not None
                        else {}
                    ),
                ),
                key,
                description.disabled_by_default,
            )
            for key, description in SENSORS.items()
        },
        **{
            cv.Optional(key, default={}): _entity_schema(
                binary_sensor.binary_sensor_schema(
                    entity_category="diagnostic",
                    icon=description.icon,
                    **(
                        {"device_class": description.device_class}
                        if description.device_class is not None
                        else {}
                    ),
                ),
                key,
                description.disabled_by_default,
            )
            for key, description in BINARY_SENSORS.items()
        },
        **{
            cv.Optional(key, default={}): _entity_schema(
                text_sensor.text_sensor_schema(
                    entity_category="diagnostic",
                    icon=description.icon,
                ),
                key,
            )
            for key, description in TEXT_SENSORS.items()
        },
    }
)


_CONTROL_CONFIG_SCHEMA = cv.Schema(
    {
        cv.Optional("operation_mode_control", default={}): _entity_schema(
            select.select_schema(
                AquaMITMSelect,
                entity_category="config",
                icon="mdi:heat-pump",
            ),
            "operation_mode_control",
            name="Heat Pump Operation Mode",
        ),
        cv.Optional("operation_type_control", default={}): _entity_schema(
            select.select_schema(
                AquaMITMSelect,
                entity_category="config",
                icon="mdi:calendar-clock",
            ),
            "operation_type_control",
            name="Heat Pump Operation Type",
        ),
        cv.Optional("target_temperature_control", default={}): _entity_schema(
            number.number_schema(
                AquaMITMTargetNumber,
                unit_of_measurement="°C",
                entity_category="config",
                device_class="temperature",
                icon="mdi:thermostat",
            ),
            "target_temperature_control",
            name="Set Target Temperature",
        ),
        cv.Optional("reset_overrides", default={}): _entity_schema(
            button.button_schema(
                AquaMITMResetButton,
                entity_category="config",
                icon="mdi:restart-alert",
            ),
            "reset_overrides",
            disabled_by_default=True,
            name="Reset Heat Pump Overrides",
        ),
        cv.Optional("pv_heatpump_override", default={}): _entity_schema(
            switch.switch_schema(
                AquaMITMControlSwitch,
                entity_category="config",
                icon="mdi:solar-power",
                default_restore_mode="DISABLED",
            ),
            "pv_heatpump_override",
            name="PV Heat Pump Override",
        ),
        cv.Optional("pv_heating_element_override", default={}): _entity_schema(
            switch.switch_schema(
                AquaMITMControlSwitch,
                entity_category="config",
                icon="mdi:solar-power",
                default_restore_mode="DISABLED",
            ),
            "pv_heating_element_override",
            name="PV Heating Element Override",
        ),
        cv.Optional("heating_element_control", default={}): _entity_schema(
            switch.switch_schema(
                AquaMITMControlSwitch,
                entity_category="config",
                icon="mdi:radiator",
                default_restore_mode="DISABLED",
            ),
            "heating_element_control",
            disabled_by_default=True,
            name="Heating Element Allowed",
        ),
        cv.Optional("emergency_mode_control", default={}): _entity_schema(
            switch.switch_schema(
                AquaMITMControlSwitch,
                entity_category="config",
                icon="mdi:alert",
                default_restore_mode="DISABLED",
            ),
            "emergency_mode_control",
            disabled_by_default=True,
            name="Emergency Mode",
        ),
    }
)


def _add_default_entities(config):
    config.update(_ENTITY_CONFIG_SCHEMA({}))
    if config["mode"] == "mitm":
        config.update(_CONTROL_CONFIG_SCHEMA({}))
    return config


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
            cv.Optional("baud_rate", default=9550): cv.int_range(
                min=1, max=10000000
            ),
            cv.Optional("stop_bits", default=2): cv.one_of(1, 2, int=True),
            cv.Optional("override_time_and_date", default=True): cv.boolean,
            cv.Optional("max_water_temperature", default=62.0): cv.float_range(
                min=0.0, max=100.0
            ),
            cv.Optional(
                "absence_water_temperature", default=20.0
            ): cv.float_range(min=0.0, max=100.0),
            cv.Optional("debug_frame_timing", default=False): cv.boolean,
            cv.Optional("debug_dropped_messages", default=False): cv.boolean,
            cv.Optional("time_id"): cv.use_id(time.RealTimeClock),
            cv.Optional("main_rx_pin"): pins.internal_gpio_input_pin_schema,
            cv.Optional("main_tx_pin"): pins.internal_gpio_output_pin_schema,
            cv.Optional("hmi_rx_pin"): pins.internal_gpio_input_pin_schema,
            cv.Optional("hmi_tx_pin"): pins.internal_gpio_output_pin_schema,
            cv.Optional(
                "enable_tx_main_pin"
            ): pins.internal_gpio_output_pin_schema,
            cv.Optional(
                "enable_tx_hmi_pin"
            ): pins.internal_gpio_output_pin_schema,
        }
    ).extend(cv.COMPONENT_SCHEMA),
    _add_default_entities,
    cv.only_on_esp32,
)


def validate_mode(config):
    if config["absence_water_temperature"] > config["max_water_temperature"]:
        raise cv.Invalid(
            "absence_water_temperature must not exceed max_water_temperature"
        )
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
            raise cv.Invalid(
                f"Custom hardware requires pins: {', '.join(missing_pins)}"
            )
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
            f"target_include_directories(${{COMPONENT_LIB}} PRIVATE "
            f'"{component_dir.as_posix()}" "{include_dir}")'
        )
    else:
        cg.add_build_flag(f'-I"{component_dir.as_posix()}"')
        cg.add_build_flag(f'-I"{include_dir}"')

    if config["mode"] == "listener":
        cg.add_define("AQUAMITM_ESPHOME_LISTENER_MODE")
    # These defines are shared with protocol_sources.cpp and Factory.h.
    cg.add_define(f"AQUAMITM_PROTOCOL_{config['protocol'].upper()}")
    cg.add_define(
        "AQUAMITM_OVERRIDE_TIME_AND_DATE",
        1 if config["override_time_and_date"] else 0,
    )
    cg.add_define(
        "AQUAMITM_MAX_WATER_TEMPERATURE",
        f"{config['max_water_temperature']:.6g}f",
    )
    cg.add_define(
        "AQUAMITM_ABSENCE_WATER_TEMPERATURE",
        f"{config['absence_water_temperature']:.6g}f",
    )
    if config["hardware"] == "esp32_devkit":
        cg.add_define("ENV_DEVKIT_ESP32")
    if config["stop_bits"] == 1:
        cg.add_define("AQUAMITM_STOP_BITS_1")
    cg.add_define("AQUAMITM_SERIAL_BAUD", config["baud_rate"])
    if config["debug_frame_timing"]:
        cg.add_define("AQUAMITM_DEBUG_FRAME_TIMING")
    if config["debug_dropped_messages"]:
        cg.add_define("AQUAMITM_DEBUG_DROPPED_MESSAGES")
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

    for key, description in SENSORS.items():
        if key in config:
            entity = await sensor.new_sensor(config[key])
            cg.add(var.set_sensor(description.index, entity))

    for key, description in BINARY_SENSORS.items():
        if key in config:
            entity = await binary_sensor.new_binary_sensor(config[key])
            cg.add(var.set_binary_sensor(description.index, entity))

    for key, description in TEXT_SENSORS.items():
        if key in config:
            entity = await text_sensor.new_text_sensor(config[key])
            cg.add(var.set_text_sensor(description.index, entity))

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
            type_config,
            var,
            1,
            options=["Always on", "Time window", "Off-peak hours"],
        )
        cg.add(var.set_operation_type_select(entity))

    if target_config := config.get("target_temperature_control"):
        entity = await number.new_number(
            target_config,
            var,
            min_value=config["absence_water_temperature"],
            max_value=config["max_water_temperature"],
            step=1.0,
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
