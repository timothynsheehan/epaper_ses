# Installation

Assuming you already have ESPHome setup, put the external components directory inside the same esphome directory where your device yaml files go, e.g.  
```
~esphome
├── mydevice.yaml
├── external_components
│   ├── epaper_ses
│   │   ├── display.py
│   │   ├── epaper_ses.cpp
│   │   ├── epaper_ses.h
└── └── └── __init__.py
```
# Configuration

Tell esphome you have an external components directory as configured above
``` YAML
external_components:
  - source:
      type: local
      path: external_components
```

Then configure your component
```yaml
# example configuration:
spi:
    id: ses_spi
    type: single
    clk_pin: GPIO41
    mosi_pin: GPIO42

display:
  - platform: epaper_ses
    spi_id: ses_spi
    id: ses_display
    cs_pin: GPIO40
    reset_pin: GPIO39
    busy_pin: GPIO2
    dc_pin: GPIO1
    rotation: 270  # the display is vertical by default / in hardware so rotate it
    update_interval: never # or something slow like 10min
    lambda: |-
      it.fill(Color(255, 255, 255));
      it.printf(10, 10, id(roboto), Color(0, 0, 0), "Hello world!");
```

These displays are slow to refresh, and you probably don't want to refresh them all that often
or unless needed, here are a few ways

A button you can press to force an update
```yaml
button:
  - platform: template
    name: "Update Display"
    on_press:
      - component.update: ses_display
```

Or only update when a thing you're interested in changes 
```yaml
sensor:
  - platform: homeassistant
    id: my_ha_sensor
    entity_id: sensor.a_sensor
    on_value:
      - component.update: ses_display
```

Filters are recommended - e.g. update at most once every 10 minutes and only if the value changes by at least 0.5
Multiple sensors would mean multiple refresh triggers though so you may want to leave the on_value out for those or
just set a flat update_interval: 10min in the display configuration
```yaml
sensor:
  - platform: homeassistant
    id: my_ha_sensor
    entity_id: sensor.a_sensor
    filters:
      - throttle: 10min
      - delta: 0.5
    on_value:
      - component.update: ses_display

```

