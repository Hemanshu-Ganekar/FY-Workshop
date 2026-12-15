#include <Wire.h>
#include <ESP8266WiFi.h> 
#include <espnow.h>
#include <MPU6050_light.h>

#define MPU_ADDR 0x68
#define SDA_PIN 4
#define SCL_PIN 5
#define BUTTON_PIN 14

MPU6050 mpu(Wire); 

uint8_t mac_address[] = {0x08, 0x3A, 0xF2, 0xE0, 0xD4, 0x84};

struct esp_data_packet {
  int left_motor=0;
  int right_motor=0;
  int forklift_motor=0;
};
esp_data_packet motor_pwms={};

float offset_x = 0, offset_y = 0;
int current_mode = 1; // 1 = locomotion, 2 = forklift
const float deadzone = 0.122;

bool readMPU(float &axis_x, float &axis_y) {
  mpu.update();

  axis_x = mpu.getAccX();
  axis_y = mpu.getAccY();

  return true;
}

void calibrateMPU() {
  float axis_x = 0, axis_y = 0;
  int count = 0;
  float sum_x = 0, sum_y = 0;

  Serial.println("MPU is calibrating. Keep the controller steady...");
  delay(1200);

  for (int i = 0; i < 500; i++) {
    if (readMPU(axis_x, axis_y)) {
      sum_x += axis_x;
      sum_y += axis_y;
      count++;
    }
    delay(5);
  }

  if (count == 0) {
    Serial.println("MPU calibration failed!");
    return;
  }

  offset_x = sum_x / count;
  offset_y = sum_y / count;

  Serial.printf("\nMPU calibrated -> X: %.3f, Y: %.3f, Samples: %d\n", offset_x, offset_y, count);
}

int get_pwm(float axis) {
  if (abs(axis) < deadzone) return 0;

  int pwm = map((int)(abs(axis) * 10000), 1220, 115000, 0, 180); // around 45 degree
  pwm = constrain(pwm, 0, 180);

  return (axis > 0) ? pwm : -pwm;
}

void mode_1(float axis_x, float axis_y) {
  int throttle = get_pwm(axis_y);
  int steering = get_pwm(axis_x);

  motor_pwms.left_motor = constrain(throttle + steering, -180, 180);
  motor_pwms.right_motor = constrain(throttle - steering, -180, 180);
  motor_pwms.forklift_motor = 0;
}

void mode_2(float axis_y) {
  motor_pwms.left_motor = 0;
  motor_pwms.right_motor = 0;
  motor_pwms.forklift_motor = get_pwm(axis_y);
}

void switch_mode() {
  static bool last_state = HIGH;
  bool read_button_state = digitalRead(BUTTON_PIN);

  if (read_button_state == LOW && last_state == HIGH) {
    current_mode = (current_mode == 1) ? 2 : 1;
    motor_pwms = {0, 0, 0};
    esp_now_send(mac_address, (uint8_t *)&motor_pwms, sizeof(motor_pwms));
    Serial.printf("Mode changed: %d\n", current_mode);
  }

  last_state = read_button_state;
}

void setup() {
  Serial.begin(115200);
  // Serial.println("Serial monitor ready...");
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  Wire.begin(SDA_PIN, SCL_PIN);

  byte status = mpu.begin();

  if (status != 0) {
    Serial.println("MPU6050 connection failed!");
    while (1) delay(100);
  }

  delay(1000);

  calibrateMPU();

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  if (esp_now_init() != 0) {
    Serial.println("ESP-NOW initialization failed!");
    return;
  }

  esp_now_set_self_role(ESP_NOW_ROLE_CONTROLLER);
  esp_now_add_peer(mac_address, ESP_NOW_ROLE_SLAVE, 1, NULL, 0);

  Serial.println("Transmitter Ready...");
}

void loop() {
  switch_mode();

  float axis_x = 0, axis_y = 0;

  if (readMPU(axis_x, axis_y)) {
    axis_x -= offset_x;
    axis_y -= offset_y;

    if (current_mode == 1) {
      mode_1(axis_x, axis_y);
    } else {
      mode_2(axis_y);
    }

    esp_now_send(mac_address, (uint8_t *)&motor_pwms, sizeof(motor_pwms));
  }

  delay(50);
}
