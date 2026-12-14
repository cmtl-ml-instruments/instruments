# Instrument Worksheet
Contents
1. [The Vision](#1-the-vision)
2. [Decision Points](#2-decision-points)
3. [Issues and Changes](#3-issues-and-changes)
4. [The Timeline](#4-the-timeline)
5. [Who Does What](#5-who-does-what)

---
## 1. The Vision

### 1.1 The name

The Violink

### 1.2 What it is

We want to create an interactive flexible rope instrument paired with control gloves for both continuous and discrete input, respectively.

### 1.3 Picking it up

**Someone who has never seen it walks in. What happens in the first ten seconds,
before anyone explains anything?**

*Worth thinking about: what they notice before they touch anything · what its shape
tells them to do, and whether that's what you want them to do · the first thing
they touch, press, tilt or move · what tells them they caused the sound and not the
machine.*

- The device has a handle, incentivizing them to pick it up
- The instrument has many joints that it can rotate on, and it immediately begins to rotate upon being picked up (possibly it makes sound)
- The gloves and device can be color coded to imply togetherness. A shared case can be used for this too.

### 1.4 The first ten minutes with the instrument

**Once they've worked out the first thing, what keeps them there?**

*Worth thinking about: what they try second, now that the first thing taught them
something · the one thing you'd have to say out loud for them to get it, and
whether you could design that away instead · what makes them keep going instead of
handing it back to you.*

- The second thing they might try is swinging the rope around to play with it, and that should immediately connect to music.
- The thing that might not be immediately apparent is how to use the gloves with the rope instrument. We have in mind that the gloves can trigger notes on commands or else the performer might need to stop spinning the instrument to create silence, which is less fun.
- The instrument is easy to start, but hard to master, which keeps the user going.

### 1.5 The setting

**Where is this instrument played, and who else is there?**

*Worth thinking about: stage, club, dive bar, gallery, bedroom, bike path,
classroom · who else is in the room, and how far away · whether the player stands,
sits, walks, dances.*  
The player should have plenty of space to swing the instrument around them.
- On-Stage
  - Needs to be capable of producing loud enough sound. It would use external amplifiers. The wireless connection also needs to be secure avoiding interference from other devices.
- Outside
  - Needs to have a strong wireless connection.

For the prototype, connecting to a computer over wifi for external processing will be easiest.

### 1.6 What it does that another instrument can't

- How many other instruments use rotation to create music? If the air channnel through spinning is used as a resonator, it would create novel acoustic effects. The instrument is like a string instrument, but in an unconventional way.
- Attaching a speaker to the spinning part of the instrument would create a novel acoustic phenomenon that might be worth exploring. However, an external speaker would be easier to implement.

**Which existing instrument is yours beating, and what can yours do that it can't?**

*Name a specific one — a keyboard, a phone, a guitar pedal, a MIDI controller, a
knob, SenSynth, anything.* > Ours can ________________, and that one can't.

- The Lethelium was a bike-wheel themed instrument at the last Guthman competition. We are beating it in the aspect of rotating the instrument changes the sound.
- The Air Guitar is a gestural instrument that mimics the basic motions of playing a guitar. Our instrument would be more original, both in the interface, and its sound.
  - If we use the unique mechanics of the instrument as synthesis parameters, it would theoretically be a uniquely identifiable sound.

### 1.7 Where iris fits

**Which part of your instrument is too complicated to write down as a rule?**

*Try it: pick one place where the player's movement changes the sound, and write
that rule in plain numbers — "tilt it 30 degrees, the pitch goes up one note." If
you can, write it by hand. If you can't, that's where iris goes: instead of the
rule you write down two examples — hold it one way and what it should sound like,
hold it another way and what that should sound like.*

- An instrument that can rotate on myriad joints behaves like a multipendulum, the mechanics of which are extremely non-linear. This makes ML ideal for the parameter mapping.
  -   Fill in the details here of some parameter mappings.
  -   Speed of Rotation - accelerometer and gyroscope at different points in instrument
  -   Types of rotational gestures
  -   Physical Position of Instrument relative to gloves
  -   Hand gestures. - gestures on different gloves.

- We could use the gloves for note onsets, or for the notes themselves, or for synthesis tied to individual parts of the instrument.
- We can also use ML to allow the performer to switch hands in performance (control hand and spinner hand). We want to unify interesting spinning gestures with interesting music.

---

## 2. Decision Points
### 2.1 Instrument Layout
- Denote the 6 degrees of freedom accelerometer/gyroscopes as IMUs (inertial-measurement-unit)
**Physical Design**
- length of the chain: 30 inches based on a good holding height. Not super long.
- Joints: Building a true multi-pendulum might be out of scope given the 360 degree rotating joints. We will go forward with the chain link design and see if it is flexible enough.
- Sensors
  - right now we have 2-3 IMUs.
  - The first prototype has 1 absolute orientation compass on the handle for position/linear acceleration and 1 accelerometer/gyroscope on the end for angular velocity & angular acceleration. The multiplexer is used to make the wiring easiers
    - future prototypes can add more IMUs along the device, and the synthesis could be changed to sonify the "uniformity" of rotation. For example rotating multiple parts of the device in different ways simultaneously can have a different effect on the sound than rotation the whole device uniformly.

### 2.2 Sound 
- Sparkly, String Bending
- The idea to have grains of string-like or airy sounds that can swirl and bend in pitch and timbre depending on the gesture.

### 2.3 Parameter Mapping 
Grain Cloud Parameters (controlled by instrument)
- Grain Duration (seconds\grain): Time that each grain plays for
- Grain Density (grains/second): Number of grains generated per second
- Bandwidth (Hz): Pitches are randomly chosen in an interval of this width
  - Not sure whether to quantize this process yet. 
- Pitch (Hz):  Center frequency of the band

How Grain Duration, Density, and Bandwidth, Affect the Sound
|Duration|Density|Bandwidth|Sound|
|--------|--------|--------|----|
|  long  |  high  |  broad | wall of sound |
|  long  |  high  | narrow | sustained formant[^1] |
|  long  |  low   |  broad | chords/sustained melody |
|  long  |  low   | narrow | simple sustained note |
|  short |  high  |  broad | staccato noise |
|  short |  high  | narrow | sparse formant |
|  short |  low   |  broad | staccato melody |
|  short |  low   | narrow | simple staccato note |

[^1]: A formant is a clear pitch with nice spectra. 

How Gestural Motions will affect the sound (in progress)
  - Map _angular_ acceleration to the bandwidth.
      - Effect: stable rotation sounds pitched and erratic rotation noisy
  - Map angular velocity to grain density.
    - Effect: Spinning faster makes the texture more dense.
  - Map position of the handle relative to some calibration to pitch.
    - Effect: Play melodies by moving the path of rotation up and down.
  - Map _linear_ velocity or acceleration of the handle to grain duration.
    - Effect: Whip motions produce sharper sounds.
    - TODO: Modify string synth to support pizzicato
  - Map position of the handle relative to the glove to spatial effects like reverb.


Note these motions are coupled. The gloves let you uncouple them.  
- Role of the gloves: 5 buttons (TODO: implement gloves)
  - 1: Control Note/on
  - 2-5: Hold Duration, Density, Pitch, and Bandwidth, respectively[^2] (button order undecided)
    - When you press them, the value would remain fixed regardless of the motion. When you let go, the value would ramp to its current value

[^2]: Credit to Hayden Sebastian for this idea

- Physical modelling synthesis parameters may become relevant later too.
- The randomness of the other per-grain parameters is not fully decided.

## 3. Issues and Changes
### 3.1 Known Issues
- The wires of Violink v1 broke constantly even at non-soldered points. This is a natural difficulty with a spinning instrument. Future wirings need to minimize stress on the wires so the instrument is less likely to break.
- Most of the data for the training (position, linear acceleration, angular velocity, angular acceleration) is very jittery now. It has a tendency to jump to large values, which can hinder the sound. We need to use an envelope follower or another means of smoothing the data to more accurately capture the intended gestural reaction.
- The position calculation has been quite difficult, requiring sensor fused outputs from the compass. We need to confirm that it works before moving on.
- The training loop is currently bugged after changing the loop to account for the position calculation. While fixing it. The training could also be made more interactive, allowing us to say redo a single pose in addition to resetting all of them.
- The input values are currently coupled. That means that although we intend the pitch calculation to be determined by vertical position only, iris will determine the position based on the locations of the other values because they are part of the same training vector. We should see if this is a big issue after the position calculation is working. If it is, we can run separate iris instances to decouple parameters.
- The violin grain has limited pitch range because tapin~/tapout~ cannot support small enough delays. A solution with gen~ is in progress.

### 3.2 Design Changes for Violink v2.
  - Make chain links smaller to reduce chance for tangling (Smaller but more total links, may increase print time be wary)
  - Reduce size of sensor points by around half
  - Increase size of the handle, allow for inclusion of a button. (May not work with a rounded handle, experiment)
  - Determine how to set sensors upon chain with proper wiring (Sensor at base/make first link from handle a platform - linear movement, second sensor at end of chain, same as current mode, middle platform for multiplexor and ESP32)
  - Make handle more comfortable to hold for faster spin velocity (Rounded design?)
  - ~~Add another platform close to handle for microcontroller to sit so it doesn't have to be on the handle~~
  - ESP32 Feather will need a power source to function, will need to be located at the base of the instrument as to not offset weight
  - Inclusion of a location for a battery pack to power the ESP32 Feather, most likely near the gyroscope that will be placed at the base of the instrument.
  - Inclusion of BNO055, absolute orientation - 7SEMI - https://www.amazon.com/dp/B0FBW8HZXT?

### 3.3 Alternative Design Exploration
- Ideally, the instrument is as lightweight as possible, like a ribbon, so that the user can spin it faster and in more complex ways.
- I was thinking we could use the wiring itself as the instrument or a different material with the goal of minimizing the instrument weight and the stress on the wires.
- Other design considerations for this are how we keep the components connected while spinning. They might need something that can hold them in place.

## 4. The timeline

Work backwards from the 13th.
- 1 goal and stretch goal per 4 weeks leading up to prototype.

| Date | What exists by the end of that week | A test of it that could fail |
|---|---|---|
| Oct 9 (today) | Determine/Finalize what direction we are taking the project in. | We don't come to a consensus on what we're building |
| Oct 16 | We compile all of the needed resources: gyroscopes, accelerometers, and magnetic sensors. Everyone starts learning in their role. Finish CAD Design V1 | Something posted to the instrument folder |
| Oct 23 | Finish CAD design V2 and begin attaching hardware devices to the physical product. Have an ML patch that runs without bugs. Have a starter synthesis patch | ML runs without bugs. Functioning with sole gyroscopes or V1 prototype. |
| Oct 30 | We have something physical to work with and test. Update the synthesis patch. |Get sound |
| Nov 6 | (tentative) We wire the instrument. Starting the IRIS patch | Get numbers from accel/gyro produced by instrument. |
| Nov 13 | **Minimum viable prototype.** The physical instrument successfully connects to the ML and synthesis mapping | Triggering notes on command. Tests of other parameters |
|**Nov 20**|**a stranger can pick it up and play it** Extra: case, color coding |Test: Doesn't work |

## 5. Who does what

Every person, every week, something specific — code, soldering, CAD, enclosure,
sound design, testing, writing.

| Person | Credit hours | What they own | This week | Next week |
|---|---|---|---|---|
| Caleb | 1 | Hardware and Physical Design | Extend Wiring between multiplexor and top sensor, physically attach all hardware to the prototype, begin designing final model with listed changes in mind | Have project ready for hand-off experimental testing |
| Sam | 2 |Sound synthesis-ML connection. | Integrate violin-poly into the granular synth. Finish the iris script (including wifi connection) with Talal so that everything connects! | Create plan for next steps post user testing. |
| Talal | 2 | ML and Programming | Work with a glove prototype (mechanical keys) and simple example chain prototype as inputs for the model. Solder stemma connections for accelerometer/gyroscope. | Interface with IRIS, getting a proper connection and data flow from sensors, getting a proper connection for the glove keys. Further understand IRIS's part within the workflow. |


