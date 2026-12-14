This is a Max Project that creates the sound of our instrument. It creates clouds consisting of many grains of sound. Each grain is a violin sound created using physical modeling synthesis, specifically, a modification of Karplus-Strong.

Note that this a maxproject so the directory name MUST be the same as the main patcher, `granular-synth.maxproj`

To use this project, I highly recommend downloading the entire project, because max projects can be clunky. See the git command in the [main README](https://github.com/cmtl-ml-instruments/instruments/tree/main/group-1)

Relevant Patchers
- `granular-synth.maxpat` | main patch
- `violin-grain` | polyphonic grain generator using physical modeling.
- `single-grain-parameters` | sends grain parameters of a single grain repeatedly, for testing
- `cloud` | Generates grain parameter lists based on higher-level parameters (grain density, grain duration, pitch, bandwidth). Can be controlled by serial (the instrument) or by the user.
- `serial-to-max` | helper function to turn ASCII data from Serial into max messages
The rest are helpers.

You can learn more about each patch through the comments in Max.
Some of the patchers are bpatchers. To open them, double click the blue edge. A more reliable solution is to open their corresponding file directly.


