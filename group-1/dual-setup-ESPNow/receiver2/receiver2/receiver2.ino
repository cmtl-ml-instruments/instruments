#include <esp_now.h>
#include <WiFi.h>
#include <Preferences.h>
#include "iris.h"
#include <String>
#include <Arduino.h>

// Board: Adafruit ESP32-S3 NO PSRAM
// MAPPING
// 1. handle linear acceleration -> inversely to duration: ms, 2-3000 
// 2. end angular velocity -> exponentially to density: grain/s, 1-200
// 3. end angular accel -> proportionally to bandwidth: midi 0-80
// 4. handle linear height -> proportionally to pitch: midi, 12-108 (C0-C8)
// 1-3 can be exponential, 4 linear. In between states will help solidify that.


// Configuration
#define INPUTS  4        // numbers from the sensor (Mag Accel, Mag Gyro, Mag Alpha, Pos Y)
#define OUTPUTS 4        // numbers iris controls
#define POSES   3        // rows you will teach
#define SAVE    0        // BOOT button on the display board
const float g = 9.80665; // acceleration due to gravity

/* TARGET POSES: */
float sounds[][4] = {
    // {Duration, Density, Bandwidth, Pitch}
  {1, 0, 0, 0.3},  // 1. Hanging still, low position -> Silence
  {0.5, 0.9, 0, 0.5},  // 2. steady, fast spinning,  medium position -> Sustained formant
  {0.8, 0.02, 1, 0.8}   // 3. erratic fast spinning, high position -> sparse noise. // CHANGED FOR SOUND
};

// Toggle helper messages for monitor
bool monitor_debug = false;

// Global Objects
Preferences flash;
unsigned char saved[2048]; // Buffer to store the model in flash memory

// IRIS Configuration
unsigned char memory[IRIS_ARENA(INPUTS, 12, OUTPUTS, POSES)];
iris *k;

/* GLOBALS FOR TEAMMATE'S CALCULUS MATH */
unsigned long prevMillis = 0;
float prev_gx = 0, prev_gy = 0, prev_gz = 0;
float prev_ghx = 0, prev_ghy = 0, prev_ghz = 0; // Gyroscope data from Handle IMU
float vx = 0, vy = 0, vz = 0; 
float px = 0, py = 0, pz = 0; 

// Things for an averaging array to try to avoid sensor drift.
// const int history = 1000;
// float ay_history[history] = {};
// int write_index = 0;
float avg_ay = 0; // average of ay's
long num_vals = 1;
// fill with 9 (approx average)

// Orientation initialization. Press reset to calibrate
// Tentative calibration orientation is so that flat area is directly perpendicular with vertical.
// angles relative to the absolute vertical direction.
// update these. they may be wrong.
float theta_x = PI/2, theta_y = -PI/2, theta_z = 0;
// acceleration (m/s^2) relative to the ground.
float offset_ax = 0, offset_ay = 0, offset_az = 0;

// State tracker to prevent flooding the Serial Monitor with text
int last_taught = -1;

// The incoming data packet structure (MUST exactly match the sender)
typedef struct struct_message {
  float ax; float ay; float az;
  float ghx; float ghy; float ghz;
  float gx; float gy; float gz;
} struct_message;
struct_message incomingData;

// Global flags and variables to safely transfer ESP-NOW data to the main loop
volatile bool newData = false;
float live_ax = 0, live_ay = 0, live_az = 0; // linear acceleration (m/s^2) of the handle gyroscope relative to freefall
float live_ghx = 0, live_ghy = 0, live_ghz = 0;
float live_gx = 0, live_gy = 0, live_gz = 0; // angular velocity of end gyroscope

// ESP-NOW Callback
void OnDataRecv(const esp_now_recv_info_t *esp_now_info, const uint8_t *incoming, int len) {
  memcpy(&incomingData, incoming, sizeof(incomingData));
  live_ax = incomingData.ax; live_ay = incomingData.ay; live_az = incomingData.az;
  live_ghx = incomingData.ghx; live_ghy = incomingData.ghy; live_ghz = incomingData.ghz;
  live_gx = incomingData.gx; live_gy = incomingData.gy; live_gz = incomingData.gz;
  newData = true;
}

