#include <ArduinoBLE.h>
#include <Servo.h>

// BLE 세팅
String BLE_DEVICE_NAME = "zero";
const char* SERVICE_UUID = "00c0ffee-1234-1234-1234-123456789abc";
const char* RX_CHAR_UUID = "00c0ffee-4321-4321-4321-cba987654321";

// =================================

// L298N Driver 1
const int ENA1 = 5;
const int ENB1 = 6;
const int IN1_1 = 1;
const int IN2_1 = 2;
const int IN3_1 = 3;
const int IN4_1 = 4;

// L298N Driver 2
const int ENA2 = 10;
const int ENB2 = 11;
const int IN1_2 = 8;
const int IN2_2 = 9;
const int IN3_2 = 12;
const int IN4_2 = 13;

// =================================

// 서보모터 2개
const int SERVO_PIN_A0 = A0;
const int SERVO_PIN_A1 = A1;

Servo servoA0;
Servo servoA1;

// 그리퍼 각도 설정
const int GRIP_OPEN_A0 = 170;
const int GRIP_OPEN_A1 = 10;

const int GRIP_CLOSE_A0 = 10;
const int GRIP_CLOSE_A1 = 170;

int servoAngleA0 = 90;
int servoAngleA1 = 90;

// =================================

// 5단계 속도 시스템
int speedLevel = 1;
int speedCurrent = 51;

const int SPEED_MAX = 255;
const int SPEED_STEP = 51;

// =================================

// 현재 주행 방향
enum DriveMode {
  MODE_STOP,
  MODE_FORWARD,
  MODE_BACKWARD,
  MODE_TURN_LEFT,
  MODE_TURN_RIGHT
};

DriveMode currentMode = MODE_STOP;

// =================================

// BLE 선언
BLEService robotService(SERVICE_UUID);

BLECharacteristic rxChar(
  RX_CHAR_UUID,
  BLEWrite | BLEWriteWithoutResponse,
  20
);

// =================================

// 모터 채널 제어
void setChannel(
  int enPin,
  int inA,
  int inB,
  int signSpeed
) {
  int spd = constrain(abs(signSpeed), 0, 255);

  if (signSpeed > 0) {
    digitalWrite(inA, HIGH);
    digitalWrite(inB, LOW);
  }
  else if (signSpeed < 0) {
    digitalWrite(inA, LOW);
    digitalWrite(inB, HIGH);
  }
  else {
    digitalWrite(inA, LOW);
    digitalWrite(inB, LOW);
  }

  analogWrite(enPin, spd);
}

// =================================

// 좌우 모터 제어
void setSides(int leftSpeed, int rightSpeed) {

  setChannel(ENA1, IN1_1, IN2_1, leftSpeed);
  setChannel(ENA2, IN1_2, IN2_2, leftSpeed);

  setChannel(ENB1, IN3_1, IN4_1, rightSpeed);
  setChannel(ENB2, IN3_2, IN4_2, rightSpeed);
}

// =================================

// 속도 PWM 변환
void updateSpeedPWM() {

  if (speedLevel == 0) {
    speedCurrent = 0;
  }
  else {
    speedCurrent = constrain(
      speedLevel * SPEED_STEP,
      SPEED_STEP,
      SPEED_MAX
    );
  }
}

// =================================

// 현재 모드에 따른 모터 제어
void applyCurrentMode() {

  switch (currentMode) {

    case MODE_STOP:
      setSides(0, 0);
      break;

    case MODE_FORWARD:
      setSides(+speedCurrent, +speedCurrent);
      break;

    case MODE_BACKWARD:
      setSides(-speedCurrent, -speedCurrent);
      break;

    case MODE_TURN_LEFT:
      setSides(-speedCurrent, +speedCurrent);
      break;

    case MODE_TURN_RIGHT:
      setSides(+speedCurrent, -speedCurrent);
      break;
  }
}

// =================================

// 서보모터 초기화
void setupServo() {

  servoA0.attach(SERVO_PIN_A0);
  servoA1.attach(SERVO_PIN_A1);

  servoAngleA0 = 90;
  servoAngleA1 = 90;

  servoA0.write(servoAngleA0);
  servoA1.write(servoAngleA1);
}

// =================================

// 그리퍼 최대 열기
void openGripper() {

  servoAngleA0 = GRIP_OPEN_A0;
  servoAngleA1 = GRIP_OPEN_A1;

  servoA0.write(servoAngleA0);
  servoA1.write(servoAngleA1);

  Serial.println(F("[GRIPPER] OPEN"));

  Serial.print(F("A0: "));
  Serial.print(servoAngleA0);

  Serial.print(F(" / A1: "));
  Serial.println(servoAngleA1);
}

// =================================

// 그리퍼 최소 닫기
void closeGripper() {

  servoAngleA0 = GRIP_CLOSE_A0;
  servoAngleA1 = GRIP_CLOSE_A1;

  servoA0.write(servoAngleA0);
  servoA1.write(servoAngleA1);

  Serial.println(F("[GRIPPER] CLOSE"));

  Serial.print(F("A0: "));
  Serial.print(servoAngleA0);

  Serial.print(F(" / A1: "));
  Serial.println(servoAngleA1);
}

