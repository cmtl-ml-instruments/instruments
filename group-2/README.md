# The Gutter Ball v1.0
##### An ESP32 FM synthesizer built on the AMY Synth library that utilizes ML to map poses measured using a gyroscope and accelerometer to synth parameters using the IRIS library.

| Sketch | Hardware | What it does |
| --- | --- | --- |
| [IrisInstrument](ESP32-code/firmware/IrisInstrument/IrisInstrument.ino) | 3.5-inch ST77922 board with ES8311 and IMU data from the ESP32S3 Feather sent over ESP-NOW | Connects the UI frontend to backend variables which represent AMY synth parameters, uses the IMU data with the iris ML library to expressively modify AMY synth parameters with user motion |
| [FeatherTransmitter](ESP32-code/firmware/FeatherTransmitter/FeatherTransmitter.ino) | Adafruit ESP32-S3 Feather No PSRAM with LSM6DSOX | Sends six-axis samples via ESP-NOW and reports measurements over USB. |
| [WirelessNoteReceiver](ESP32-code/firmware/WirelessNoteReceiver/WirelessNoteReceiver.ino) | Temporary 2.8-inch ESP32-S3 | Receives motion and logs note events over USB. |
| [UDA1334AudioTest](ESP32-code/tests/UDA1334AudioTest/UDA1334AudioTest.ino) | 3.5-inch board wired to an external UDA1334 | Checks the external audio path with a test tone. |

## Build

Install the ESP32 board package in Arduino IDE. The project was built with
Arduino-ESP32 3.3.11. Each sketch's folder and `.ino` file share a name.

For IrisInstrument and the two wireless sketches, copy the
[InstrumentSensorLink](ESP32-code/libraries/InstrumentSensorLink) folder into the
`libraries` folder of your Arduino sketchbook before opening the sketch.
Arduino CLI can use the library in place with `--libraries ./ESP32-code/libraries`.

For the 3.5-inch instrument, use ESP32S3 Dev Module, OPI PSRAM, Flash: 8 MB, Partition Scheme: 8M with spiffs (3MB APP/1.5MB SPIFFS)
and USB CDC On Boot enabled. Install AMY Synthesizer and lvgl (with `lv_conf.h` placed next to the `lvgl` folder) in the Arduino sketchbook.

## Where to look next

- `ESP32-code/firmware/IrisInstrument/README.md` contains a full breakdown of the IrisInstrument code.
- `ESP32-code/firmware/WirelessNoteReceiver/TiltNote.h` contains the C4 thresholds, hold time, and link-loss release.
- `ESP32-code/libraries/InstrumentSensorLink/src/SensorPacket.h` defines the shared wire format and units.
- `ESP32-code/tools/` contains the PowerShell serial recorder and board checks.
- `ESP32-code/recordings/` holds bench captures.

Create local builds under `build/` or a temporary directory. The source tree
contains the files needed to rebuild the firmware.