// Math Helpers
float scale_val(float val, float out_low, float out_high) {
  return out_low + (val * (out_high - out_low));
}

float mag(float x, float y, float z) {
  return sqrt((x*x) + (y*y) + (z*z));
}


void read_sensor(float *in) {
  // Using and angular velocity of end gyroscope from Feather ESPNOW
  // in: array to write to.
  // Fill in with the physical parameter values.
  unsigned long currentMillis = millis();
  float delta_t = (currentMillis - prevMillis) / 1000.0;
  // in[0]: Linear acceleration magnitude
  in[0] = mag(live_ax, live_ay, live_az);
  // in[1]: Magnitude of angular velocity
  in[1] = mag(live_gx, live_gy, live_gz);
  // in[2]: Magnitude of angular acceleration (alpha = dw / dt)
  float dwx = live_gx - prev_gx;
  float dwy = live_gy - prev_gy;
  float dwz = live_gz - prev_gz;
  float alphax = dwx / delta_t;
  float alphay = dwy / delta_t;
  float alphaz = dwz / delta_t;
  in[2] = mag(alphax, alphay, alphaz);

  // in[3]: Linear position via double integration
  // Step 1: update orientation angle by integrating angular vel of Handle IMU
  // dwx+ changes the y angle and z angle
  // dwx = live_ghx - prev_ghx;
  // dwy = live_ghy - prev_ghy;
  // dwz = live_ghz - prev_ghz;
  
  // theta_x += dwy * delta_t;
  // theta_y += dwx * delta_t;
  // theta_z += (dwx + dwy) * delta_t;
  // Step 2: cancel out vertical components of gravity from the g-force measure
  // Note this requires w to be in radians/s
  // offset_ax = live_ax - g*cos(theta_x);
  // offset_ay = live_ay - g*cos(theta_y);
  // offset_az = live_az - g*cos(theta_z);
  // Step 3: doubly integrate acceleration to get position.
  // vx += delta_t * offset_ax; 
  // vy += delta_t * offset_ay;
  // vz += delta_t * offset_az;
  // px += vx * delta_t;
  // py += vy * delta_t;
  // pz += vz * delta_t;

// don't move orientation of gyroscope on handle

  // float old_val = ay_history[write_index];
  // avg_ay = ((avg_ay * history) + new_val - old_val) / history;
  if (num_vals < 1000) {
    // average is after 5000 samples
    avg_ay = ((avg_ay * num_vals) + live_ay) / (num_vals+1);
    num_vals += 1;
  }
  offset_ay = live_ay - avg_ay;
  // vy += offset_ay * delta_t;  // this keeps making it drift.
  py += offset_ay * delta_t * delta_t;
  // String pos_names[] = {"live_ay", "avg_ay", "offset_ay", "posY"};
  // float pos_val[] = {live_ay, avg_ay, offset_ay, py};
  // plot(pos_val, pos_names, 4);
// gyroscope has to be facing flat.
  in[3] = py;
  // ay_history[write_index] = live_ay;
  // write_index = (write_index + 1) % history;

  prevMillis = currentMillis;
  prev_gx = live_gx;
  prev_gy = live_gy;
  prev_gz = live_gz;
}

void send_scaled(const float *out) {
  // Question for Kyle: do inputs have to be 0-1 too?
  // Consider moving this back into max for the prototypability aspect. Or keep this here and use it at the end.
  float duration  = scale_val(out[0], 10, 3000);
  float density   = scale_val(out[1], 1, 50);
  float bandwidth = scale_val(out[2], 0, 30);
  float pitch     = scale_val(out[3], 12, 77); // limited for now with max patch limitations

  Serial.print(duration);  Serial.print(' ');
  Serial.print(density);   Serial.print(' ');
  Serial.print(bandwidth); Serial.print(' ');
  Serial.println(pitch);
  Serial.println();
}

void plot(float *vars, String names[], int size) {
  // print all inputs to serial monitor labelled with names
  // Pre: vars and names are nonempty and have the same length (size).
  // works for the plotter.
    // MUST NOT PRINT ANYWHERE ELSE.
  // Plotter expects a specific format.
  for(int i = 0; i < size; i++) {
    Serial.print(names[i]);
    Serial.print(":");
    Serial.print(vars[i]);
    Serial.print(",");
  }
  Serial.println();
}

