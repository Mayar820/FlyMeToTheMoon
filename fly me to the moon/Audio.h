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

    // Player settings (Settings in the main menu), 0 to 1
    float musicVolume = 1.0f;
    float sfxVolume = 1.0f;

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
    float outsideGameplaySongVol = 66.0f; // Clearly audible above wind while leaving headroom for SFX
    float caveGameplaySongVol = 58.0f;    // Slightly softer inside caves for atmosphere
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

    // --- Friend flight loop (Outro: fades in from FriendFlightBegin.wav, fades out on landing) ---
    sf::Music friendFlightMusic;
    bool friendFlightLoaded = false;
    float currentFriendFlightVol = 0.0f;
    float maxFriendFlightVol = 62.0f;
    float friendFlightFadeInSpeed = 42.0f;  // ~1.48s smooth crossfade from FriendFlightBegin.wav
    float friendFlightFadeOutSpeed = 45.0f; // ~1.38s smooth fade-out during the landing descent

    // --- Continuous dragging loop (for pushing/pulling rocks & crates) ---
    sf::SoundBuffer draggingBuffer;
    std::optional<sf::Sound> draggingSound;
    float currentDragVol = 0.0f;
    float maxDragVol = 70.0f;
    float dragFadeSpeed = 250.0f;

    // --- Continuous proximity / state loops ---
    // FriendFire.wav: loops while Level 3 fire wall is active (fades out on timeout or 3rd part pickup)
    sf::SoundBuffer friendFireBuffer;
    std::optional<sf::Sound> friendFireSound;
    float currentFriendFireVol = 0.0f;
    float maxFriendFireVol = 60.0f;
    float friendFireFadeSpeed = 90.0f;

    // FrozenFriend.wav: loops while near the trapped, frozen friend in Level 1
    sf::SoundBuffer frozenFriendBuffer;
    std::optional<sf::Sound> frozenFriendSound;
    float currentFrozenFriendVol = 0.0f;
    float maxFrozenFriendVol = 65.0f;
    float frozenFriendFadeSpeed = 160.0f;

    // EnemyFlight.wav: 2-slot rhythmic wingbeat timer (skips the file's trailing silence & speeds up with urgency)
    sf::SoundBuffer enemyFlightBuffer;
    std::optional<sf::Sound> enemyFlightSounds[2];
    int nextEnemyFlapIndex = 0;
    float enemyFlapTimer = 0.05f;
    float enemyFlapSlowInterval = 0.70f; // Seconds between flaps when far away
    float enemyFlapFastInterval = 0.42f; // Faster, urgent flaps when right behind the player
    float currentEnemyFlightVol = 0.0f;
    float maxEnemyFlightVol = 74.0f;
    float enemyFlightFadeSpeed = 130.0f;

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

    // --- Gameplay & story event SFX ---
    sf::SoundBuffer hitSpikeBuffer;          // HitOrSpikeDmg.wav (spikes, enemy hits, falling off)
    sf::SoundBuffer iceDmgBuffer;            // IceDmg.wav (falling ice crystals / ice damage)
    sf::SoundBuffer partCollectBuffer;       // PartCollect.wav (collecting ship parts / level clear)
    sf::SoundBuffer summonButtonBuffer;      // SummonButton.wav (final mystical friend-summoning button)
    sf::SoundBuffer checkpointBuffer;        // Checkpoint.wav (lighting a new lantern checkpoint)
    sf::SoundBuffer crashBuffer;             // Crash.wav (ship crash impact in the opening intro)
    sf::SoundBuffer friendFreedBuffer;       // FriendWhenFreed.wav (pulling the crystal off the friend)
    sf::SoundBuffer friendFlightBeginBuffer; // FriendFlightBegin.wav (friend taking off in Level 1 & Outro)

    // --- Intro, Monster & Finale cutscene SFX ---
    sf::SoundBuffer shipSound2Buffer;        // ShipSound2.wav (consistent looping ship engine in Intro)
    sf::SoundBuffer alarmSoundBuffer;        // AlarmSound.wav (storm warning alarm in Intro)
    sf::SoundBuffer shipBreakingBuffer;      // Shipbreaking.wav (ship breaking apart while falling)
    sf::SoundBuffer shipPartDroppedBuffer;   // Ship Part Dropped.wav (parts dropping off ship once)
    sf::SoundBuffer partGettingLostBuffer;   // PartGettingLost.wav (parts flying away & getting lost)
    sf::SoundBuffer monsterAppearanceBuffer; // MonsterApperance.wav (first appearance & Level 3)
    sf::SoundBuffer partsMergingBuffer;      // PartsMerging.wav (played once for each of the 3 parts merging)
    sf::SoundBuffer shipRepairedBuffer;      // ShipRepaired.wav (ship repaired confirmation in Outro)
    sf::SoundBuffer launchBuffer;            // Launch.mp3 (repaired ship launching home in Outro)

    std::optional<sf::Sound> hitSpikeSound;
    std::optional<sf::Sound> iceDmgSound;
    std::optional<sf::Sound> partCollectSound;
    std::optional<sf::Sound> summonButtonSound;
    std::optional<sf::Sound> checkpointSound;
    std::optional<sf::Sound> crashSound;
    std::optional<sf::Sound> friendFreedSound;
    std::optional<sf::Sound> friendFlightBeginSound;

    std::optional<sf::Sound> shipSound2;
    std::optional<sf::Sound> alarmSound;
    std::optional<sf::Sound> shipBreakingSound;
    std::optional<sf::Sound> shipPartDroppedSound;
    std::optional<sf::Sound> partGettingLostSound;
    std::optional<sf::Sound> monsterAppearanceSound;
    std::optional<sf::Sound> partsMergingSound;
    std::optional<sf::Sound> shipRepairedSound;
    std::optional<sf::Sound> launchSound;
};

