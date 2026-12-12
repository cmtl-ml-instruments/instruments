Note that the sender is the AdaFruit ESP32 Feather, and the Receiver is a 2.8 inch ESP32 Display Board with MAC Address 14:C1:9F:D0:32:70.  

Script Description:
- sender: Takes in input values from the sensors on the chain, and sends them to the receiver via ESPNow.  
- receiver: Performs necessary computation, scaling, and training logic. Sends the output to Max over Serial for controlling the granular cloud.
- position: Debugging area for the position calculation from the compass.


Compass documentation: https://7semi.com/content/datasheets/7Semi%20ES-12149_BNO055_1.0.pdf

