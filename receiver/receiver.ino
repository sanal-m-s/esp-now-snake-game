#include <esp_now.h>
#include <WiFi.h>
#include <esp_wifi.h>

uint8_t receiverMAC[] = {0xF4, 0x2D, 0xC9, 0x73, 0xE6, 0x7C};

#define JOY_X  34
#define JOY_Y  35
#define JOY_SW 25

typedef struct {
  int8_t dx;
  int8_t dy;
} JoyPacket;

JoyPacket packet;
esp_now_peer_info_t peerInfo;

void onSent(const wifi_tx_info_t *info, esp_now_send_status_t status) {
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Send: OK" : "Send: FAIL");
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(JOY_SW, INPUT_PULLUP);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(200);

  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);

  Serial.print("TX MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init FAILED");
    while (true);
  }

  esp_now_register_send_cb(onSent);

  memset(&peerInfo, 0, sizeof(peerInfo));
  memcpy(peerInfo.peer_addr, receiverMAC, 6);
  peerInfo.channel = 1;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Add peer FAILED");
    while (true);
  }

  Serial.println("Transmitter ready — tilt joystick to move dot");
}

void loop() {
  int x  = analogRead(JOY_X);
  int y  = analogRead(JOY_Y);
  int sw = digitalRead(JOY_SW);

  int8_t dx = 0, dy = 0;

  if      (x < 1000) dx = -1;   // Left
  else if (x > 3000) dx =  1;   // Right

  if      (y < 1000) dy = -1;   // Up
  else if (y > 3000) dy =  1;   // Down

  // Send only when joystick is moved
  if (dx != 0 || dy != 0) {
    packet.dx = dx;
    packet.dy = dy;
    esp_now_send(receiverMAC, (uint8_t *)&packet, sizeof(packet));

    // Debug
    Serial.printf("Sent → dx:%d dy:%d  (X=%d Y=%d)\n", dx, dy, x, y);
    delay(150);
  }

  // Optional: print SW press
  if (sw == LOW) {
    Serial.println("SW PRESSED");
    delay(300);
  }
}