void InitAudio(GameAudio& audio);

// Settings: 0 = silent, 1 = full volume
void SetMusicVolume(GameAudio& audio, float volume01);
void SetSfxVolume(GameAudio& audio, float volume01);
void UpdateAudio(GameAudio& audio, float dt, bool inCave, bool isWalking, bool onIce, bool isDragging,
                 float fireWallIntensity = 0.0f,
                 float frozenFriendIntensity = 0.0f,
                 float enemyFlightIntensity = 0.0f,
                 float friendFlightIntensity = 0.0f);

// Music phase controls (for UI and story teammates to call)
void StartMenuMusic(GameAudio& audio);
void StartGameplayMusic(GameAudio& audio);
void StartEndSong(GameAudio& audio);

// Sound effect triggers
void PlayJumpSound(GameAudio& audio);
void PlayLandSound(GameAudio& audio, bool onIce);
void PlaySummonButtonSound(GameAudio& audio);
void PlayHitSound(GameAudio& audio);
void PlayIceDmgSound(GameAudio& audio);
void PlayPartCollectSound(GameAudio& audio);
void PlayCheckpointSound(GameAudio& audio);
void PlayCrashSound(GameAudio& audio);
void StopCrashSound(GameAudio& audio);
void PlayFriendFreedSound(GameAudio& audio);
void PlayFriendFlightBeginSound(GameAudio& audio);

// Intro, Monster & Finale cutscene triggers
void PlayShipSound2(GameAudio& audio);
void StartAlarmSound(GameAudio& audio);
void StopAlarmSound(GameAudio& audio);
void PlayShipBreakingSound(GameAudio& audio);
void PlayShipPartDroppedSound(GameAudio& audio);
float GetShipPartDroppedDuration(const GameAudio& audio);
void PlayPartGettingLostSound(GameAudio& audio);
void PlayMonsterAppearanceSound(GameAudio& audio);
void PlayPartsMergingSound(GameAudio& audio);
void PlayShipRepairedSound(GameAudio& audio);
void PlayLaunchSound(GameAudio& audio);
void StopIntroSfx(GameAudio& audio);
void StopOutroSfx(GameAudio& audio);
