#include <Wire.h>
#include <7Semi_BNO055.h>

double xPos = 0, yPos = 0, headingVel = 0;
uint16_t BNO055_SAMPLERATE_DELAY_MS = 10; //how often to read data from the board **************
uint16_t PRINT_DELAY_MS = 500; // how often to print the data
uint16_t printCount = 0; //counter to avoid printing every 10MS sample

//velocity = accel*dt (dt in seconds)
//position = 0.5*accel*dt^2
double ACCEL_VEL_TRANSITION =  (double)(BNO055_SAMPLERATE_DELAY_MS) / 1000.0;
double ACCEL_POS_TRANSITION = 0.5 * ACCEL_VEL_TRANSITION * ACCEL_VEL_TRANSITION;
double DEG_2_RAD = 0.01745329251; //trig functions require radians, BNO055 outputs degrees

// Check I2C device address and correct line below (by default address is 0x29 or 0x28)
//                                   id, address
BNO055_7Semi imu;

void printCalib() {
  uint8_t sys, gyr, acc, mag;
  imu.calibBreakdown(sys, gyr, acc, mag);
  Serial.print(F("Calib SYS:"));
  Serial.print(sys);
  Serial.print(F(" G:"));
  Serial.print(gyr);
  Serial.print(F(" A:"));
  Serial.print(acc);
  Serial.print(F(" M:"));
  Serial.println(mag);
}


void setup(void)
{
  Serial.begin(115200);

  while (!Serial) delay(10);  // wait for serial port to open!
  Serial.println("Position test");
  Wire.begin(16, 15);
  if (!imu.begin()) {
      Serial.println(F("ERROR: BNO055 not found"));
      while (1) { delay(1000); }
    }
  imu.setMode(Mode::NDOF);

  Serial.print(F("Calibrating"));
  if (!imu.waitCalibrated(10000, 200)) {
    Serial.println(F(" - timeout"));
  } else {
    Serial.println(F(" - done"));
  }
  printCalib();

  Serial.println(F("Ready!\n"));
}

void loop(void)
{
  //
  unsigned long tStart = micros();
  // Orientation (degrees or radians depending on UNIT_SEL; defaults to degrees)

  int16_t ax, ay, az;
  if(imu.readAccel(ax, ay, az)) {
    xPos = xPos + ACCEL_POS_TRANSITION * ax;
    yPos = yPos + ACCEL_POS_TRANSITION * ay;
  }
  float heading, roll, pitch;
  if(imu.readEuler(heading, roll, pitch)) {

  // velocity of sensor in the direction it's facing
  // maybe change to roll
  headingVel = ACCEL_VEL_TRANSITION * ax / cos(DEG_2_RAD * roll);
  }
  if (printCount * BNO055_SAMPLERATE_DELAY_MS >= PRINT_DELAY_MS) {
    //enough iterations have passed that we can print the latest data
    Serial.print("Heading: ");
    Serial.println(heading);
    Serial.print("Position: ");
    Serial.print(xPos);
    Serial.print(" , ");
    Serial.println(yPos);
    Serial.print("Speed: ");
    Serial.println(headingVel);
    Serial.println("-------");

    printCount = 0;
  }
  else {
    printCount = printCount + 1;
  }



  while ((micros() - tStart) < (BNO055_SAMPLERATE_DELAY_MS * 1000))
  {
    //poll until the next sample is ready
  }
}

// void printEvent(sensors_event_t* event) {
//   Serial.println();
//   Serial.print(event->type);
//   double x = -1000000, y = -1000000 , z = -1000000; //dumb values, easy to spot problem
//   if (event->type == SENSOR_TYPE_ACCELEROMETER) {
//     x = event->acceleration.x;
//     y = event->acceleration.y;
//     z = event->acceleration.z;
//   }
//   else if (event->type == SENSOR_TYPE_ORIENTATION) {
//     x = event->orientation.x;
//     y = event->orientation.y;
//     z = event->orientation.z;
//   }
//   else if (event->type == SENSOR_TYPE_MAGNETIC_FIELD) {
//     x = event->magnetic.x;
//     y = event->magnetic.y;
//     z = event->magnetic.z;
//   }
//   else if ((event->type == SENSOR_TYPE_GYROSCOPE) || (event->type == SENSOR_TYPE_ROTATION_VECTOR)) {
//     x = event->gyro.x;
//     y = event->gyro.y;
//     z = event->gyro.z;
//   }

//   Serial.print(": x= ");
//   Serial.print(x);
//   Serial.print(" | y= ");
//   Serial.print(y);
//   Serial.print(" | z= ");
//   Serial.println(z);
// }

