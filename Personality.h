#ifndef PERSONALITY_H
#define PERSONALITY_H

#include "config.h"
#include "emotion.h"

// Define a function pointer for the personality mood change callback
using PersonalityCallback = void (*)(MoodState, const char*, const char*);

class Personality {
public:
    Personality() {}

    void init() {
        randomSeed(analogRead(34)); // Seed the random number generator
        _lastPersonalityChange = millis();
    }

    void update(PersonalityCallback onMoodChange) {
        if (millis() - _lastPersonalityChange > _personalityInterval) {
            
            // Pick a new random mood (0-4, excluding LOVE)
            int randomMoodIndex = random(0, 5); 
            MoodState newMood = (MoodState)randomMoodIndex;

            String b1 = "";
            const char* b2 = "";
            int r = 0;
            switch(newMood) {
                case NEUTRAL: b1="Status: OK"; r=random(0,4); b2=msg_neutral[r]; break;
                case HAPPY:   b1="(^o^) HEHE"; r=random(0,4); b2=msg_happy[r]; break;
                case SAD:     b1="(T_T) HMM";  r=random(0,4); b2=msg_sad[r]; break;
                case ANGRY:   b1="(>_<) ARGH"; r=random(0,4); b2=msg_angry[r]; break;
                case BORED:   b1="(-_-) ZZZ";  r=random(0,4); b2=msg_bored[r]; break;
                case LOVE:    break; // LOVE is not part of the random personality
                case CAT: break;
            }
            
            // Call the callback to notify the main sketch
            if (onMoodChange) {
                onMoodChange(newMood, b1.c_str(), b2);
            }

            // Set the next interval
            int probability = random(0, 100); 
            if (probability < 80) {
                _personalityInterval = random(10000, 25000); 
            } else {
                _personalityInterval = random(3000, 6000); 
            }
            _lastPersonalityChange = millis();
        }
    }

private:
    unsigned long _lastPersonalityChange = 0;
    unsigned long _personalityInterval = PERSONALITY_CHANGE_INTERVAL;
};

#endif
