// ESP32-C5 dedicated 5GHz Wi-Fi scanner (headless co-processor)
// Scans 5GHz networks and streams the results over a UART link to the CYD (Bruce).
//
// Wiring:
//   C5 GPIO5 (TX) -> CYD GPIO27 (RX)
//   C5 GPIO4 (RX) -> CYD GPIO22 (TX)
//   C5 GND        -> CYD GND
//
// Protocol (newline-terminated ASCII, also printed on USB for debugging):
//   SCAN:<count>
//   AP|<idx>|<rssi>|<channel>|<enc>|<ssid>
//   ...
//   END

#include <Arduino.h>
#include <WiFi.h>

#define LINK_TX 5
#define LINK_RX 4
#define LINK_BAUD 115200
#define SCAN_PAUSE_MS 1500

HardwareSerial link(1);

static void emit(const String &s) {
    Serial.println(s); // USB (for your own monitoring)
    link.println(s);   // to the CYD
}

void setup() {
    Serial.begin(115200);
    link.begin(LINK_BAUD, SERIAL_8N1, LINK_RX, LINK_TX);

    WiFi.mode(WIFI_STA);
    WiFi.disconnect(true);
    delay(200);
    WiFi.setBandMode(WIFI_BAND_MODE_5G_ONLY);
    delay(200);

    emit("BOOT:C5-5GHz-scanner");
}

void loop() {
    // blocking scan, show hidden, active, 300ms per channel
    int n = WiFi.scanNetworks(false, true, false, 300);
    if (n < 0) n = 0;

    emit("SCAN:" + String(n));
    for (int i = 0; i < n; i++) {
        String ssid = WiFi.SSID(i);
        ssid.replace("|", " "); // keep the delimiter safe
        ssid.replace("\r", " ");
        ssid.replace("\n", " ");
        if (ssid.length() == 0) ssid = "<hidden>";

        emit("AP|" + String(i) + "|" + String(WiFi.RSSI(i)) + "|" + String(WiFi.channel(i)) + "|" +
             String((int)WiFi.encryptionType(i)) + "|" + ssid);
    }
    emit("END");

    WiFi.scanDelete();
    delay(SCAN_PAUSE_MS);
}
