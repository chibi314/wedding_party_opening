#include <M5Unified.h>
#include <WiFi.h>
#include <WiFiUdp.h>

#include "AtomJoyStick.h"
#include "../common/wifi_info.h"

WiFiUDP g_udp;
AtomJoyStick g_joystick;

void setup() {
  M5.begin();
  Serial.begin(115200);
  while (!g_joystick.begin(&Wire, ATOM_JOYSTICK_ADDR, 38, 39, 400000U)) {
    Serial.println("Couldn't find Atom JoyStick");
    delay(2000);
  }

  WiFi.begin(wifi_info::SSID, wifi_info::PASSWORD);
  Serial.printf("Connecting to %s", wifi_info::SSID);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected.");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  g_udp.begin(wifi_info::ROVER_PORT);

  delay(1000);
  Serial.println("M5Atom Joystick UDP Sender Start");
}

void loop() {
  int x1 = g_joystick.getJoy1ADCValueX(_12bit);
  int y1 = g_joystick.getJoy1ADCValueY(_12bit);
  int x2 = g_joystick.getJoy2ADCValueX(_12bit);
  int y2 = g_joystick.getJoy2ADCValueY(_12bit);
  int b1 = g_joystick.getButtonValue(BUTTON_1);
  int b2 = g_joystick.getButtonValue(BUTTON_2);

  char buf[64];
  sprintf(buf, "%d,%d,%d,%d,%d,%d", x1, y1, x2, y2, b1, b2);

  g_udp.beginPacket(wifi_info::ROVER_IP, wifi_info::ROVER_PORT);
  g_udp.print(buf);
  g_udp.endPacket();

  Serial.printf("Send -> %s\n", buf);

  delay(100);
}