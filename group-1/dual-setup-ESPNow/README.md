Script Description:
- sender: Takes in input values from the sensors on the chain, and sends them to the receiver via ESPNow. Runs on the AdaFruit ESP32 Feather, which is located on the physical instrument.
- receiver: Performs necessary computation, scaling, and training logic. Runs on the 2.8 inch ESP32 Display Board which is connected to the computer via USB. Sends the output to Max over Serial for controlling the granular cloud. The `granular-synth.maxproj` will be running on the same computer.
  - MAC Address of our receiver 14:C1:9F:D0:32:70.  
- position: Debugging area for the position calculation from the compass.


Compass documentation: https://7semi.com/content/datasheets/7Semi%20ES-12149_BNO055_1.0.pdf

