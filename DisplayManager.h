#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <LiquidCrystal_I2C.h>
#include "config.h"
#include "emotion.h"

class DisplayManager {
public:
    // Constructor
    DisplayManager(TwoWire& i2c_left_bus) : 
        _leftEye(SCREEN_WIDTH, SCREEN_HEIGHT, &i2c_left_bus, OLED_RESET),
        _rightEye(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET),
        _mouth(ADDR_LCD, 16, 2) {}

    // Initialize all displays
    void init() {
        _mouth.init();
        _mouth.backlight();
        
        if (!_rightEye.begin(SSD1306_SWITCHCAPVCC, ADDR_OLED)) {
            Serial.println(F("Right Eye (OLED) allocation failed"));
            while (1);
        }
        if (!_leftEye.begin(SSD1306_SWITCHCAPVCC, ADDR_OLED)) {
            Serial.println(F("Left Eye (OLED) allocation failed"));
            while (1);
        }

        _rightEye.clearDisplay();
        _leftEye.clearDisplay();
        _rightEye.display();
        _leftEye.display();
        Serial.println("Displays initialized");
    }

    // Main update function to be called in loop()
    void update(MoodState currentMood) {
        unsigned long currentMillis = millis();

        // Handle LOVE animation separately
        if (currentMood == LOVE) {
            if (currentMillis - _lastLoveFrameTime > LOVE_ANIMATION_SPEED) {
                _loveFrameIndex = (_loveFrameIndex + 1) % LOVE_FRAME_COUNT;
                _lastLoveFrameTime = currentMillis;
                _drawEyes(currentMood);
            }
            return;
        }

        if (currentMood == CAT) {
            if (currentMillis - _lastCatFrameTime > CAT_ANIMATION_SPEED) {
                _catFrameIndex = (_catFrameIndex + 1) % CAT_FRAME_COUNT;
                _lastCatFrameTime = currentMillis;
                _drawEyes(currentMood);
            }
            return;
        }

        // Handle blinking logic
        if (!_isBlinking && (currentMillis - _lastBlinkTime >= _blinkInterval)) {
            _isBlinking = true;
            _lastBlinkTime = currentMillis;
            _drawEyes(BLINKING); // Draw closed eyes
        }

        if (_isBlinking) {
            if (currentMillis - _lastBlinkTime >= 120) { // Blink duration
                _isBlinking = false;
                _lastBlinkTime = currentMillis;
                _blinkInterval = random(2500, 6000); // Set next blink time
                _drawEyes(currentMood); // Draw open eyes
            }
        } else {
             // If mood changed, force redraw
            if(currentMood != _lastMood) {
                _drawEyes(currentMood);
            }
        }
        _lastMood = currentMood;
    }

    // Update the text on the mouth LCD
    void showText(String line1, String line2) {
        _mouth.clear();
        _mouth.setCursor(0, 0);
        _mouth.print(line1);
        _mouth.setCursor(0, 1);
        _mouth.print(line2);
    }

    void showConnectingScreen(const String& ssid) {
        clearAll();
        showText("CONNECTING...", ssid);
        _leftEye.setCursor(10, 30); _leftEye.print("WIFI...");
        _rightEye.setCursor(10, 30); _rightEye.print("WAIT...");
        _leftEye.display(); _rightEye.display();
    }

    void showConfigPortalInfo() {
        clearAll();
        showText("SETUP MODE!", "IP: 192.168.4.1");
         _leftEye.setTextSize(1);
        _leftEye.setCursor(0, 20); _leftEye.print("Konek ke WiFi:");
        _leftEye.setCursor(0, 30); _leftEye.print(AP_SSID);
        _rightEye.setTextSize(1);
        _rightEye.setCursor(0, 20); _rightEye.print("Buka Browser:");
        _rightEye.setCursor(0, 30); _rightEye.print("192.168.4.1");
        _leftEye.display(); _rightEye.display();
    }
    
    void clearAll(){
        _leftEye.clearDisplay();
        _rightEye.clearDisplay();
        _mouth.clear();
    }


private:
    // Hardware Objects
    Adafruit_SSD1306 _leftEye;
    Adafruit_SSD1306 _rightEye;
    LiquidCrystal_I2C _mouth;

    // State Variables
    MoodState _lastMood = NEUTRAL;
    unsigned long _lastBlinkTime = 0;
    unsigned long _blinkInterval = PERSONALITY_BLINK_INTERVAL;
    bool _isBlinking = false;

    int _loveFrameIndex = 0;
    unsigned long _lastLoveFrameTime = 0;

    int _catFrameIndex = 0;
    unsigned long _lastCatFrameTime = 0;

    void _drawEyes(MoodState moodToDraw) {
        _leftEye.clearDisplay();
        _rightEye.clearDisplay();

        const unsigned char* leftBitmap = nullptr;
        const unsigned char* rightBitmap = nullptr;

        switch (moodToDraw) {
            case NEUTRAL:
                leftBitmap = epd_bitmap_normal_left;
                rightBitmap = epd_bitmap_normal_right;
                break;
            case HAPPY:
                leftBitmap = epd_bitmap_happy_left;
                rightBitmap = epd_bitmap_happy_right;
                break;
            case SAD:
                leftBitmap = epd_bitmap_sad_left;
                rightBitmap = epd_bitmap_sad_right;
                break;
            case ANGRY:
                leftBitmap = epd_bitmap_angry_left;
                rightBitmap = epd_bitmap_angry_right;
                break;
            case BORED:
                leftBitmap = epd_bitmap_bored_left;
                rightBitmap = epd_bitmap_bored_right;
                break;
            case LOVE:
                leftBitmap = love_animation_frames[_loveFrameIndex];
                rightBitmap = love_animation_frames[_loveFrameIndex];
                break;
            case CAT:
                leftBitmap = cat_animation_frames[_catFrameIndex];
                rightBitmap = cat_animation_frames[_catFrameIndex];
                break;
            case BLINKING:
                // Draw rectangles for blinking, no bitmap needed
                break;
        }

        if (leftBitmap && rightBitmap) {
            _leftEye.drawBitmap(0, 0, leftBitmap, 128, 64, SSD1306_WHITE);
            _rightEye.drawBitmap(0, 0, rightBitmap, 128, 64, SSD1306_WHITE);
        } else if (moodToDraw == BLINKING) {
            _leftEye.fillRect(10, 30, 108, 4, SSD1306_WHITE);
            _rightEye.fillRect(10, 30, 108, 4, SSD1306_WHITE);
        }
        
        _leftEye.display();
        _rightEye.display();
    }
};

#endif
