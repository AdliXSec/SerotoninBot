// Include all project modules
#include "config.h"
#include "emotion.h"
#include "DisplayManager.h"
#include "WifiAndPortal.h"
#include "TelegramBot.h"
#include "Personality.h"

// ==========================================
// === GLOBAL OBJECTS & STATE VARIABLES ===
// ==========================================

// Second I2C bus for the left eye
TwoWire I2C_Left = TwoWire(1); 

// Create instances of our custom classes
DisplayManager display(I2C_Left);
WifiAndPortal wifi(display);
TelegramBot bot;
Personality personality;

// Global State
String ssid = "";
String pass = "";
String token = "";
MoodState currentMood = NEUTRAL;
unsigned long lastTelegramCommandTime = 0;


// ==========================================
// === CALLBACK FUNCTIONS ===
// ==========================================

// This function is called by the TelegramBot class when a valid command is received
void onTelegramCommand(MoodState newMood, String fromName, String body) {
  currentMood = newMood;
  lastTelegramCommandTime = millis(); // Reset the override timer

  String headerText = "MSG: " + fromName;
  if (body == "") {
     if (currentMood == LOVE) body = "LOVE YOU <3";
     else if (currentMood == CAT) body = "I LOVEE CATT <3";
     else body = "New Mood!"; 
  }
  display.showText(headerText, body);
}

// This function is called by the Personality class when it's time to change mood
void onPersonalityChange(MoodState newMood, const char* textLine1, const char* textLine2) {
    currentMood = newMood;
    display.showText(textLine1, textLine2);
}


// ==========================================
// === MAIN SETUP & LOOP ===
// ==========================================

void setup() {
  Serial.begin(115200);

  // Init hardware and modules
  I2C_Left.begin(I2C_LEFT_SDA, I2C_LEFT_SCL, 400000);
  display.init();
  personality.init();
  
  // Try to load credentials. If they don't exist, the portal will start.
  if (!wifi.loadCredentials(ssid, pass, token)) {
      // This function blocks until WiFi is configured and connected
      wifi.init("", ""); 
      // After portal, ESP will restart, so we re-load credentials on next boot
  } else {
      // This function connects or starts the portal if connection fails
      wifi.init(ssid, pass);
  }

  // If we've reached here, we are connected to WiFi
  bot.init(token);
  
  // Set initial state
  display.showText("Status: OK", "Menikmati hari");
}

void loop() {
  // Check for Telegram messages. The onTelegramCommand callback will handle state changes.
  bot.checkNewMessages(onTelegramCommand);

  // If the Telegram mood override has expired, let the personality module take over.
  if (millis() - lastTelegramCommandTime > TELEGRAM_MOOD_OVERRIDE_DURATION) {
    personality.update(onPersonalityChange);
  }

  // Update the displays (eyes) based on the current mood.
  // This function handles blinking and animations internally.
  display.update(currentMood);
}
