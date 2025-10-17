#pragma once

#include <string>

#if defined(__has_include)
#  if __has_include(<SFML/Audio.hpp>)
#    include <SFML/Audio.hpp>
#    define THELASTBEACON_HAS_SFML 1
#  else
#    define THELASTBEACON_HAS_SFML 0
#  endif
#else
#  define THELASTBEACON_HAS_SFML 0
#endif

// AudioManager wraps optional SFML audio playback with compile-time guards.
class AudioManager {
public:
    AudioManager();

    void playDay();
    void playNight();
    void playZombie();
    void playSuccess();
    void playStatic();

private:
#if THELASTBEACON_HAS_SFML
    sf::Music dayMusic;
    sf::Music nightMusic;
    sf::SoundBuffer zombieBuffer;
    sf::Sound zombieSound;
    sf::SoundBuffer successBuffer;
    sf::Sound successSound;
    sf::SoundBuffer staticBuffer;
    sf::Sound staticSound;
#endif
};

inline AudioManager::AudioManager() {
#if THELASTBEACON_HAS_SFML
    dayMusic.openFromFile("day.ogg");
    dayMusic.setLoop(true);
    nightMusic.openFromFile("night.ogg");
    nightMusic.setLoop(true);
    zombieBuffer.loadFromFile("zombie.ogg");
    zombieSound.setBuffer(zombieBuffer);
    successBuffer.loadFromFile("success.ogg");
    successSound.setBuffer(successBuffer);
    staticBuffer.loadFromFile("static.ogg");
    staticSound.setBuffer(staticBuffer);
#endif
}

inline void AudioManager::playDay() {
#if THELASTBEACON_HAS_SFML
    if (nightMusic.getStatus() == sf::SoundSource::Playing) {
        nightMusic.stop();
    }
    if (dayMusic.getStatus() != sf::SoundSource::Playing) {
        dayMusic.play();
    }
#endif
}

inline void AudioManager::playNight() {
#if THELASTBEACON_HAS_SFML
    if (dayMusic.getStatus() == sf::SoundSource::Playing) {
        dayMusic.stop();
    }
    if (nightMusic.getStatus() != sf::SoundSource::Playing) {
        nightMusic.play();
    }
#endif
}

inline void AudioManager::playZombie() {
#if THELASTBEACON_HAS_SFML
    zombieSound.play();
#endif
}

inline void AudioManager::playSuccess() {
#if THELASTBEACON_HAS_SFML
    successSound.play();
#endif
}

inline void AudioManager::playStatic() {
#if THELASTBEACON_HAS_SFML
    staticSound.play();
#endif
}
