#include <vehicle.h>
#include <IRremote.hpp>

vehicle myCar;

int threshold = 2200;
int driveSpeed = 160;
int turnSpeed = 200;
int IRpin = 4;

// ⚡ ประกาศตัวแปรสำหรับเก็บค่าถอดรหัส (แก้ไขจุดที่เออร์เรอร์)
uint32_t last_decode = 0; 
uint32_t current_decode = 0;

/////////////////////////////////////////////////
//  LED Setup
/////////////////////////////////////////////////
#define leftLed 12  //Declare the left LED pin
#define rightLed 2  //Declare the right LED pin

/////////////////////////////////////////////////
//  Light Tracking Setup  
/////////////////////////////////////////////////
#define leftSensor 35 //declare the pin of left tracking sensor
#define middleSensor 36 //declare the pin of middle tracking sensor
#define rightSensor 39 //declare the pin of right tracking sensor
int leftMemory, middleMemory, rightMemory;
bool Run = false;

/////////////////////////////////////////////////
//  void setup  
/////////////////////////////////////////////////
void setup() {
  Serial.begin(115200); // ⚡ แนะนำใช้ 115200 สำหรับ ESP32 และตั้งที่ Serial Monitor ให้ตรงกัน
  IrReceiver.begin(IRpin, ENABLE_LED_FEEDBACK); // เริ่มต้นระบบ IR
  myCar.Init();
  pinMode(leftLed, OUTPUT);
  pinMode(rightLed, OUTPUT);
  pinMode(leftSensor, INPUT);
  pinMode(middleSensor, INPUT);
  pinMode(rightSensor, INPUT);
}

void loop() { 
  // Check for IR Signal
  if (IrReceiver.decode()) { 
    bool isRepeat = (IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT);   
    if (isRepeat) {       // check for Repeat
      current_decode = last_decode; 
    } else {
      current_decode = IrReceiver.decodedIRData.decodedRawData;
    }

    if (current_decode != 0 && !isRepeat) { 
      Serial.print("IR Code: 0x");
      Serial.println(current_decode, HEX);

      if (current_decode == 0xBF40FF00) {
        Run = !Run;  //OK to start
      } else {
        Run = false; 
      }  
      last_decode = current_decode; // บันทึกค่าล่าสุดเก็บไว้
    }
    IrReceiver.resume(); // รับสัญญาณถัดไป
  }
 
  delay(10); // Clear Watchdog 
  
 //Read the value of left tracking sensor
  if (analogRead(leftSensor) != leftMemory) {
    leftMemory = analogRead(leftSensor);
  }
  //Read the value of Middle tracking sensor
  if (analogRead(middleSensor) != middleMemory) {
    middleMemory = analogRead(middleSensor);
  }
 //Read the value of right tracking sensor
  if (analogRead(rightSensor) != rightMemory) {
    rightMemory = analogRead(rightSensor);
  }
  Serial.print("L , M, R : ");
  Serial.print(analogRead(leftSensor));
  Serial.print(" , ");
  Serial.print(analogRead(middleSensor));
  Serial.print(" , ");  
  Serial.println(analogRead(rightSensor));
 // delay(1000);
  
  // True = sensor sees the WHITE line (low analog reading)
  bool L = analogRead(leftSensor)   < threshold;
  bool M = analogRead(middleSensor) < threshold;
  bool R = analogRead(rightSensor)  < threshold;

  if (L) {
    digitalWrite(leftLed, LOW);
  }
  else {
    digitalWrite(leftLed, HIGH);  
  }

  if (R) {
    digitalWrite(rightLed, LOW);
  }
  else {
    digitalWrite(rightLed, HIGH);  
  }
  
  if (Run) {
    if (L && M && R) {
      // Figure-8 intersection: all 3 sensors hit the cross-line -> go straight!
      myCar.Move(Forward, driveSpeed);
    } 
    else if (!L && M && !R) {
      // Centered on the white line
      myCar.Move(Forward, driveSpeed);
    } 
    else if (L && !R) {
      // Line is to the left -> steer left
      myCar.Move(Contrarotate, turnSpeed);
    } 
    else if (R && !L) {
      // Line is to the right -> steer right
      myCar.Move(Clockwise, turnSpeed);
    } 
    else {
      // All sensors see black (brief gap or overshot turn) -> keep moving forward slowly
      myCar.Move(Forward, 100);
    }
  } else {
    myCar.Move(Stop, 0);
  }
}
      
