# Debugging Checklist for the Instrument

## Hardware Debugging
1. Ensure Correct board models
  - Sender: AdaFruit ESP32 Feather
  - Receiver: 2.8 inch ESP32 Display Board
    - The 2.8 inch and 3.5 inch have different display code.
2. Ensure correct instrument wiring
  - Handle has BNO085 Compass. Connects to multiplexer via STEMMA QT on MUX7
  - End has gyroscope which connects to MUX 1
  - Multiplexer connects to the feather by STEMMA.
  - Receiver connects via USB to computer.
  - Computer runs granular-synth.maxproj.  
3. Ensure wiring integrity
  - Look for possible damage
  - Use an extra STEMMA QT to connect a sensor more directly to the MUX to test if wire is failing.

_At this point, all sensors should have a sustained light that indicates they are powered._

## Connector Script Debugging
1.  Ensure Boards are correct.
  - Sender: ESP32-S3 Feather No PSRAM
  - Receiver: ESP32S3 Dev Module
  - Bolded name indicates the board is connected. USB must be firmly inserted.
2. Ensure the USB port is correct
3. Check the MAC Address of the board. Ensure it matches for ESPNOW to work 
4. If you get the error that connecting to the board failed, reupload in BOOT Mode.
  -  hold BOOT 3 seconds then, while holding, press RESET.
  - Ensure the sensors are still on. If not, disconnect and reconnect USB.

_At this point, the code should compile._

## Serial/I2C Debugging
1. Tools > USB CDC on Boot Enabled
  - This is always required. Check especially when restarting the IDE or at the beginning of a work session
  - We could make it the default per board with this ... https://forum.arduino.cc/t/arduino-cli-where-to-set-default-board-options-for-esp32-for-cdconboot-cdc/1470339/2
2. Ensure the SDA and SCL pins in the code match the board. Don't rely on auto detect! Use Wire(SDA, SCL) to set them.
3. Open 'i2c_scanner.ino' to get the sensor addresses. Ensure they match the code.

_At this point, you should be able to view the intended output in the Serial Monitor_

## Max Debugging
1. Check the serial port matches the arduino port.
  - There is a debugging section in the Max patch to do this.
2. When uploading the connector script with Max open, turn the serial toggle off, or it will error.
3. All Serial Monitor/Plotter intances MUST BE OFF if you want Max to receive it
4. All extraneous print statements in the connector should be commented out  when sending to Max. 

_At this point, you should have data in Max._


## Granular Synth Debug
- Goal is to avoid problems here.
- Best strategy is to turn off serial, change the poly to 1 voice. Open it, and start tracing the signal flow. Usually adsr initialization is the culprit

_ At this point, you should get sound!_