// =================================

// 명령어 처리
void applyCommand(char c) {

  switch (c) {

    case '5':
      speedLevel = 1;
      updateSpeedPWM();

      currentMode = MODE_STOP;
      applyCurrentMode();

      Serial.println(F("STOP - 정지"));
      break;

    case '3':
      if (speedLevel < 5) {
        speedLevel++;

        updateSpeedPWM();
        applyCurrentMode();

        Serial.print(F("속도 증가: "));
        Serial.print(speedLevel);
        Serial.print(F("단계 PWM: "));
        Serial.println(speedCurrent);
      }
      break;

    case '1':
      if (speedLevel > 1) {
        speedLevel--;

        updateSpeedPWM();

        if (speedLevel == 1) {
          currentMode = MODE_STOP;
        }

        applyCurrentMode();

        Serial.print(F("속도 감소: "));
        Serial.print(speedLevel);
        Serial.print(F("단계 PWM: "));
        Serial.println(speedCurrent);
      }
      break;

    case '8':
      if (speedLevel > 0) {
        currentMode = MODE_FORWARD;
        applyCurrentMode();

        Serial.println(F("전진"));
      }
      break;

    case '2':
      if (speedLevel > 0) {
        currentMode = MODE_BACKWARD;
        applyCurrentMode();

        Serial.println(F("후진"));
      }
      break;

    // 4번: 우회전 (좌우 회전 명령 변경)
    case '4':
      if (speedLevel > 0) {
        currentMode = MODE_TURN_RIGHT;
        applyCurrentMode();

        Serial.println(F("우회전"));
      }
      break;

    // 6번: 좌회전 (좌우 회전 명령 변경)
    case '6':
      if (speedLevel > 0) {
        currentMode = MODE_TURN_LEFT;
        applyCurrentMode();

        Serial.println(F("좌회전"));
      }
      break;

    case '9':
      openGripper();
      break;

    case '7':
      closeGripper();
      break;

    default:
      break;
  }
}

// =================================

// 핀 초기화
void setupPins() {

  pinMode(ENA1, OUTPUT);
  pinMode(ENB1, OUTPUT);

  pinMode(IN1_1, OUTPUT);
  pinMode(IN2_1, OUTPUT);
  pinMode(IN3_1, OUTPUT);
  pinMode(IN4_1, OUTPUT);

  pinMode(ENA2, OUTPUT);
  pinMode(ENB2, OUTPUT);

  pinMode(IN1_2, OUTPUT);
  pinMode(IN2_2, OUTPUT);
  pinMode(IN3_2, OUTPUT);
  pinMode(IN4_2, OUTPUT);

  setSides(0, 0);
}

// =================================

// BLE 초기화
bool setupBLE() {

  if (!BLE.begin()) {
    Serial.println(F("[BLE] init failed"));
    return false;
  }

  BLE.setLocalName(BLE_DEVICE_NAME.c_str());
  BLE.setDeviceName(BLE_DEVICE_NAME.c_str());
  BLE.setAdvertisedService(robotService);

  robotService.addCharacteristic(rxChar);
  BLE.addService(robotService);

  uint8_t buf[1] = {0};
  rxChar.writeValue(buf, 0);

  BLE.advertise();

  Serial.print(F("[BLE] advertising as "));
  Serial.println(BLE_DEVICE_NAME);

  return true;
}

// =================================

// SETUP
void setup() {

  Serial.begin(9600);

  while (!Serial) {
  }

  setupPins();
  setupServo();
  setupBLE();

  Serial.println(
    F("==== UNO R4 WiFi RC Car Ready ====")
  );

  Serial.println(F("3: 속도 증가"));
  Serial.println(F("1: 속도 감소"));
  Serial.println(F("5: 정지"));

  Serial.println(F("8: 전진"));
  Serial.println(F("2: 후진"));
  Serial.println(F("4: 우회전"));
  Serial.println(F("6: 좌회전"));

  Serial.println(F("9: 그리퍼 최대 열기"));
  Serial.println(F("7: 그리퍼 최소 닫기"));

  Serial.println(F("초기 속도: 1단계"));
  Serial.println(F("서보 초기 각도: A0 90 / A1 90"));
}

// =================================

// LOOP
void loop() {

  // 시리얼 명령
  while (Serial.available()) {

    char c = (char)Serial.read();
    applyCommand(c);
  }

  // BLE 명령
  BLEDevice central = BLE.central();

  if (central) {

    if (rxChar.written()) {

      int len = rxChar.valueLength();

      if (len > 0 && len <= 20) {

        uint8_t buf[20];

        rxChar.readValue(buf, len);

        for (int i = 0; i < len; i++) {

          char c = (char)buf[i];
          applyCommand(c);
        }
      }
    }
  }
}

// =================================