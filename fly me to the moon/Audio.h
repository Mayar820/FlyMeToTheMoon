#pragma once
#include <SFML/Audio.hpp>
#include <optional>
#include <string>

// The 3 music phases of the game (only one is active at a time)
enum class MusicState
{
    MenuIntro,  // BeginningSong.mp3 loops across Main Menu & Intro
    Gameplay,   // Background.mp3 (Ice Cavern) + two-layer ice-planet wind (reacts to caves)
    Ending      // EndSong.mp3 plays from jumping on the monster through Credits
};

struct GameAudio
{
    MusicState musicState = MusicState::MenuIntro;

    // --- Menu & Intro song ("Great Fairy Fountain") ---
    sf::Music beginSongMusic;
    bool beginSongLoaded = false;
    float currentBeginSongVol = 0.0f;
    float targetBeginSongVol = 75.0f;
    float beginSongFadeSpeed = 55.0f;

    // --- Gameplay background song (Background.mp3 - "Ice Cavern") ---
    sf::Music gameplaySongMusic;
    bool gameplaySongLoaded = false;
    float currentGameplaySongVol = 0.0f;
    float outsideGameplaySongVol = 45.0f; // Leaves headroom for wind, steps, and jumps
    float caveGameplaySongVol = 38.0f;    // Stays clear and atmospheric as wind muffles in caves
    float gameplaySongFadeSpeed = 35.0f;

    // --- Constant background wind (2 acoustic layers streamed from disk) ---
    // Starts at 0.0f because the game opens on the Main Menu
    sf::Music midWindMusic;
    sf::Music lowWindMusic;
    bool midWindLoaded = false;
    bool lowWindLoaded = false;

    float currentMidWindVol = 0.0f;
    float outsideMidWindVol = 50.0f;
    float caveMidWindVol = 5.0f;      // Cave walls block almost all sharp wind

    float currentLowWindVol = 0.0f;
    float outsideLowWindVol = 32.0f;
    float caveLowWindVol = 16.0f;     // Deep wind still rumbles softly inside

    float windFadeSpeed = 40.0f;      // Units per second (~1.3s full transition)

    // --- Ending song ("Fly Me to the Moon") ---
    sf::Music endSongMusic;
    bool endSongLoaded = false;
    float currentEndSongVol = 0.0f;
    float targetEndSongVol = 80.0f;
    float endSongFadeSpeed = 50.0f;   // Smooth ~1.6s fade-in

    // --- Continuous dragging loop (for pushing/pulling rocks & crates) ---
    sf::SoundBuffer draggingBuffer;
    std::optional<sf::Sound> draggingSound;
    float currentDragVol = 0.0f;
    float maxDragVol = 70.0f;
    float dragFadeSpeed = 250.0f;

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
    float stepInterval = 0.30f;

    // --- Surface-specific landing sounds ---
    sf::SoundBuffer landSnowBuffer;
    sf::SoundBuffer landIceBuffer;
    std::optional<sf::Sound> landSnowSound;
    std::optional<sf::Sound> landIceSound;

    // --- Gameplay event SFX ---
    sf::SoundBuffer hitSpikeBuffer;     // HitOrSpikeDmg.wav (spikes, enemy hits, falling off)
    sf::SoundBuffer iceDmgBuffer;       // IceDmg.wav (falling ice crystals / ice damage)
    sf::SoundBuffer partCollectBuffer;  // PartCollect.wav (collecting ship parts / level clear)
    sf::SoundBuffer summonButtonBuffer; // SummonButton.wav (final mystical friend-summoning button)
    sf::SoundBuffer buttonBuffer;       // Optional regular gate button click (button.wav)

    std::optional<sf::Sound> hitSpikeSound;
    std::optional<sf::Sound> iceDmgSound;
    std::optional<sf::Sound> partCollectSound;
    std::optional<sf::Sound> summonButtonSound;
    std::optional<sf::Sound> buttonSound;
};

void InitAudio(GameAudio& audio);
void UpdateAudio(GameAudio& audio, float dt, bool inCave, bool isWalking, bool onIce, bool isDragging);

// Music phase controls (for UI and story teammates to call)
void StartMenuMusic(GameAudio& audio);
void StartGameplayMusic(GameAudio& audio);
void StartEndSong(GameAudio& audio);

// Sound effect triggers
void PlayJumpSound(GameAudio& audio);
void PlayLandSound(GameAudio& audio, bool onIce);
void PlayButtonSound(GameAudio& audio);
void PlaySummonButtonSound(GameAudio& audio);
void PlayHitSound(GameAudio& audio);
void PlayIceDmgSound(GameAudio& audio);
void PlayPartCollectSound(GameAudio& audio);