// Need an SD card to save the state. Should training be part of the loop?
void setup() {
  Serial.begin(115200);
  pinMode(SAVE, INPUT_PULLUP);
  
//  Serial.println("\n--- SYSTEM BOOTING ---");
  
  // Initialize ESP-NOW
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
  //  Serial.println("Error initializing ESP-NOW");
    return;
  }
  esp_now_register_recv_cb(OnDataRecv);

  // Initialize Neural Network
  k = iris_init(memory, sizeof memory, INPUTS, 12, OUTPUTS, POSES, 1234);

  // flash storage, just in case board loses power
  flash.begin("iris");                                         
  size_t size = flash.getBytes("model", saved, sizeof saved);  
  if (size > 0) {
    iris_load(k, saved, size);    
  //  Serial.println("Found saved model in flash! Jumping directly to PLAY MODE.");                 
  } else {
    // Serial.println("No saved model found. Entering TEACH MODE.");
  }
  
  prevMillis = millis();
  // initialize position memory array.
  // for (int i = 0; i < history; i++) {
  //   ay_history[i] = 9;
// }
}

void loop() {
  if (!newData) {
      return;
  }
  newData = false; 
  float in[INPUTS];
  read_sensor(in);

  // String all_names[] = {"ax", "ay", "az", "thetax", "thetay", "thetaz", "offset_ax", "offset_ay", "offset_az"};
  // float all_val[] = {live_ax, live_ay, live_az, theta_x, theta_y, theta_z, offset_ax, offset_ay, offset_az};
  // plot(all_val, all_names, 9);
  // String w_names[] = {"x", "y", "z"};
  // float w_val[] = {live_gx, live_gy, live_gz};
  // plot(w_val, w_names, 3);
  // String in_names[] = {"handle-acc", "end-w", "end-alpha", "handle-z"};
  // plot(in, in_names, 4);

  // Training Iris
  float out[OUTPUTS];
  int taught = iris_count(k);                    
   // TEACH MODE
  if (taught < POSES) {
    
    // Print instructions only once per pose
    if (taught != last_taught) {
      // Serial.println();
      // Serial.print("--- READY FOR POSE ");
      // Serial.print(taught + 1);
      // Serial.println(" ---");
      // Serial.println("Perform the physical gesture, then press BOOT to record...");
      last_taught = taught;
    }
    
    send_scaled(sounds[taught]);                 
    
    // Press BOOT button on the Display Board to save the pose
    if (digitalRead(SAVE) == LOW) {     
      // Serial.print(">> RECORDING POSE ");
      // Serial.print(taught + 1);
      // Serial.println("...");
                    
      iris_record(k, in, sounds[taught]);        
      while (digitalRead(SAVE) == LOW) delay(10); // Wait until you let go
      
      // Serial.println(">> Pose saved!");

      if (taught + 1 == POSES) {                 
        // Serial.println(">> All poses recorded! TRAINING NEURAL NETWORK...");
        iris_train(k);                           
        size_t size = iris_save(k, saved, sizeof saved);
        flash.putBytes("model", saved, size);    
        // Serial.println(">> Training complete & saved to flash! ENTERING PLAY MODE.");
      }
    }
  } else {                                       // PLAY MODE
    iris_predict(k, in, out);                    
    send_scaled(out);
    
    if (digitalRead(SAVE) == LOW) {              // FORGET MODE
      // Serial.println("\n>> Hold BOOT for 3 seconds to FORGET model...");
      delay(3000);
      if (digitalRead(SAVE) == LOW) {            
        // Serial.println(">> ERASING MODEL...");
        iris_clear(k);
        flash.clear();
        last_taught = -1; // Reset tracker so it prints instructions again
        // Serial.println(">> Model erased. Rebooting into TEACH MODE.");
        while (digitalRead(SAVE) == LOW) delay(10);
      } else {
        // Serial.println(">> Erase canceled.");
      }
    }
  }
}