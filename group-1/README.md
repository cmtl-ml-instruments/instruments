# Group 1: The Violink

**Members:** Samuel Kuran, Talal Masood, Caleb Onuoha  

**What we're building: _The Violink_**  
We want to create an interactive, flexible rope instrument paired with control gloves for both continuous and discrete input, respectively.

**Use this command to clone our stuff only.**  
`git clone --filter=blob:none --sparse https://github.com/cmtl-ml-instruments/instruments.git && git -C instruments sparse-checkout set group-1`

**Most important sections**
|Section|Purpose|
|-|-|
|[Instrument Worksheet](https://github.com/cmtl-ml-instruments/instruments/blob/main/group-1/Instrument%20Worksheet.md)|Contains details of our vision for the instrument, decision points about how the instrument functions, current design issues, a timeline of work, and a work distribution. Gets updated after subgroup meetings. |
|[3D Models](https://github.com/cmtl-ml-instruments/instruments/tree/main/group-1/3D%20Models)|Contains the part model and 3D-printing file for prototypes made using SolidWorks|
|[dual-setup-ESPNow](https://github.com/cmtl-ml-instruments/instruments/tree/main/group-1/dual-setup-ESPNow)|Contains the ESP32 code, which trains iris on sensor data and outputs parameters for the granular synth. |
| [granular-synth](https://github.com/cmtl-ml-instruments/instruments/tree/main/group-1/3D%20Models) |A Max project that creates the sound of our instrument using granular and physical modeling synthesis. (PhM) |
|[violin-synth](https://github.com/cmtl-ml-instruments/instruments/tree/main/group-1/violin-synth)| A Max project that creates a violin-sound using PhM. The granular synth uses this synth for each grain of sound. |
| [debugging-tools](https://github.com/cmtl-ml-instruments/instruments/tree/main/group-1/debugging-tools) | Information and tools for debugging the instrument to streamline our workflow. You can also reference this section for how to assemble the instrument. |


**Extra**
- It would improve our workflow if we had a device that could hold our USBs in place, preventing the connection from dropping while developing and especially performing.
