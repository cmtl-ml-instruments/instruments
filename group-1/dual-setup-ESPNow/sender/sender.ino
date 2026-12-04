#include <Wire.h>
#include <Adafruit_LSM6DSOX.h>
#include <esp_now.h>
#include <WiFi.h>
#include <Adafruit_Sensor.h>
// #include <Adafruit_BNO055.h>
// #include <utility/imumaths.h>
// #include "BNO055_support.h"
#include <7Semi_BNO055.h>

// --- HARDWARE SETUP ---
// PCA9548 MUX (0 through 7). It's numbered on the board, change code here to match which port it's plugged into on the MUX
#define HANDLE_MUX_PORT 7
#define END_MUX_PORT    0
#define BNO055_I2C_ADDR1 0x28
#define BNO055_I2C_ADDR2 0x29
#define BNO055_I2C_ADDR BNO055_I2C_ADDR2

// The default address is 0x6A. The one with the solder blob is 0x6B.
#define HANDLE_IMU_ADDR 0x28 
#define END_IMU_ADDR    0x6A 

// The standard I2C address for the Adafruit PCA9548A MUX
#define MUX_ADDR 0x70

// We want the HANDLE IMU to read the acceleration values and the END IMU to read the gyroscope values

// Adafruit_LSM6DSOX imu_handle;
Adafruit_LSM6DSOX imu_end;
BNO055_7Semi imu_handle;  // imported from basic.ino from examples section of 7Semi library


// MAC ADDRESS for 2.8 inch Display: 14:C1:9F:D0:32:70
// uint8_t receiverAddress[] = {0x14, 0xC1, 0x9F, 0xD0, 0x32, 0x70}; sam's board
uint8_t receiverAddress[] = {0x44, 0x1B, 0xF6, 0xCF, 0x6F, 0x68};  // talal board


typedef struct struct_message {
  float ax; float ay; float az; // accel from handle (compass)
  float gx; float gy; float gz; // gyro from the end (lsm6dsox)
  float ox; float oy; float oz; // orientation from handle (compass)
} struct_message;

struct_message myData;
esp_now_peer_info_t peerInfo;

void OnDataSent(const esp_now_send_info_t *info, esp_now_send_status_t status) {
  // Callback left blank to save CPU cycles
}

// Helper function to tell the MUX which port to open
void tcaselect(uint8_t port) {
  //if (port > 7) return;
  Wire.beginTransmission(MUX_ADDR);
  Wire.write(1 << port);
  Wire.endTransmission();
}

void setup() {
  Serial.begin(115200);
  while (!Serial) delay(10);
  Serial.println("FEATHER BOOTED");

  // Power on the Feather's STEMMA QT port and init I2C
  pinMode(7, OUTPUT);
  digitalWrite(7, HIGH);                         
  Wire.begin(3, 4);   
  Wire.setClock(100000);                           
  delay(800); // Give the MUX and both IMUs time to power up                                     
  
  // 1. Initialize the Handle IMU - REMOVED for now - this was using lsm6dsox
  // tcaselect(HANDLE_MUX_PORT);
  // if (!imu_handle.begin_I2C(HANDLE_IMU_ADDR, &Wire)) { 
  //   Serial.println("No IMU found for the Handle: check the cable, port, and solder address");
  //   while(1) delay(10);
  // }
  // imu_handle.setAccelRange(LSM6DS_ACCEL_RANGE_16_G); 

  // // 1. Initialize Compass BNO055 using Adafruit Library
  // if(!bno.begin())
  // {
  //   /* There was a problem detecting the BNO055 ... check your connections */
  //   Serial.print("Ooops, no BNO055 detected ... Check your wiring or I2C ADDR!");
  //   while(1);
  // }
  
  // delay(1000);
    
  // bno.setExtCrystalUse(true);

  // 1. Initialize handle IMU as Compass BNO055 using 7Semi Library

  // 2. Initialize the End IMU
  tcaselect(END_MUX_PORT);
  if (!imu_end.begin_I2C(END_IMU_ADDR, &Wire)) { 
    Serial.println("No IMU found for the End: check the cable, port, and solder address");
    while(1) delay(10);
  }
  imu_end.setAccelRange(LSM6DS_ACCEL_RANGE_16_G);

  tcaselect(HANDLE_MUX_PORT);
  if (!imu_handle.begin()) {
    Serial.println(F("ERROR: BNO055 not found"));
    while (1) { delay(1000); }
  }
  Serial.println("BNO55 found!");
  // change later to different mode for just accel and gyro
  imu_handle.setMode(Mode::NDOF);

  // 2. Initialize the End IMU
  // tcaselect(END_MUX_PORT);
  // if (!imu_end.begin_I2C(END_IMU_ADDR, &Wire)) { 
  //   Serial.println("No IMU found for the End: check the cable, port, and solder address");
  //   while(1) delay(10);
  // }
  // imu_end.setAccelRange(LSM6DS_ACCEL_RANGE_16_G);

  // Initialize ESP-NOW
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }
  
  esp_now_register_send_cb(OnDataSent);
  
  memcpy(peerInfo.peer_addr, receiverAddress, 6);
  peerInfo.channel = 0;  
  peerInfo.encrypt = false;
  if (esp_now_add_peer(&peerInfo) != ESP_OK){
    Serial.println("Failed to add peer");
    return;
  }
}

void loop() {
  // 1. Read Acceleration from the Handle
  tcaselect(HANDLE_MUX_PORT);
  //sensors_event_t accel_h, gyro_h, temp_h;
  //imu_handle.getEvent(&accel_h, &gyro_h, &temp_h);

  // // 1. Read Acceleration from the Compass located on the handle. This is using the adafruit library not the 7Semi
  // sensors_event_t accel_h, orient_h;
  // bno.getEvent(&accel_h, Adafruit_BNO055::VECTOR_LINEARACCEL);
  // bno.getEvent(&orient_h; Adafruit_BNO055::VECTOR_EULER)

  // 1. Read accleration/orientation 
  int16_t lx, ly, lz;
  if (imu_handle.readLinear(lx, ly, lz)) { // these are raw inputs
    myData.ax = lx;
    myData.ay = ly;
    myData.az = lz;
  }
  float heading, roll, pitch;
  if (imu_handle.readEuler(heading, roll, pitch)) {
    myData.ox = heading; // 7Semi defines heading as x ??
    myData.oy = roll;
    myData.oz = pitch;
  }

  // 2. Read Gyroscope from the End
  tcaselect(END_MUX_PORT);
  sensors_event_t accel_e, gyro_e, temp_e;
  imu_end.getEvent(&accel_e, &gyro_e, &temp_e);

  // // Pack Acceleration from Handle (m/s^2)
  // myData.ax = accel_h.acceleration.x;
  // myData.ay = accel_h.acceleration.y;
  // myData.az = accel_h.acceleration.z;
  
  // Pack Gyro from End (Convert rad/s to degrees/sec)
  myData.gx = gyro_e.gyro.x * 57.2958;
  myData.gy = gyro_e.gyro.y * 57.2958;
  myData.gz = gyro_e.gyro.z * 57.2958;

  Serial.printf("A: %.2f %.2f %.2f | O: %.1f %.1f %.1f | G: %.1f %.1f %.1f\n",
    myData.ax, myData.ay, myData.az,
    myData.ox, myData.oy, myData.oz,
    myData.gx, myData.gy, myData.gz);
  // Send the combined data packet to the display board
  esp_now_send(receiverAddress, (uint8_t *) &myData, sizeof(myData));

  delay(10);
}