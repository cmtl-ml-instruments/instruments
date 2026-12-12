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

double xPos = 0, yPos = 0, zPos=0;
uint16_t BNO055_SAMPLERATE_DELAY_MS = 10; //how often to read data from the board **************
uint16_t PRINT_DELAY_MS = 20; // how often to print the data
uint16_t printCount = 0; //counter to avoid printing every 10MS sample

//velocity = accel*dt (dt in seconds)
//position = 0.5*accel*dt^2
double ACCEL_VEL_TRANSITION =  (double)(BNO055_SAMPLERATE_DELAY_MS) / 1000.0;
double ACCEL_POS_TRANSITION = 0.5 * ACCEL_VEL_TRANSITION * ACCEL_VEL_TRANSITION;
double DEG_2_RAD = 0.01745329251; //trig functions require radians, BNO055 outputs degrees


/* TARGET POSES: */
float sounds[][4] = {
    // {Duration, Density, Bandwidth, Pitch}
  {1, 0, 0, 0.3},  // 1. Hanging still, low position -> Silence
  {0.1661, 0.9, 0, 0.5},  // 2. steady, fast spinning,  medium position -> Sustained formant
  {0.003, 1, 0.9, 0.9}   // 3. erratic fast spinning, high position -> sparse noise.
};

// Toggle helper messages for monitor
bool monitor_debug = false;

// Global Objects
Preferences flash;
unsigned char saved[2048]; // Buffer to store the model in flash memory

// IRIS Configuration
unsigned char memory[IRIS_ARENA(INPUTS, 12, OUTPUTS, POSES)];
iris *k;

/* GLOBALS FOR CALCULUS MATH */
float prev_gx = 0, prev_gy = 0, prev_gz = 0;
float prev_ghx = 0, prev_ghy = 0, prev_ghz = 0; // Gyroscope data from Handle IMU
// float vx = 0, vy = 0, vz = 0; 
// float px = 0, py = 0, pz = 0; 


// State tracker to prevent flooding the Serial Monitor with text
int last_taught = -1;

// The incoming data packet structure (MUST exactly match the sender)
typedef struct struct_message {
  float ax; float ay; float az; // accel from handle (compass)
  float gx; float gy; float gz; // gyro from the end (lsm6dsox)
  float ox; float oy; float oz; // orientation from handle (compass)
} struct_message;
struct_message incomingData;

// Global flags and variables to safely transfer ESP-NOW data to the main loop
volatile bool newData = false;
float live_ax = 0, live_ay = 0, live_az = 0; // linear acceleration of the handle gyroscope
float live_ox = 0, live_oy = 0, live_oz = 0;
float live_gx = 0, live_gy = 0, live_gz = 0; // angular velocity of end gyroscope

// ESP-NOW Callback
void OnDataRecv(const esp_now_recv_info_t *esp_now_info, const uint8_t *incoming, int len) {
  memcpy(&incomingData, incoming, sizeof(incomingData));
  live_ax = incomingData.ax; live_ay = incomingData.ay; live_az = incomingData.az; // LINEAR acceleration thanks to sensor fusion.
  // live_ghx = incomingData.ghx; live_ghy = incomingData.ghy; live_ghz = incomingData.ghz;
  live_gx = incomingData.gx; live_gy = incomingData.gy; live_gz = incomingData.gz;
  live_ox = incomingData.ox; live_oy = incomingData.oy; live_oz = incomingData.oz;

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
  // in: array to write to. // Fill in with the physical parameter values.
  // in[0]: Linear acceleration magnitude
  in[0] = mag(live_ax, live_ay, live_az);
  // in[1]: Magnitude of angular velocity
  in[1] = mag(live_gx, live_gy, live_gz);
  // in[2]: Magnitude of angular acceleration (alpha = dw / dt)
  float dwx = live_gx - prev_gx;
  float dwy = live_gy - prev_gy;
  float dwz = live_gz - prev_gz;
  float alphax = dwx / ACCEL_VEL_TRANSITION;
  float alphay = dwy / ACCEL_VEL_TRANSITION;
  float alphaz = dwz / ACCEL_VEL_TRANSITION;
  in[2] = mag(alphax, alphay, alphaz);
  prev_gx = live_gx;
  prev_gy = live_gy;
  prev_gz = live_gz;

  // in[3]: HANDLE Linear position via double integration
  //velocity = accel*dt (dt in seconds)
  //position = 0.5*accel*dt^2
  float ax = live_ax;
  float ay = live_ay;
  float az = live_az;

  // using a lower threshold of 0.15 to help avoid jitters
  if (fabs(ax) < 15.0f) ax = 0.0f;
  if (fabs(ay) < 15.0f) ay = 0.0f;
  if (fabs(az) < 15.0f) az = 0.0f;
  // float vals[] = {ax, ay, az};
  // String names[] = {"ax", "ay", "az"};
  // plot(vals, names, 3);

  xPos = xPos + ACCEL_POS_TRANSITION * ax;
  yPos = yPos + ACCEL_POS_TRANSITION * ay;
  zPos = zPos + ACCEL_POS_TRANSITION * az;
  in[3] = zPos;
}

void send_scaled(const float *out) {
  // Question for Kyle: do inputs have to be 0-1 too?
  // Consider moving this back into max for the prototypability aspect. Or keep this here and use it at the end.
  float duration  = scale_val(out[0], 2, 3000);
  float density   = scale_val(out[1], 1, 200);
  float bandwidth = scale_val(out[2], 0, 80);
  float pitch     = scale_val(out[3], 12, 108);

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
}

void loop() {
  unsigned long tStart = micros();
  if (!newData) {
      return;
  }
  newData = false; 
  

  float in[INPUTS];
  read_sensor(in);



 if (printCount * BNO055_SAMPLERATE_DELAY_MS >= PRINT_DELAY_MS) {
    // all printing here
    // String names[] = {"handle-acc", "end-w", "end-alpha", "handle-z"};
    // plot(in, names, 4);

    // float vals[] = {live_ax, live_ay, live_az};
    // String names[] = {"ax", "ay", "az"};
    // plot(vals, names, 3);

  // Training Iris
  // map_with_iris(in) late



    printCount = 0;
  }
  else {
    printCount = printCount + 1;
  }
  while ((micros() - tStart) < (BNO055_SAMPLERATE_DELAY_MS * 1000))
  {
    //poll until the next sample is ready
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
      // out = sounds[taught];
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

}