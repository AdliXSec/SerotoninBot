#ifndef WIFI_AND_PORTAL_H
#define WIFI_AND_PORTAL_H

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include "config.h"
#include "DisplayManager.h"

// Need to declare these as global for the ISR (Interrupt Service Routine) context of the webserver
WebServer server(80);
Preferences preferences;
DisplayManager* displayPtr; // Pointer to the global display manager

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML><html><head>
  <title>Robot Config</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    body { font-family: Arial; text-align: center; margin:0px auto; padding-top: 30px; background-color: #222; color: #fff;}
    input { width: 80%; padding: 10px; margin: 10px 0; border-radius: 5px; border: none;}
    input[type=submit] { background-color: #4CAF50; color: white; font-weight: bold; cursor: pointer;}
    h2 {color: #00bcd4;}
  </style>
</head><body>
  <h2>ROBOT CONFIGURATION</h2>
  <form action="/save" method="POST">
    <label>WiFi SSID</label><br><input type="text" name="ssid" placeholder="Nama WiFi"><br>
    <label>WiFi Password</label><br><input type="text" name="pass" placeholder="Password WiFi"><br>
    <label>Bot Token</label><br><input type="text" name="token" placeholder="Token Telegram"><br>
    <input type="submit" value="SIMPAN & RESTART">
  </form>
</body></html>)rawliteral";

void handleRoot() {
  server.send(200, "text/html", INDEX_HTML);
}

void handleSave() {
  String n_ssid = server.arg("ssid");
  String n_pass = server.arg("pass");
  String n_token = server.arg("token");

  if (n_ssid.length() > 0 && n_token.length() > 0) {
    preferences.putString("ssid", n_ssid);
    preferences.putString("pass", n_pass);
    preferences.putString("token", n_token);

    String s = "<h1>Disimpan!</h1><p>Robot akan restart...</p>";
    server.send(200, "text/html", s);
    delay(2000);
    ESP.restart();
  } else {
    server.send(200, "text/html", "<h1>Error!</h1><p>SSID dan Token wajib diisi.</p><a href='/'>Kembali</a>");
  }
}

class WifiAndPortal {
public:
    WifiAndPortal(DisplayManager& display) {
      displayPtr = &display; // Store address of the display manager
    }

    // Load credentials from non-volatile storage
    bool loadCredentials(String& ssid, String& pass, String& token) {
        preferences.begin("robot-config", false);
        ssid = preferences.getString("ssid", "");
        pass = preferences.getString("pass", "");
        token = preferences.getString("token", "");
        
        if (ssid == "" || token == "") {
            return false; // Credentials are not set
        }
        return true;
    }

    // Tries to connect to WiFi, if it fails, it starts the config portal.
    void init(const String& ssid, const String& pass) {
        WiFi.mode(WIFI_STA);
        WiFi.begin(ssid.c_str(), pass.c_str());

        displayPtr->showConnectingScreen(ssid);
        
        int retry = 0;
        while (WiFi.status() != WL_CONNECTED) {
            delay(500);
            retry++;
            Serial.print(".");
            if (retry > 20) { // 10 second timeout
                Serial.println("Failed to connect.");
                _startConfigPortal();
                return; // This will never be reached because _startConfigPortal is a blocking loop
            }
        }
        Serial.println("\nWiFi Connected!");
        Serial.print("IP Address: ");
        Serial.println(WiFi.localIP());
    }

private:
    DNSServer dnsServer;

    void _startConfigPortal() {
        Serial.println("Starting Configuration Portal");
        displayPtr->showConfigPortalInfo();

        WiFi.mode(WIFI_AP);
        WiFi.softAP(AP_SSID, AP_PASS);

        IPAddress IP = WiFi.softAPIP();
        Serial.print("AP IP address: ");
        Serial.println(IP);

        dnsServer.start(53, "*", IP);
        server.on("/", handleRoot);
        server.on("/save", handleSave);
        server.begin();

        // Blocking loop to handle web server and DNS requests
        while (true) {
            dnsServer.processNextRequest();
            server.handleClient();
            // We can even make the eyes blink in here for some life
            displayPtr->update(NEUTRAL); 
            delay(10);
        }
    }
};

#endif
