# Gutter Ball v1.0
An ESP32 FM synthesizer built on the AMY Synth library that utilizes ML to map poses measured using a gyroscope and accelerometer to synth parameters using the IRIS library.

## IrisInstrument

#### *Libraries*
Library | Purpose |
|---|---|
| `Wire.h` | I2C Communication |
| `SPI.h` | SPI Communication |
| `ST77922.h` | Display (QSPI) |
| `ST77922_Touch.h` | Touchscreen (I2C) |
| `lvgl.h` | UI Graphics (draws widgets, handles touch interaction) |
| `AMY-Arduino.h` | Synthesizer (I2S) |
| `ES8311.h` | Audio Codec (config over I2C, audio sent over I2S) |
| `FeatherMotion.h` | Receives IMU data from the Feather over ESP-NOW (Wi-Fi radio) |
| `IrisMotionInputs.h` | Scales IRIS's four inputs to the range the recorded poses actually cover, ignores inputs that have barely changed to account for sensor noise |
| `Preferences.h` | Saves small pieces of data in flash memory that survive power-off |
| `LittleFS.h` | A small file system in flash. Stores each preset's iris poses as a file |
| `iris.h` | ML Algorithm (maps IMU poses to a state of AMY parameters and handles math that blends between taught poses) |
| `src/ui/ui.h` | EEZ UI setup and updates (`ui_init`, `ui_tick`, `loadScreen`) |
| `src/ui/screens.h` | Declares the UI pages and the widgets that belong to them |
| `src/ui/actions.h` | EEZ's actions header (empty because the UI has no EEZ actions) |
| `src/ui/vars.h` | Declares the `get_var_`/`set_var_` functions which link widgets to variables |

#### *Code Breakdown*

#### General:
*Constants and Variables*

`ParamId`: An enum where each value represents an AMY slider parameter and the last value equals the number of parameters
- (non-slider AMY parameters are not included, neither are non-AMY slider parameters)

`Param`: A struct that defines an AMY slider parameter
- `int osc`: Which osc it affects if applicable
- `const char* amyCode`: The character associated with this parameter in AMY (`nullptr` if not sent to AMY directly)
- `int32_t value`: The value of this parameter
- `float scale`: The scaling factor used to convert raw EEZ slider output to the value used: `value / scale`
- `const char* labelf`: How this value is formatted for each EEZ value_label for UI display

`Param params[]`: An array of `Param` initializations whose indices match the corresponding `ParamId` value. `params[P_X]` is the row for parameter `P_X`, where X is the name of the parameter.

`char labelBufs[NUM_PARAMS][24]`: An array which contains the current value of each parameter's value labels.

*Functions*

`void sendParam(int id)`: Takes in a `ParamId` enum and sends the appropriate message to AMY to update the corresponding parameter.
- It first checks if the parameter requires another function call. All parameters under the filters page or the motion and FX page have their AMY message functionality outsourced to other functions.
    - Global Cutoff; A, B, and C Relative Cutoff; and Envelope Amount get handled by `updateFilterCutoffs()`
    - Global Resonance is handled by `sendResonance()`
    - Envelope Decay is handled by `sendFilterEnvelope()`
    - Vibrato Depth and all subsequent ParamIds are handled by `sendFx(id)`
