#include <esp_now.h>
#include <WiFi.h>
#include <esp_wifi.h>

#include <Adafruit_NeoPixel.h>

#define IN1 3
#define IN2 4
#define ENA 0
#define IN3 5
#define IN4 6
#define ENB 1
#define LED_INDICATOR 8
#define LED_COUNT 1

#define FORKLIFT_IN1 18
#define FORKLIFT_IN2 19
#define FORKLIFT_ENA 23

struct esp_data_packet {
  int left_motor;
  int right_motor;
  int forklift_motor;
};
esp_data_packet motor_pwms;


bool is_connected = false;
long last_packet_time;

Adafruit_NeoPixel strip(LED_COUNT, LED_INDICATOR, NEO_GRB + NEO_KHZ800);

void move_forward(int inA, int inB, int enPin, int speed) {
  digitalWrite(inA, HIGH);
  digitalWrite(inB, LOW);
  analogWrite(enPin, abs(speed));
}

void move_backward(int inA, int inB, int enPin, int speed) {
  digitalWrite(inA, LOW);
  digitalWrite(inB, HIGH);
  analogWrite(enPin, abs(speed));
}

void stop_motor(int inA, int inB, int enPin) {
  digitalWrite(inA, LOW);
  digitalWrite(inB, LOW);
  analogWrite(enPin, 0);
}

void stop_all_motors() {
  stop_motor(IN1, IN2, ENA);
  stop_motor(IN3, IN4, ENB);
  stop_motor(FORKLIFT_IN1, FORKLIFT_IN2, FORKLIFT_ENA);
}

void set_motor(int inA, int inB, int enPin, int speed) {
  if (speed > 0) {
    move_forward(inA, inB, enPin, speed);
  }
  else if (speed < 0) {
    move_backward(inA, inB, enPin, speed);
  }
  else {
    stop_motor(inA, inB, enPin);
  }
}

void receive_data(const esp_now_recv_info_t *esp_info, const uint8_t *pwm_vals, int len) {
  if (len != sizeof(esp_data_packet)) return;

  memcpy(&motor_pwms, pwm_vals, sizeof(motor_pwms));
  is_connected = true;
  last_packet_time = millis();

  Serial.printf("L: %d | R: %d | Fork: %d\n", motor_pwms.left_motor, motor_pwms.right_motor, motor_pwms.forklift_motor);
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  strip.begin();
  strip.setBrightness(40); 
  strip.clear();
  strip.show();

  // Serial.println();
  Serial.println("ESP32 RECEIVER STARTING...");

  strip.setPixelColor(0, strip.Color(0, 0, 255));
  strip.show();

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);

  pinMode(FORKLIFT_IN1, OUTPUT);
  pinMode(FORKLIFT_IN2, OUTPUT);
  pinMode(FORKLIFT_ENA, OUTPUT);

  stop_all_motors();

  WiFi.mode(WIFI_STA);
  WiFi.STA.begin();
  delay(100);

  if (esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE) != ESP_OK) {
    Serial.println("Failed to set WiFi channel!");
    strip.setPixelColor(0, strip.Color(255, 0, 0));
    strip.show();
  
    return;
  }

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW initialization failed!");
    strip.setPixelColor(0, strip.Color(255, 0, 0));
    strip.show();
    return;
  }

  esp_now_register_recv_cb(receive_data);
  Serial.println("ESP32 Receiver ready on channel 1!");
  strip.setPixelColor(0, strip.Color(0, 255, 0));
  strip.show();
}

void loop() {

  if (is_connected && millis() - last_packet_time > 500) {
    is_connected = false;
    motor_pwms = {};
    strip.setPixelColor(0, strip.Color(255, 0, 0));
    strip.show();
    stop_all_motors();
    Serial.println("SIGNAL LOST - All motors stopped!");
  }
  strip.setPixelColor(0, strip.Color(0, 255, 0));
    strip.show();
  set_motor(IN1, IN2, ENA, motor_pwms.left_motor*100);
  set_motor(IN3, IN4, ENB, motor_pwms.right_motor*100);
  set_motor(FORKLIFT_IN1, FORKLIFT_IN2, FORKLIFT_ENA, constrain(motor_pwms.forklift_motor, -130, 130));
}
