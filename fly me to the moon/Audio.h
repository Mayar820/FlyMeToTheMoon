#pragma once
#include <SFML/Audio.hpp>
#include <optional>
#include <string>

struct GameAudio
{
    // --- Constant background wind (2 acoustic layers streamed from disk) ---
    sf::Music midWindMusic;
    sf::Music lowWindMusic;
    bool midWindLoaded = false;
    bool lowWindLoaded = false;

    // Volume targets (0.0f = silent, 100.0f = full)
    float currentMidWindVol = 70.0f;
    float outsideMidWindVol = 70.0f;
    float caveMidWindVol = 5.0f;      // Cave walls block almost all sharp wind

    float currentLowWindVol = 45.0f;
    float outsideLowWindVol = 45.0f;
    float caveLowWindVol = 22.0f;     // Deep wind still rumbles softly inside

    float windFadeSpeed = 45.0f;      // Units per second (~1.4s full transition)

    // --- Continuous dragging loop (for pushing/pulling rocks & crates) ---
    sf::SoundBuffer draggingBuffer;
    std::optional<sf::Sound> draggingSound;
    float currentDragVol = 0.0f;
    float maxDragVol = 75.0f;
    float dragFadeSpeed = 250.0f;     // Fast fade so pushing feels snappy without clicks

    // --- Jump grunts (alternates jump 1 and jump 2) ---
    sf::SoundBuffer jumpBuffers[2];
    std::optional<sf::Sound> jumpSounds[2];
    int jumpCount = 0;
    int nextJumpIndex = 0;

    // --- Snow footsteps (alternates LeftFoot and RightFoot) ---
    sf::SoundBuffer snowStepBuffers[2];
    std::optional<sf::Sound> snowStepSounds[2];
    int snowStepCount = 0;
    int nextSnowStepIndex = 0;

    // --- Ice footsteps (alternates IceLeft and IceRight) ---
    sf::SoundBuffer iceStepBuffers[2];
    std::optional<sf::Sound> iceStepSounds[2];
    int iceStepCount = 0;
    int nextIceStepIndex = 0;

    float stepTimer = 0.06f;
    float stepInterval = 0.30f;       // Seconds between left and right steps

    // --- Surface-specific landing sounds ---
    sf::SoundBuffer landSnowBuffer;
    sf::SoundBuffer landIceBuffer;
    std::optional<sf::Sound> landSnowSound;
    std::optional<sf::Sound> landIceSound;

    // --- Optional extra SFX (safely skipped until you add files for them) ---
    sf::SoundBuffer buttonBuffer;
    sf::SoundBuffer hitBuffer;
    sf::SoundBuffer levelClearBuffer;
    std::optional<sf::Sound> buttonSound;
    std::optional<sf::Sound> hitSound;
    std::optional<sf::Sound> levelClearSound;
};

void InitAudio(GameAudio& audio);
void UpdateAudio(GameAudio& audio, float dt, bool inCave, bool isWalking, bool onIce, bool isDragging);

void PlayJumpSound(GameAudio& audio);
void PlayLandSound(GameAudio& audio, bool onIce);
void PlayButtonSound(GameAudio& audio);
void PlayHitSound(GameAudio& audio);
void PlayLevelClearSound(GameAudio& audio);