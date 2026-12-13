# Penalty Reaction Trainer

## Concept

The Penalty Reaction Trainer is a football-themed Arduino game for players who want to practise their reaction speed. The player responds to a signal using a joystick, and the system measures the reaction time in milliseconds. The Game page in Node-RED lets the player start a round, change the reaction-time limit and view the latest result. The Sensors page displays temperature, humidity and relative light level. The reaction time shows how quickly the player responded, while the sensor readings describe the conditions during the session.

## Tier

Target tier: Tier 2.

The project uses three input components: a joystick, a DHT11 temperature and humidity sensor, and an LDR light sensor. The joystick was not used in class. The Arduino sends sensor readings, round results and command acknowledgements to Node-RED. In the other direction, the Game page sends commands to start a round and change the reaction-time limit. The Sensors page has an adjustable temperature alert and a custom HTML/CSS panel explaining how to read the light values.

## Live statistics

The Sensors page shows a rolling average, a minimum and a maximum for temperature, humidity and relative light over the most recent 60 seconds. The rolling average smooths short fluctuations so the player can see typical conditions. The minimum and maximum include the time of the corresponding reading, which helps the player see when an extreme occurred, for example when the light sensor was briefly covered. The Reset stats button clears the current statistics window.

For light, the dashboard shows both the raw LDR reading (0–1023) and the converted value (`raw / 1023 × 100`). This is a relative percentage, not a reading in lux.

## Repository layout

- [`arduino/penalty_trainer_final/`](arduino/penalty_trainer_final/) — final Arduino sketch. The other folders in `arduino/` contain earlier tests.
- [`node-red/flows.json`](node-red/flows.json) — final Node-RED flow to import.
- [`node-red/nodes.txt`](node-red/nodes.txt) — list of extra Node-RED packages.
- [`docs/`](docs/) — Tinkercad wiring diagram (`tinkercadDiagram`) and four photos of the physical build (`photo1_Arduino` through `photo4_Arduino`).

## How to run

1. Check the wiring diagram and build photos in `docs/`.
2. Open the `.ino` file in `arduino/penalty_trainer_final/` with Arduino IDE. The LCD uses the `LiquidCrystal` library (`LiquidCrystal.h`). The DHT11 uses `DHT.h`. In the Arduino IDE Library Manager, install `DHT sensor library` by Adafruit and its dependency `Adafruit Unified Sensor` if the DHT libraries are not already installed.
3. Connect the Arduino by USB, select the board and its COM port in Arduino IDE, and upload the sketch. Note the assigned COM port and close the Serial Monitor before connecting from Node-RED.
4. Start Node-RED. In Menu → Manage palette → Install, add the packages listed in `node-red/nodes.txt`:
   - `@flowfuse/node-red-dashboard` — FlowFuse Dashboard 2.0 (version 1.39.0 used in this project).
   - `node-red-node-serialport` — serial input and output nodes.
5. Import `node-red/flows.json`. Configure `serial in` and `serial out` to use the same Arduino COM port at 9600 baud. Set the input to split at a newline (`\n`) and the output to append a newline.
6. Deploy the flow and open the dashboard. On Sensors, check that the readings update. On Game, set the reaction-time limit, select Start round, respond with the joystick and check Last round.

## Process & reflection

My plan was to get the Arduino game and the individual sensors working first, then build a dashboard to display the readings. I tested the components separately before combining them in the final sketch. Once the readings appeared on the dashboard, I added controls so that Node-RED could also send commands back to the Arduino.

One of the biggest problems was checking whether the Arduino had received a command. The Node-RED debug panel was full of sensor messages, so the acknowledgement was easy to miss. I separated incoming messages into sensor readings, round results and acknowledgements, then tested one command at a time with only the acknowledgement debug output enabled. The flow also discards malformed messages instead of displaying them on the dashboard.

Next time I would test two-way serial communication with a small flow before building the full dashboard. That would make it easier to tell whether a problem comes from the serial connection or from a dashboard control.

Tools used: Arduino IDE, Node-RED, FlowFuse Dashboard 2.0, Tinkercad Circuits and GitHub. I used an AI assistant for troubleshooting and documentation support.