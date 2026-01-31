#ifndef CONFIG_H
#define CONFIG_H

// --- HARDWARE CONFIG ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define ADDR_OLED     0x3C
#define ADDR_LCD      0x27 

// Pin untuk I2C bus kedua (mata kiri)
#define I2C_LEFT_SDA 17
#define I2C_LEFT_SCL 16

// --- WIFI & PORTAL CONFIG ---
#define AP_SSID "Robot Config"
#define AP_PASS "12345678"

// --- TELEGRAM ---
#define TELEGRAM_BOT_REQUEST_DELAY 1000 // Polling setiap 1 detik
#define TELEGRAM_MOOD_OVERRIDE_DURATION 20000 // Mood dari Telegram aktif selama 20 detik

// --- PERSONALITY ---
#define PERSONALITY_CHANGE_INTERVAL 15000 // Rata-rata interval ganti mood (ms)
#define PERSONALITY_BLINK_INTERVAL 3000   // Rata-rata interval kedip (ms)

// --- ANIMATION ---
#define LOVE_ANIMATION_SPEED 100 // Kecepatan animasi "love" (ms per frame)
#define CAT_ANIMATION_SPEED 100


#endif
