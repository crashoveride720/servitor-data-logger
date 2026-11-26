# Power Architecture

## Current evidence

Project notes mention buck converter(s), a dedicated power-input area on the carrier-board design, and a compact ESP32-S3 logger assembly. The exact power path and converter details have not been supplied in this task.

## Unverified items

The following are intentionally **TBD**:

- Source of power during bench operation and motorcycle operation
- Connector and pin assignment for power input
- Converter model, input range, output voltage, current rating, and efficiency
- Whether there is one converter or multiple rails
- Fuse, reverse-polarity, transient, and overcurrent protection
- Grounding and return-current path
- Power-up sequencing, sleep/ignition behavior, and shutdown handling
- Measured current draw and thermal behavior

Do not infer motorcycle battery voltage directly reaches any module from this note. Do not connect the logger to the motorcycle until the source path, protection, and connector pinout have been measured and documented.

## Next documentation step

With the physical assembly and firmware project available, record a block diagram with each rail's source, nominal/range voltage, load, protection, connector, and measurement evidence. Include measurement instrument and conditions.
