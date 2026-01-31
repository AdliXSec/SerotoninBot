#ifndef TELEGRAM_BOT_H
#define TELEGRAM_BOT_H

#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include "config.h"
#include "emotion.h"

// Define a function pointer type for the callback
// This makes the code cleaner. It means "a pointer to a function that takes a MoodState, String, and String, and returns void"
using BotCommandCallback = void (*)(MoodState, String, String);

class TelegramBot {
public:
    TelegramBot() {
      _client.setInsecure(); // Use this for ESP32 to accept SSL certificates
      _bot = nullptr;
    }

    void init(const String& token) {
      // Use 'new' to allocate the bot object on the heap, since its token is dynamic
      _bot = new UniversalTelegramBot(token, _client);
    }

    void checkNewMessages(BotCommandCallback onCommand) {
        if (!_bot) return; // Don't do anything if the bot is not initialized

        if (millis() > _lastTimeBotRan + TELEGRAM_BOT_REQUEST_DELAY) {
            int numNewMessages = _bot->getUpdates(_bot->last_message_received + 1);

            while (numNewMessages) {
                _handleMessages(numNewMessages, onCommand);
                numNewMessages = _bot->getUpdates(_bot->last_message_received + 1);
            }
            _lastTimeBotRan = millis();
        }
    }

private:
    WiFiClientSecure _client;
    UniversalTelegramBot* _bot;
    unsigned long _lastTimeBotRan = 0;

    void _handleMessages(int numNewMessages, BotCommandCallback onCommand) {
        for (int i = 0; i < numNewMessages; i++) {
            String chatId = _bot->messages[i].chat_id;
            String text = _bot->messages[i].text;
            String fromName = _bot->messages[i].from_name;
            
            String command = "";
            String body = "";
            int spaceIndex = text.indexOf(' ');
            if (spaceIndex != -1) {
                command = text.substring(0, spaceIndex);
                body = text.substring(spaceIndex + 1);
            } else {
                command = text;
            }

            MoodState newMood;
            bool validCommand = true;

            if (command == "/start") {
                _bot->sendMessage(chatId, "Halo! Robot aktif.", "");
                return; // Not a mood command, just return
            } else if (command == "/happy")  { newMood = HAPPY; }
              else if (command == "/sad")    { newMood = SAD; }
              else if (command == "/mad")    { newMood = ANGRY; }
              else if (command == "/bored")  { newMood = BORED; }
              else if (command == "/neutral"){ newMood = NEUTRAL; }
              else if (command == "/love")   { newMood = LOVE; }
              else if (command == "/cat")    { newMood = CAT; }
              else {
                validCommand = false;
              }

            if (validCommand) {
                // If a valid command was received, call the callback function
                // provided by the main sketch.
                if (onCommand) {
                    onCommand(newMood, fromName, body);
                }
                _bot->sendMessage(chatId, "Ekspresi diubah!", "");
            }
        }
    }
};

#endif
