#include <M5Unified.h>
#include <M5_RoverC.h>
#include <WiFi.h>
#include <WiFiUdp.h>

#include "../common/wifi_info.h"

static M5_RoverC g_roverc;
static WiFiUDP g_udp;

void setup() {
  M5.begin();
  Serial.begin(115200);

  IPAddress local_IP;
  IPAddress gateway;
  const IPAddress subnet(255, 255, 255, 0);
  const IPAddress dns(8, 8, 8, 8);

  local_IP.fromString(wifi_info::ROVER_IP);
  gateway.fromString(wifi_info::GATEWAY_IP);
  if (!WiFi.config(local_IP, gateway, subnet, dns)) {
    Serial.println("STA Failed to configure");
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
  Serial.printf("UDP listening on port %d\n", wifi_info::ROVER_PORT);

  g_roverc.begin();
  g_roverc.setSpeed(0, 0, 0);
  g_roverc.setServoAngle(0, 10);
  g_roverc.setServoAngle(1, 10);
}

static int deadzone(const int value, const int deadzone_max) {
  if (abs(value) < deadzone_max) {
    return 0;
  } else {
    return value;
  }
}

void loop() {
  int packetSize = g_udp.parsePacket();
  if (packetSize) {
    char buf[64];
    int len = g_udp.read(buf, sizeof(buf) - 1);
    if (len > 0) {
      buf[len] = 0;
    }

    Serial.printf("Recv: %s\n", buf);

    // b1=L, b2=R
    int x1, y1, x2, y2, b1, b2;
    if (sscanf(buf, "%d,%d,%d,%d,%d,%d", &x1, &y1, &x2, &y2, &b1, &b2) == 6) {
      /*
            stick     rover
            -y          +y
            ^           ^
        -x <-> +x   -x <-> +x  ^-w v+w
            v           v
            +y          -y
        */

      int vel_x_raw = x1 - 2048;
      int vel_y_raw = -(y1 - 2048);
      int vel_w_raw = -(x2 - 2048);

      int vel_x = constrain(vel_x_raw / 16, -127, 127);
      int vel_y = constrain(vel_y_raw / 16, -127, 127);
      int vel_w = constrain(-vel_x_raw / 64, -127, 127);

      g_roverc.setSpeed(vel_x, vel_y, vel_w);

      Serial.printf("%d, %d, %d\n", vel_x, vel_y, vel_w);
      const float battery_voltage = M5.Power.getBatteryVoltage() / 1000.0;  // mV → V
      Serial.printf("%f V\n", battery_voltage);

      if (b1 == 0) {
        g_roverc.setServoAngle(0, 80);
        g_roverc.setServoAngle(1, 80);
      } else if (b2 == 0) {
        g_roverc.setServoAngle(0, 10);
        g_roverc.setServoAngle(1, 10);
      }
    }
  }
}