- Otherwise (the Mix and Sources page sliders), it formats the proper AMY message to modify that parameter and sends it to AMY via `amy_add_message(msg)`.
- (Amplitude messages sent to operator oscs (not ALGO oscs) get `",,0,0"` added so they don't change the other components of amplitude)

`void sendAllParams()`: Sends all parameters
- This is only done once on setup, and once during each preset recall

*Function Macros*

`#define EEZ_PARAM(name, id)`: When called, it creates a getter and setter function for the given parameter (as outlined by the EEZ generated `vars.h` file). This is how we connect a slider to the variable it is assigned to control.

`#define EEZ_LABEL(name, id)`: This defines a getter for the given parameter (as outlined by the EEZ generated `vars.h` file).
- `get_var_##name()` prints to the `labelBuf` index corresponding to the given parameter.
- It prints in the format of `labelf` (the parameter's decimal point accuracy), `value / scale` (the parameter's raw slider output divided by the defined scaling factor)
- It then returns that `labelBufs[id]` that it just printed to
- (The global cutoff is an exception, its label displays the `sliderToCutoff()`'s frequency instead)


#### Ratios:
*Constants and Variables*

`static const float RATIOS[]`: An array of all possible FM ratios as listed in the EEZ dropdown menu

`static constexpr int NUM_RATIOS`: The size of the `RATIOS[]` array.

`#define RATIO_START`: Each FM osc pair is initialized to the second ratio index (1.0f)

`static int32_t ratioSel[3]`: An array containing the dropdown positions of each FM osc pair's ratio in the format {A ratio, B ratio, C ratio}

`static const int PITCH_OFFSETS[]`: An array of all possible pitch offsets

`static const int NUM_PITCH_OFFSETS`: The size of the `PITCH_OFFSETS[]` array

`#define PITCH_OFFSET_START`: Each FM osc pair is initialized to the third pitch offset index (+0)

`static int32_t pitchOffsetSel[3]`: An array containing the dropdown positions of each FM osc pair's pitch offset in the format {A offset, B offset, C offset}

*Functions*

`void sendRatio(int pair)`: Takes in an integer 0 (osc pair A), 1 (osc pair B), 2 (osc pair C), and sends a formatted message to AMY which updates ratio and detune for the given osc pair
- Takes the scaled detune value and multiplies it by 0 for pair A, 1 for pair B, and -1 for pair C
    - (so the detune doesn't affect pair A, it makes pair B detune up, and pair C detune down)
- Updates the carrier's I (frequency ratio) to the calculated detune factor for the given osc pair
- Updates the modulator's I (frequency ratio) to the calculated detune factor times the ratio for the given osc pair

`void sendAllRatios()`: Sends all ratios
- This is only done once on setup, and once during each preset recall

*Function Macros*

`#define EEZ_RATIO(name, pair)`: When called, it creates a getter and setter function for the given osc pair's ratio (as outlined by the EEZ generated `vars.h` file). This is how we connect the EEZ dropdown menus to the ratio variables

`#define EEZ_PITCH_OFFSET`: When called, it creates a getter and setter function for the given osc pair's pitch offset (as outlined by the EEZ generated `vars.h` file). This is how we connect the EEZ dropdown menus to the pitch offset variables


#### Filters:
*Constants and Variables*

`#define CUTOFF_MIN_HZ 50.0f`: The minimum possible final cutoff value

`#define CUTOFF_MAX_HZ 15000.0f`: The maximum possible final cutoff value

`#define CUTOFF_LOW_HZ 100.0f`: The minimum global cutoff value

`#define CUTOFF_HIGH_HZ 8000.0f`: The maximum global cutoff value

`#define CUTOFF_SLIDER_MAX 1000`: The maximum raw EEZ slider value for global cutoff

`#define FE_MAX_OCTAVES 4.0f`: The maximum number of octaves the filter envelope can go

`#define KEY_TRACKING 0.75f`: The key tracking factor

`#define KEY_TRACKING_REFERENCE 60`: The key tracking's center point, set to middle C

`float currentNote`: Represents the current note being played
- Initialized to the `KEY_TRACKING_REFERENCE` (middle C)

`float pairCutoffHz[3]`: The final cutoff for each of the osc pairs after calculations [A cutoff, B cutoff, C cutoff]

`#define NUM_FILTER_TYPES 3`: The number of possible filter types

`#define FILTER_TYPE_START 0`: Each osc pair starts at the low-pass filter type

`static const char *FILTER_TYPE_NAMES[NUM_FILTER_TYPES]`: An array of the filter type names { "Low-pass", "Band-pass", "High-pass" }

`static int32_t filterType[3]`: An array containing the filter type value for each osc pair [A type, B type, C type]

*Functions*

`float sliderToCutoff(int32_t pos)`: Takes in a raw filter cutoff slider position value and converts it into a frequency on a logarithmic scale
- $f = 100 \times 80^{pos/1000}$ Hz
    - So the lower frequency range is more sensitive when using the global cutoff slider

`void updateFilterCutoffs()`: Sends the filter cutoffs of each osc pair whenever cutoff is altered
- It takes the global cutoff value from `sliderToCutoff` and updates the cutoff for each individual voice based on their relative cutoff value, key tracking, and filter envelope amount

`void sendResonance()`: Updates the resonance of each osc pair whenever global resonance is updated

`void sendFilterEnvelope()`: Updates the filter envelope decay of each of the osc pairs whenever envelope decay is updated

`void sendFilterType(int pair)`: Updates the given pair's filter type

`void sendAllFilterTypes()`: Sends all filter types
- This is only done once on setup, and once during each preset recall

*Function Macros*

`#define EEZ_FILTER_TYPE(name, pair)`: When called, it creates a getter and setter function for the given osc pair's filter type (as outlined by the EEZ generated `vars.h` file). This is how we connect the EEZ dropdown menus to the filter type variables

##### FX:
*Constants and Variables*

`#define ECHO_DELAY_MS 300`: The fixed echo delay time

`#define ECHO_MAX_DELAY_MS 1000`: The longest echo AMY sets aside memory for

`#define ECHO_FEEDBACK 0.4f`: The fixed echo feedback value

*Functions*

`void sendFx(int id)`: Takes the given parameter id, calculates its final value by dividing the raw EEZ slider value by the defined scaling factor, and sends a formatted message to AMY to update that parameter (though `P_DETUNE` calls `sendAllRatios()`)
- Routes the proper AMY message by using a switch statement


#### Pitch:
*Constants and Variables*

**Performance Modes**

`#define PERF_ARPEGGIATE 0`: Sets `PERF_ARPEGGIATE` = to the index of Arpeggiate in the performance mode dropdown

`#define PERF_QUANTIZED 1`: Sets `PERF_QUANTIZED` = to the index of Quantized in the performance mode dropdown

`#define PERF_CONTINUOUS 2`: Sets `PERF_CONTINUOUS` = to the index of Continuous in the performance mode dropdown

`static int32_t performanceMode = PERF_ARPEGGIATE`: The current selected performance mode
- Initialized the performance mode to Arpeggiate

**Scales**

`Scale`: A struct that defines a scale
- `const char *name`: The name of the scale as it shows up in the scale dropdown
- `int count`: How many steps are in the scale
- `int steps[12]`: An array that holds all of the scale degrees

`static const Scale SCALES[]`: An array of available scales that matches the Scale dropdown

`static constexpr int NUM_SCALES`: The number of scales in `SCALES[]`

`static int32_t scaleSel = 0`: The current scale selected
- Initializes the scale selection to Pentatonic

**Arp Patterns**

`static const char *ARP_PATTERNS[]`: An array of all possible Arp Patterns as they show up in the Arp Pattern dropdown

`static constexpr int NUM_ARP_PATTERNS`: The size of `ARP_PATTERNS[]`

`static int32_t arpPattern = 0`: The current arp pattern index value
- Initializes the Arp Pattern to Up

**Starting Note**

`static int32_t startingNote = 60`: The starting note (or anchor note) as a MIDI note
- Starting note set to C4

**Relative Pitch**

`#define RELATIVE_PITCH_SCALE 10.0f`: The relative pitch slider in EEZ outputs values from -240 to 240, so this scales them down by 10 to set the range to -24 semitones to 24 semitones

`static int32_t relativePitch = 0`: Initializes the relative pitch to 0 from the note `startingNote`

**Arp Range**

`static int32_t arpRangeMin = -12`: The value of the arp range minimum
- Initializes the arp range minimum to an octave below the starting note

`static int32_t arpRangeMax = 12`: The value of the arp range maximum
- Initializes the arp range maximum to an octave above the starting note

**Arp Speed**

`#define ARP_SPEED_MIN 60`: Sets the minimum possible arp speed to 60 BPM

`#define ARP_SPEED_MAX 200`: Sets the maximum possible arp speed to 200 BPM

`static int32_t arpSpeedBpm = 120`: The current value of Arp Speed in BPM
- Initialized to 120 BPM

`static char arpSpeedBuf[8]`: A buffer that holds the formatted label value of Arp Speed

**Notes**

`#define NOTE_LOWEST 24`: Sets the lowest possible note to 24 (MIDI note C1)

`#define NOTE_HIGHEST 108`: Sets the highest possible note to 108 (MIDI note C8)

`static const char *NOTE_NAMES[12]`: An array containing all note names

**Label Buffers**

`static char relPitchBuf[16], arpMinBuf[8], arpMaxBuf[8]`: Buffers that hold the formatted label text for relative pitch, arp range minimum, and arp range maximum

*Functions*

**Note Conversions**

`void noteName(int n, char *buf, size_t len)`: Creates a note name string in the format "[NOTE_NAME][octave]" given a MIDI number. It prints that string to a given label buffer that displays note names, and the length of that buffer
- Label buffers that display note names:
    - Starting Note
    - Relative Pitch
    - Arp Range Minimum
    - Arp Range Maximum

`float noteToHz(float note)`: Takes in a MIDI note and converts it to its frequency in Hz
- $f = 440 \times 2^{(note - 69)/12}$

`float targetNote()`: Returns the starting note plus the relative pitch

`int nearestScaleNote(float note)`: Takes in a MIDI note float and outputs the closest integer MIDI note in the current scale

`int arpRangeNote(int32_t offset)`: Constrains the arp range values to lowest and highest possible notes

**Pitch Page UI**

`static void arp_range_cb(lv_event_t *e)`: LVGL calls this function whenever the arp slider moves to set the arpRangeMin and arpRangeMax variables to the current slider values

`static void hookArpRange()`: Attaches `arp_range_cb` to the arp range slider so that LVGL calls `arp_range_cb` whenever an arp range knob moves

`static lv_obj_t *arpSpeedSlider = nullptr`, `static lv_obj_t *arpSpeedLabel = nullptr`, `static lv_obj_t *arpSpeedValueLabel = nullptr`: Pointers to the arp speed slider, its title label, and its number label

`static void arpSpeedChanged(lv_event_t *event)`: Runs when the arp speed slider moves, and stores its value in `arpSpeedBpm`

`static void setupArpSpeed()`: Creates the arp speed slider and its labels on the Pitch page, and sets the slider to a range of 60 to 200 BPM
- Only does work once, but it checks that the Pitch page is built before creating the slider

`static void tickArpSpeed()`: Runs every `loop()` call. It moves the slider to match arpSpeedBpm and updates the number label

`void showIf(lv_obj_t *obj, bool show)`: Hides or shows one widget given some condition
- Doesn't run unless the page has been built

`void updatePitchUI()`: Sets up the arp speed slider, initializes reading from arp range knobs, and controls which UI widgets are shown and when


#### Play Modes:
*Constants and Variables*

`#define PITCH_INTERVAL_MS 10`: Sets how often (in ms) loop() checks the pitch in Quantized and Continuous performance modes

`static int32_t lastMode = -1`: Holds the last performance mode

`static int quantizedNote = -1`: Holds the current quantized note

`static int continuousBaseNote = 60`: Holds the center pitch for continuous performance

`static float lastBend = 0`: Holds the last note bend from the `continuousBaseNote` for continuous playing

`static float lastTrackedNote = 0`: The pitch that the filter cutoffs were last calculated for
- Cutoffs are only recalculated when the pitch has moved enough to matter

*Functions*

`void sendPitchBend(float octaves)`: Takes in an octave amount of pitch bend and sends an AMY message that applies it to the base note. Finally, it records lastBend as the given octaves value
- AMY's pitch bend is measured in octaves from the base note

`void playQuantized(bool entering)`: Checks if we are entering the quantized play mode, and checks if the snapped note is different from `quantizedNote`. If either of those are true, it quantizes the current note and sends it to `updateSynthSound(note)`
- Entering is true on only the first call of `playQuantized` (when the user first switches to that performance mode). Otherwise it is false

`void playContinuous(bool entering)`: First, it saves the `targetNote()`. Then, it checks if we are entering the continuous play mode. If we are, it sends the current `continuousBaseNote` to AMY and sets the current pitch bend to 0. Next, it bends from the base note to the target, but only sends a new bend if it differs from `lastBend` by more than 0.0005 octaves (0.6 cents). Finally, it updates the filter cutoffs.
- Runs every 10ms while we are in Continuous mode
- Entering is true on only the first call of `playContinuous` (when the user first switches to that performance mode). Otherwise it is false


#### Arpeggiator:
*Constants and Variables*

`#define MAX_ARP_NOTES 64`: The maximum number of note values `arpNotes[]` can hold (although, the slider's maximum range is 49 notes, so it will never reach 64)

`static int arpNotes[MAX_ARP_NOTES]`: An array containing all of the possible arpeggiator notes in the user specified range, filtered by key

`static int arpCount = 0`: How many notes the arp cycles through/chooses from

`static int arpStep = 0`: How many notes have been played so far

`static int arpWalk = 0`: Which note Random walk is on right now

*Functions*

`bool inScale(int note)`: Takes in a given note and checks if it is in the user specified scale. Returns `true` if it is and `false` if it is not

`void buildArpNotes()`: Builds the array of possible arp notes based on the user specified maximum and minimum arp range, and the given scale
- Uses `inScale(note)` to check if each note is in the scale

`int nextArpNote()`: Uses a switch block with each case representing an arp pattern. It then uses that arp pattern's logic to select the next arp note. It then adds one to `arpStep` and returns the `arpNotes` index chosen given the user selected arp pattern.


#### Nav Bar:
*Constants and Variables*

`NavItem`: A struct that describes a navigation button widget that takes the user between UI pages
- `const char *label`: The text displayed on this navigation button
- `enum ScreensEnum page`: The page that this button navigates the user to

`static const NavItem NAV_ITEMS[]`: An array of Navigation items, one for each UI button/UI page (minus the presets page)

`static constexpr int NAV_COUNT = sizeof(NAV_ITEMS) / sizeof(NAV_ITEMS[0])`: The number of navigation pages

`#define NAV_HEIGHT 30`: The height of the nav bar in pixels

`static lv_obj_t *navBar = nullptr`: Sets a null memory pointer where the navBar object will eventually be created in `navCreate()`

`static lv_obj_t *navBtns[NAV_COUNT]`: An array the size of `NAV_COUNT`

*Functions*

`void navUpdate(enum ScreensEnum id)`: If `navBar` has been assigned, it loops through each button in `NAV_ITEMS` and checks if their page against a `ScreensEnum` id. If they match, it marks that nav button's lv state as checked (toggled on). If not, it marks that nav button's lv state as unchecked.

`void goToPage(enum ScreensEnum id)`: Calls a sequence of functions which change the current UI page and update the nav bar:
- loadScreen(id)
- navUpdate(id)
- topBarUpdate(id)
- updatePitchUI()
- hookDropdowns()
- presetsUIHook()

`static void nav_btn_cb(lv_event_t *e)`: Every nav button calls this to find the correct `NAV_ITEMS[i].page` index to go to that page using `goToPage(enum ScreensEnum id)`

`void navCreate()`: Creates all of the LVGL visualization of the nav bar. Called once in `setup()`


#### Volume:
*Constants and Variables*

`#define VOLUME_START 0`: Initial volume at power on, initialized to 0

`#define VOLUME_PANEL_W 52`: Width of the volume panel in pixels

`#define AMY_VOLUME_MAX 2.0f`: AMY volume at the top of the volume slider
- AMY's default is 1, the max is 10, so a value of 2 gives some headroom

`#define CODEC_VOLUME 75`: Fixed codec output level (0-100)

`bool codecReady = false`: Set to `true` in `setup()` once the codec answers

`bool amyReady = false`: Set to `true` in `setup()` once AMY is started

`static int32_t masterVolume = VOLUME_START`: The master volume, initialized to `VOLUME_START` which is 0

`static lv_obj_t *volLabel = nullptr`: The label on the volume slider (initially set to a nullptr, but then assigned in `volumeCreate()`)

*Functions*

`void sendVolume()`: If AMY is ready, it takes the `masterVolume`, scales it using this equation: $\frac{\text{masterVolume}}{100}\times2.0$ which is controlled by the LVGL volume slider to AMY via an AMY message

`static void volume_cb(lv_event_t *e)`: Sets up the interaction between the LVGL volume slider, and also updates the LVGL volume text label

`void volumeCreate()`: Builds the UI visualization for the volume panel


#### Top Bar:
*Constants and Variables*

`static lv_obj_t *recBtn = nullptr, *undoBtn = nullptr, *statusLbl = nullptr, *presetsBtn = nullptr`: Memory allocations for the record button, undo button, mode label, and presets button, which all get assigned in `topBarCreate()`
- The mode label is the text in the `modeBtn` that says either "TEACH" or "PLAY"

`static lv_obj_t *modeBtn = nullptr`: A memory allocation for the mode button which gets assigned in `topBarCreate()`

`#define TOPBAR_HIDE_ON_PAGE SCREEN_ID_PRESETS`: The whole top bar is hidden in the presets page

*Functions*

`void topBarUpdate(enum ScreensEnum id)`: Called on page change. Checks if we are on the presets page, in which case we hide all of the top bar elements. Otherwise, we show them
- We do this by updating their `LV_OBJ_FLAG_HIDDEN`

`void setStatus(const char *text)`: Shows the text of the `statusLbl` given a text reference to either "TEACH" or "PLAY"

`void onRecord()`: Record a take, prints to Serial monitor that we have pressed the Record button

`void onUndo()`: Undoes a take, prints to Serial monitor that we have pressed the Undo button

`static void rec_cb(lv_event_t *e)`: Connects the record button to onRecord() in topBarCreate()

`static void undo_cb(lv_event_t *e)`: Connects the undo button to onUndo() in topBarCreate()

`static void mode_cb(lv_event_t *e)`: Connects the mode button to irisToggleMode() in topBarCreate()

`static void presets_cb(lv_event_t *e)`: Connects the Presets button to goToPage(SCREEN_ID_PRESETS) in topBarCreate()

`void topBarCreate()`: Builds all of the buttons and the mode label, called once in setup()


#### Dropdowns:
*Constants and Variables*

`#define MAX_DROPDOWNS 32`: The maximum number of dropdown widgets the code is equipped to deal with

`static lv_obj_t *hookedDropdowns[MAX_DROPDOWNS]`: Holds pointers to the dropdown widgets that already have `dropdown_open_cb` attached

`static int hookedCount = 0`: The number of hooked dropdown menus are recognized

*Functions*

`static void dropdown_open_cb(lv_event_t *e)`: Moves a dropdown's open list onto LVGL's system layer so that it overlays on top of other menu items

`static bool isHooked(lv_obj_t *dd)`: Takes in an LVGL object and returns whether or not it is hooked (if it is connected to `dropdown_open_cb`)

`static void hookDropdownsIn(lv_obj_t *obj)`: Given an LVGL object, it checks if the object is a dropdown menu, if it is not yet hooked, and if the total hooked dropdowns is less than `MAX_DROPDOWNS`. If those are all true, then it "hooks" the given dropdown to `dropdown_open_cb` and adds the new dropdown to `hookedDropdowns` while increasing the `hookedCount`. After checking the object itself, it calls itself on each of that object's children so that one call on a page reaches every dropdown on it

`void hookDropdowns()`: Goes through each page and calls `hookDropdownsIn(lv_obj_t *obj)` once per page to hook all dropdowns in each given page


#### Presets:
*Constants and Variables*

`#define MAX_PRESETS 16`: The max number of presets our program can hold

`#define PRESET_NAME_LEN 24`: The allocated length for a preset name (so essentially a maximum)

`Preset`: A struct that represents a user preset of some state of the AMY synth itself
- `char name[PRESET_NAME_LEN]`: The name of the preset
- `int32_t values[NUM_PARAMS]`: The AMY values for this preset's AMY synth state
- `int32_t ratio[3], filterTypes[3], pitchOffsets[3]`: This preset's FM pair ratios, filter types, and pitch offsets
- `int32_t perfMode, scale, startNote, relPitch, arpMin, arpMax, arpPat, arpSpeed`: This preset's performance mode, scale, base note, relative pitch, minimum arp value, maximum arp value, arp pattern, and arp speed

`static Preset presets[MAX_PRESETS]`: An array containing all of this user's presets

`static int presetCount = 0`: The current number of presets

`static int presetSel = -1`: The current preset selected (the program opens to not have chosen any presets)

`static Preferences presetStore`: The Preferences storage area that the presets are saved in

`static lv_obj_t *namePopup = nullptr, *nameTextarea = nullptr`: Two pointers, the former to the "name your preset" popup, and the latter to the text box where the typed name appears 

`static int renameIndex = -1`: Tells the name pop-up whether it's naming a new preset or renaming an existing one
- -1: you pressed Save, so this is the name for a new preset
- 0 or higher: you pressed Edit, and it's the position in `presets[]` of the preset being renamed

*Functions*

`void snapshotTo(int i)`: Saves a preset by taking all of the current AMY values and saving them to a preset object in the ith index of the `presets[]` array

`void applyPreset(int i)`: Recalls a saved preset by updating the current AMY state to the preset values of the preset at the given index `i` of `presets[]`

`void savePresetsToFlash()`: Writes the preset count and every preset to flash

`void loadPresetsFromFlash()`: Reads the saved presets back at startup

`static void setEnabled(lv_obj_t *btn, bool on)`: Greys out a given button if it is not "on"
- This is used to grey out the Load, Edit, and Delete buttons when a preset isn't selected, and activate them when one is selected

`void updatePresetButtons()`: Greys out the Load, Edit, and Delete buttons unless a preset is selected, using `setEnabled()` on each one

`static void preset_item_cb(lv_event_t *e)`: Runs when you tap a preset in the list. Selects the entry you tapped and highlights it blue
- It then calls `updatePresetButtons()` so that Load, Edit, and Delete become active

`void rebuildPresetList()`: If the Presets page's list exists, it clears the old list and then goes through each preset and generates a button for each preset's entry. Finally, it calls `updatePresetButtons()`

`static void close_msgbox_cb(lv_event_t *e)`: Closes a message box when you press its OK button

`void showMessage(const char *title, const char *text)`: Displays a pop-up message box with the given title and text and an OK button to close it

`void deletePreset(int i)`: Deletes the preset at the given index and then calls `rebuildPresetList()` to rebuild the list without the deleted preset

`static void delete_confirm_cb(lv_event_t *e)`: Runs if a button in the delete confirmation pop-up is pressed. If "Delete" was pressed, it runs `deletePreset()` to delete that preset. If "Cancel" is pressed it doesn't delete
- Either way it closes the confirmation pop-up

`static void closeNamePopup()`: Closes the "name your preset" keyboard pop-up

`static void name_keyboard_cb(lv_event_t *e)`: It runs on every keyboard event, but it only acts when you press ✕ or ✓. On ✓, it takes what you typed and either saves a new preset or renames one

`void openNamePopup(const char *startText, int rename)`: Draws the full-screen keyboard name pop-up on the system layer so it covers everything

`static void save_preset_cb(lv_event_t *e)`: Runs when you tap the Save button. It checks if there is room for another preset and then opens the naming pop-up

`static void load_preset_cb(lv_event_t *e)`: If a preset is selected, it applies that preset and confirms to the Serial monitor that a preset has been loaded

`static void edit_preset_cb(lv_event_t *e)`: If a preset is selected, it calls `openNamePopup()` so the user can rename the preset

`static void delete_preset_cb(lv_event_t *e)`: If a preset is selected, it opens the delete confirmation pop-up

`void presetsUIHook()`: Sets up the Presets page the first time it exists. It sets up the list container from the EEZ UI, connects the four buttons to their given functions, and calls `rebuildPresetList()` to build the presets list


#### EEZ UI to Variable Connection:
`extern "C" { ... }`: Defines each interactive UI widget's and value label's necessary getter and setter function and gives them all plain C names so screens.c can recognize them
- The labels only have getter functions

*Macro Calls*

Mix page sliders: `EEZ_PARAM(a_level, P_A_LEVEL)`, `EEZ_PARAM(b_level, P_B_LEVEL)`, `EEZ_PARAM(c_level, P_C_LEVEL)`: Creates a getter and setter for each FM pair's level

Mix page value labels: `EEZ_LABEL(a_level_value, P_A_LEVEL)`, `EEZ_LABEL(b_level_value, P_B_LEVEL)`, `EEZ_LABEL(c_level_value, P_C_LEVEL)`: Creates a getter for each FM pair's level label

Sources page sliders: `EEZ_PARAM(a_mod_index, P_A_MOD_INDEX)` ... `EEZ_PARAM(c_feedback, P_C_FEEDBACK)`: Creates a getter and setter for each FM pair's modulation index and feedback

Sources page value labels: `EEZ_LABEL(a_mod_index_value, P_A_MOD_INDEX)` ... `EEZ_LABEL(c_feedback_value, P_C_FEEDBACK)`: Creates a getter for each FM pair's modulation index and feedback labels

Sources page ratio dropdowns: `EEZ_RATIO(a_ratio, 0)`, `EEZ_RATIO(b_ratio, 1)`, `EEZ_RATIO(c_ratio, 2)`: Creates a getter and setter for each FM pair's ratio

Pitch offset dropdowns: `EEZ_PITCH_OFFSET(pitch_offset_a, 0)`, `EEZ_PITCH_OFFSET(pitch_offset_b, 1)`, `EEZ_PITCH_OFFSET(pitch_offset_c, 2)`: Creates a getter and setter for each FM pair's pitch offset

Filters page sliders: `EEZ_PARAM(global_cutoff, P_GLOBAL_CUTOFF)` ... `EEZ_PARAM(fe_decay, P_FE_DECAY)`: Creates a getter and setter for the global filter resonance, envelope amount and decay, and each FM pair's relative filter cutoff

Filters page value labels: `EEZ_LABEL(global_resonance_value, P_GLOBAL_RESONANCE)` ... `EEZ_LABEL(fe_decay_value, P_FE_DECAY)`: Creates a getter for the global filter resonance label, global envelope amount label, global decay label, and each FM pair's relative filter cutoff labels

Filters page type dropdowns: `EEZ_FILTER_TYPE(a_filter_type, 0)`, `EEZ_FILTER_TYPE(b_filter_type, 1)`, `EEZ_FILTER_TYPE(c_filter_type, 2)`: Creates a getter and setter for each FM pair's filter type

FX page sliders: `EEZ_PARAM(vibrato_depth, P_VIBRATO_DEPTH)` ... `EEZ_PARAM(reverb, P_REVERB)`: Creates a getter and setter for the global vibrato rate and depth, detune, chorus, echo, and reverb

FX page value labels: `EEZ_LABEL(vibrato_depth_value, P_VIBRATO_DEPTH)` ... `EEZ_LABEL(reverb_value, P_REVERB)`: Creates a getter for the global vibrato rate and depth labels, detune label, chorus label, echo label, and reverb label

*Functions*

`const char *get_var_global_cutoff_value()`: A getter for global cutoff that shows the frequency as scaled by `sliderToCutoff()`

`int32_t get_var_performance_mode()`: A getter for the performance mode

`void set_var_performance_mode(int32_t v)`: A setter for the performance mode

`int32_t get_var_scale()`: A getter for the selected scale

`void set_var_scale(int32_t v)`: A setter for the selected scale

`int32_t get_var_arp_pattern()`: A getter for the arp pattern

`void set_var_arp_pattern(int32_t v)`: A setter for the arp pattern

`int32_t get_var_starting_note()`: A getter for the starting note

`void set_var_starting_note(int32_t v)`: A setter for the starting note

`const char *get_var_starting_note_value()`: A getter for the starting note value label

`int32_t get_var_relative_pitch()`: A getter for the relative pitch

`void set_var_relative_pitch(int32_t v)`: A setter for the relative pitch

`const char *get_var_relative_pitch_value()`: A getter for the relative pitch value label

`int32_t get_var_arp_range_min()`: A getter for the minimum arp range

`int32_t get_var_arp_range_max()`: A getter for the maximum arp range

`void set_var_arp_range_min(int32_t v)`: A setter for the minimum arp range

`void set_var_arp_range_max(int32_t v)`: A setter for the maximum arp range

`const char *get_var_arp_range_min_value()`: A getter for the minimum arp range value label

`const char *get_var_arp_range_max_value()`: A getter for the maximum arp range value label

`int32_t get_var_arp_speed()`: A getter for the arp speed

`void set_var_arp_speed(int32_t v)`: A setter for the arp speed

`const char *get_var_arp_speed_value()`: A getter for the arp speed value label


#### Display and Touchscreen:
*Constants and Variables*

`ST77922 mylcd = ST77922()`: Creates an `ST77922` object that contains information about the screen and a set of actions that you can perform on the screen
- Sends pixels to the display

`ST77922_TOUCH touch_st77922`: Creates an `ST77922_TOUCH` object that contains information about the touchscreen and a set of actions that you can perform on the touchscreen
- Reads finger positions from the touch chip

*Functions*

`void my_display_flush(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p)`: Copies the pixels LVGL just drew into `panelBuf`, rotating them from landscape to portrait. Once LVGL's last strip of redrawn pixels arrives, it sends the whole frame to the screen using `mylcd.Fill_Colors()`
- Finally, it tells LVGL it's done using `lv_disp_flush_ready()` so LVGL knows it can reuse its drawing buffer

`void my_touchpad_read(lv_indev_drv_t *indev_driver, lv_indev_data_t *data)`: Reads the current touch screen x and y values and sends the touch screen's state (pressed or released) and its current x and y coordinates to LVGL's indev data memory location
- Finally, it clears the stored touch points after reading them


#### Iris:
*Constants and Variables*

`#define IRIS_INPUTS 4`: The number of iris inputs

`#define IRIS_HIDDEN 32`: The size of iris's internal network

`#define IRIS_MAX_POSES 16`: The maximum number of iris poses you can record

`#define IRIS_INTERVAL_MS 20`: How often Play mode updates the sound, in ms

`#define ACTIVITY_MAX 5.0f`: The maximum value activity can be so that it doesn't overpower the tilt values

`Learned`: A struct that represents one setting iris learns
- `int param`: Which `params[]` index it is (-1 if it isn't one)
- `int32_t *var`: A pointer to the variable for settings outside `params[]`
- `int32_t lo`: The parameter's slider minimum
- `int32_t hi`: The parameter's slider maximum

`static const Learned LEARNED[]`: The list of every setting iris learns. These are its outputs

`static constexpr int IRIS_OUTPUTS`: The size of `LEARNED[]`

`static unsigned char irisMemory[IRIS_ARENA(IRIS_INPUTS, IRIS_HIDDEN, IRIS_OUTPUTS, IRIS_MAX_POSES)]`: The block of memory iris has allocated, sized by `IRIS_ARENA`

`static iris *irisModel = nullptr`: A pointer to the iris model, set in `irisBegin()`

`static IrisMotionInputs irisMotionInputs`: The `IrisMotionInputs` object that scales the inputs

`static bool irisPlaying = false`: `false` means TEACH mode, `true` means PLAY mode

`static bool fsReady = false`: `true` once LittleFS has started

`static float recIn[IRIS_MAX_POSES][IRIS_INPUTS]`: The recorded poses: each pose's 4 inputs

`static float recOut[IRIS_MAX_POSES][IRIS_OUTPUTS]`: Each pose's setting values, scaled 0-1

`static int32_t recCount = 0`: How many poses are recorded

`static Preferences irisStore`: The Preferences storage area

`#define IRIS_LAM0 5.1e-4f`: The ridge value for the fast trainer

`static unsigned char irisScratch[IRIS_ELM_SCRATCH(IRIS_HIDDEN, IRIS_OUTPUTS)]`: Working memory for the fast trainer (`iris_train_elm`)

*Functions*

`int32_t learnedGet(int i)`: Returns the current value of learned setting `i`

`void learnedSet(int i, int32_t v)`: Sets learned setting `i`. For a `params[]` setting it also sends the change to AMY

`void irisInputs(float *in)`: Fills `in` with the current tilt and activity from `featherMotion::features`

`void irisRetrain()`: Clears iris, re-adds every pose, trains, and saves the poses to flash

`void irisShowStatus()`: Sets the mode button's text. Ex: "TEACH (3)". Button color is grey for TEACH and green for PLAY

`void irisBegin()`: Creates the iris model, loads the poses saved last time, retrains, and shows the status

`void irisRecord()`: Checks that it is receiving from the Feather, that you're in TEACH mode, and that there is room for a new pose. It then saves the current pose and retrains

`void irisUndo()`: Removes the last pose and retrains. With none left, it switches to TEACH mode if it was in PLAY mode

`void irisToggleMode()`: Switches between TEACH and PLAY. It won't switch to PLAY if there are no poses recorded

`void irisUpdate()`: In PLAY, turns the current motion into setting values and applies any that changed

`void irisPresetPath(int i, char *buf, size_t len)`: Makes the file name for preset i's poses

`void irisSaveToPreset(int i)`: Writes the current poses into preset i's file

`void irisLoadFromPreset(int i)`: Reads preset i's poses back, then retrains

`void irisDeletePresetFile(int removed, int countBefore)`: Deletes a preset's pose file and renames the later files down by one


#### Update Synth State:
*Functions*

`void updateSynthSound(int note)`: Plays `note` on all three FM pairs after updating the filter cutoffs for that note


#### setup():
1. Serial: Starts Serial at 115200 baud so the board can print messages
2. Screen backlight: Turns on the screen's backlight
3. Display (`mylcd`) and the full-screen buffer (`panelBuf`): Starts the display, sets it to portrait, clears it to black, reads its size, and sets aside a screen buffer in PSRAM
4. I2C and touchscreen (`touch_st77922`): Starts the touch controller which is rotated to match the landscape UI
5. LVGL (draw buffer, display driver, touch input driver): Starts LVGL, creates its draw buffer and connects `my_display_flush` and `my_touchpad_read` to it
6. EEZ UI (`ui_init()`): Builds the EEZ pages and opens the Mix page on startup
7. Nav bar, volume panel, and top bar: Builds the three overlays
8. Dropdowns and Pitch page: Hooks the dropdowns so their lists open above the overlays
9. LittleFS and presets: Starts the file system for iris pose files, loads saved presets from flash, and sets up the Presets page
10. ES8311 codec: Starts the audio codec and sets its fixed output volume
11. ESP-NOW receiver (`featherMotion::begin()`): Starts listening for the Feather's motion packets
12. AMY engine and volume: Configures AMY's I2S output, starts it, and sends the volume slider's current level
13. FM pairs and vibrato LFO oscillators: Sets up each pair's modulator, carrier, and ALGO oscillators, and connects the 5 hz vibrato LFO to each pair
14. Sending all parameters, ratios, and filter types: Sends all AMY parameters so the sound matches the UI
15. Iris (`irisBegin()`): Creates the iris model and loads the poses from last time


#### loop():
1. LVGL clock (`lv_tick_inc`): Tells LVGL how much time has passed, so its timers and animations work
2. LVGL and EEZ updates (`lv_timer_handler()`, `ui_tick()`, `tickArpSpeed()`): Redraws the screen, handles touches, updates the EEZ widgets from their variables
3. Performance mode change check (`entering`): Notices when the mode changes and resets the pitch bend when leaving Continuous
4. Arpeggiator timer: In Arpeggiate mode, plays the next arp note every $\frac{60000}{\text{BPM}}\text{ms}$
5. Quantized and Continuous pitch checks: Every 10 ms, or right away when entering a mode, runs `playQuantized()` or `playContinuous()`
6. Feather motion update (`featherMotion::update()`): Every 10 ms, reads the newest Feather packet and updates the tilt and activity
7. Motion print to Serial: Once a second, prints the motion values to Serial (or "waiting" if no data is arriving)
8. Iris Play update (`irisUpdate()`): Every 20 ms, runs `irisUpdate()` so that in Play mode the motion controls the sound


---

## Other Scripts

#### IrisInstrument
`FeatherMotion.h`: Receives the Feather's IMU packets over ESP-NOW, keeps only the newest one, and turns it into smoothed tilt and activity. `fresh()` reports whether data is still arriving

`IrisMotionInputs.h`: Scales iris's inputs to the range covered by the recorded poses

`iris.h`: The iris ML library. Stores poses, trains an ML model on them, and predicts setting values from new motion

`ES8311.h`, `ES8311.cpp`: Driver for the ES8311 audio codec

`ST77922.h`, `ST77922.cpp`: Driver for the ST77922 display chip

`ST77922_Touch.h`, `ST77922_Touch.cpp`: Driver for the touch chip

`src/ui/`: The EEZ studio files that build the UI pages, widgets, and variable links
