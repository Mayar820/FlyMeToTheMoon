#include "Audio.h"
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <iostream>

// The player's settings (0 = silent, 1 = full). Every volume below is multiplied by one of these.
static float musicScale = 1.0f;   // the three songs
static float sfxScale = 1.0f;     // everything else: effects, footsteps, wind, loops

void SetMusicVolume(GameAudio& audio, float volume01)
{
    musicScale = std::clamp(volume01, 0.0f, 1.0f);
    audio.musicVolume = musicScale;
    // Songs that are playing change right away (UpdateAudio also re-applies it every frame)
    audio.beginSongMusic.setVolume(audio.currentBeginSongVol * musicScale);
    audio.gameplaySongMusic.setVolume(audio.currentGameplaySongVol * musicScale);
    audio.endSongMusic.setVolume(audio.currentEndSongVol * musicScale);
}

void SetSfxVolume(GameAudio& audio, float volume01)
{
    sfxScale = std::clamp(volume01, 0.0f, 1.0f);
    audio.sfxVolume = sfxScale;
}

// Moves a volume smoothly toward a target without overshooting it
static float MoveTowards(float current, float target, float maxStep)
{
    if (current < target)
        return std::min(current + maxStep, target);
    if (current > target)
        return std::max(current - maxStep, target);
    return target;
}

// Returns a small random number between minVal and maxVal (for natural pitch shifts)
static float RandomRange(float minVal, float maxVal)
{
    float t = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
    return minVal + t * (maxVal - minVal);
}

// Loads a looping background track safely
static bool LoadLoopTrack(sf::Music& music, const std::string& path, float startVolume)
{
    if (music.openFromFile(path))
    {
        music.setLooping(true);
        music.setVolume((startVolume) * sfxScale);
        music.play();
        return true;
    }

    std::cout << "Could not load " << path << " (track skipped)\n";
    return false;
}

// Loads a single sound effect safely
static void LoadSingleSfx(sf::SoundBuffer& buffer, std::optional<sf::Sound>& sound, const std::string& path)
{
    if (buffer.loadFromFile(path))
        sound.emplace(buffer);
    else
        std::cout << "Could not load " << path << " (sound skipped)\n";
}

// Loads a looping sound effect (starts silent and paused until faded in)
static void LoadLoopingSfx(sf::SoundBuffer& buffer, std::optional<sf::Sound>& sound, const std::string& path)
{
    if (buffer.loadFromFile(path))
    {
        sound.emplace(buffer);
        sound->setLooping(true);
        sound->setVolume((0.0f) * sfxScale);
    }
    else
    {
        std::cout << "Could not load " << path << " (looping sound skipped)\n";
    }
}

// Smoothly fades a looping sound effect in/out based on intensity (0.0f to 1.0f) and pauses when silent
static void UpdateLoopingSfx(std::optional<sf::Sound>& sound, float& currentVol, float maxVol,
                             float fadeSpeed, float intensity, float dt)
{
    if (!sound.has_value())
        return;

    float clamped = std::clamp(intensity, 0.0f, 1.0f);
    float targetVol = clamped * maxVol;
    currentVol = MoveTowards(currentVol, targetVol, fadeSpeed * dt);
    sound->setVolume((currentVol) * sfxScale);

    if (clamped > 0.01f && sound->getStatus() != sf::Sound::Status::Playing)
        sound->play();
    else if (clamped <= 0.01f && currentVol <= 0.01f &&
             sound->getStatus() == sf::Sound::Status::Playing)
        sound->pause();
}

// Loads a sound variation into the next slot of a 2-slot array
static void LoadVariantSfx(sf::SoundBuffer buffers[], std::optional<sf::Sound> sounds[],
                           int& count, int maxCount, const std::string& path)
{
    if (count >= maxCount)
        return;

    if (buffers[count].loadFromFile(path))
    {
        sounds[count].emplace(buffers[count]);
        count++;
    }
    else
    {
        std::cout << "Could not load " << path << " (sound skipped)\n";
    }
}

// Plays the next sound in a 2-slot array with a subtle pitch variation
static void PlayNextVariant(std::optional<sf::Sound> sounds[], int count, int& nextIndex,
                            float minPitch, float maxPitch, float volume)
{
    if (count == 0)
        return;

    sf::Sound& sound = *sounds[nextIndex];
    sound.setPitch(RandomRange(minPitch, maxPitch));
    sound.setVolume((volume) * sfxScale);
    sound.play();

    nextIndex = (nextIndex + 1) % count;
}

void InitAudio(GameAudio& audio)
{
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    const std::string folder = "assets/audio/";

    // 1. Main Menu & Intro song (loops cleanly while on the menu)
    if (audio.beginSongMusic.openFromFile(folder + "BeginningSong.mp3"))
    {
        audio.beginSongMusic.setLooping(true);
        audio.beginSongMusic.setVolume((0.0f) * musicScale);
        audio.beginSongLoaded = true;
    }
    else
    {
        std::cout << "Could not load " << folder << "BeginningSong.mp3 (menu song skipped)\n";
    }

    // 2. Gameplay background song (Ice Cavern -> Background.mp3)
    if (audio.gameplaySongMusic.openFromFile(folder + "Background.mp3"))
    {
        audio.gameplaySongMusic.setLooping(true);
        audio.gameplaySongMusic.setVolume((0.0f) * musicScale);
        audio.gameplaySongLoaded = true;
    }
    else
    {
        std::cout << "Could not load " << folder << "Background.mp3 (gameplay music skipped)\n";
    }

    // 3. Two-layer wind ambience (starts silent at 0.0f while on the Main Menu)
    audio.midWindLoaded = LoadLoopTrack(audio.midWindMusic, folder + "FieldWind_MidPitch.wav", 0.0f);
    audio.lowWindLoaded = LoadLoopTrack(audio.lowWindMusic, folder + "FieldWind_LowPitch.wav", 0.0f);

    // 4. Ending song: pre-open so there is no lag when jumping on the monster
    if (audio.endSongMusic.openFromFile(folder + "EndSong.mp3"))
    {
        audio.endSongMusic.setLooping(false);
        audio.endSongMusic.setVolume((0.0f) * musicScale);
        audio.endSongLoaded = true;
    }
    else
    {
        std::cout << "Could not load " << folder << "EndSong.mp3 (ending song skipped)\n";
    }

    // 4b. Friend flight loop (Outro): pre-open so it crossfades smoothly from FriendFlightBegin.wav
    if (audio.friendFlightMusic.openFromFile(folder + "FriendFlight.mp3"))
    {
        audio.friendFlightMusic.setLooping(true);
        audio.friendFlightMusic.setVolume((0.0f) * sfxScale);
        audio.friendFlightLoaded = true;
    }
    else
    {
        std::cout << "Could not load " << folder << "FriendFlight.mp3 (friend flight loop skipped)\n";
    }

    // 5. Looping gameplay & proximity sounds (dragging, fire wall, frozen friend)
    LoadLoopingSfx(audio.draggingBuffer, audio.draggingSound, folder + "Dragging.wav");
    LoadLoopingSfx(audio.friendFireBuffer, audio.friendFireSound, folder + "FriendFire.wav");
    LoadLoopingSfx(audio.frozenFriendBuffer, audio.frozenFriendSound, folder + "FrozenFriend.wav");

    // Flying enemy wingbeats: 2 sf::Sound slots share one buffer so fast flaps overlap cleanly without cutoff
    if (audio.enemyFlightBuffer.loadFromFile(folder + "EnemyFlight.wav"))
    {
        audio.enemyFlightSounds[0].emplace(audio.enemyFlightBuffer);
        audio.enemyFlightSounds[1].emplace(audio.enemyFlightBuffer);
        audio.enemyFlightSounds[0]->setVolume((0.0f) * sfxScale);
        audio.enemyFlightSounds[1]->setVolume((0.0f) * sfxScale);
    }
    else
    {
        std::cout << "Could not load " << folder << "EnemyFlight.wav (sound skipped)\n";
    }

    // 6. Jump grunts
    LoadVariantSfx(audio.jumpBuffers, audio.jumpSounds, audio.jumpCount, 2, folder + "jump 1.wav");
    LoadVariantSfx(audio.jumpBuffers, audio.jumpSounds, audio.jumpCount, 2, folder + "jump 2.wav");

    // 7. Snow footsteps
    LoadVariantSfx(audio.snowStepBuffers, audio.snowStepSounds, audio.snowStepCount, 2, folder + "LeftFoot.wav");
    LoadVariantSfx(audio.snowStepBuffers, audio.snowStepSounds, audio.snowStepCount, 2, folder + "RightFoot.wav");

    // 8. Ice footsteps
    LoadVariantSfx(audio.iceStepBuffers, audio.iceStepSounds, audio.iceStepCount, 2, folder + "IceLeft.wav");
    LoadVariantSfx(audio.iceStepBuffers, audio.iceStepSounds, audio.iceStepCount, 2, folder + "IceRight.wav");

    // 9. Surface-specific landings
    LoadSingleSfx(audio.landSnowBuffer, audio.landSnowSound, folder + "LandOnSnow.wav");
    LoadSingleSfx(audio.landIceBuffer, audio.landIceSound, folder + "LandOnIce.wav");

    // 10. Gameplay & story event sounds
    LoadSingleSfx(audio.hitSpikeBuffer, audio.hitSpikeSound, folder + "HitOrSpikeDmg.wav");
    LoadSingleSfx(audio.iceDmgBuffer, audio.iceDmgSound, folder + "IceDmg.wav");
    LoadSingleSfx(audio.partCollectBuffer, audio.partCollectSound, folder + "PartCollect.wav");
    LoadSingleSfx(audio.summonButtonBuffer, audio.summonButtonSound, folder + "SummonButton.wav");
    LoadSingleSfx(audio.checkpointBuffer, audio.checkpointSound, folder + "Checkpoint.wav");
    LoadSingleSfx(audio.crashBuffer, audio.crashSound, folder + "Crash.wav");
    LoadSingleSfx(audio.friendFreedBuffer, audio.friendFreedSound, folder + "FriendWhenFreed.wav");
    LoadSingleSfx(audio.friendFlightBeginBuffer, audio.friendFlightBeginSound, folder + "FriendFlightBegin.wav");

    // 11. Intro, Monster & Finale cutscene sounds
    LoadLoopingSfx(audio.shipSound2Buffer, audio.shipSound2, folder + "ShipSound2.wav");
    LoadLoopingSfx(audio.alarmSoundBuffer, audio.alarmSound, folder + "AlarmSound.wav");
    LoadSingleSfx(audio.shipBreakingBuffer, audio.shipBreakingSound, folder + "Shipbreaking.wav");
    LoadSingleSfx(audio.shipPartDroppedBuffer, audio.shipPartDroppedSound, folder + "Ship Part Dropped.wav");
    LoadSingleSfx(audio.partGettingLostBuffer, audio.partGettingLostSound, folder + "PartGettingLost.wav");

    // Supports exact filename "MonsterApperance.wav" (and falls back to "MonsterAppearance.wav" if renamed later)
    if (audio.monsterAppearanceBuffer.loadFromFile(folder + "MonsterApperance.wav") ||
        audio.monsterAppearanceBuffer.loadFromFile(folder + "MonsterAppearance.wav"))
    {
        audio.monsterAppearanceSound.emplace(audio.monsterAppearanceBuffer);
    }
    else
    {
        std::cout << "Could not load " << folder << "MonsterApperance.wav (sound skipped)\n";
    }

    LoadSingleSfx(audio.partsMergingBuffer, audio.partsMergingSound, folder + "PartsMerging.wav");
    LoadSingleSfx(audio.shipRepairedBuffer, audio.shipRepairedSound, folder + "ShipRepaired.wav");
    LoadSingleSfx(audio.launchBuffer, audio.launchSound, folder + "Launch.mp3");

    // Start in Main Menu mode by default (UI collaborator takes over from here)
    StartMenuMusic(audio);
}

void StartMenuMusic(GameAudio& audio)
{
    audio.musicState = MusicState::MenuIntro;

    if (audio.beginSongLoaded && audio.beginSongMusic.getStatus() != sf::Music::Status::Playing)
    {
        audio.currentBeginSongVol = 0.0f;
        audio.beginSongMusic.setVolume((0.0f) * musicScale);
        audio.beginSongMusic.play();
    }
}

void StartGameplayMusic(GameAudio& audio)
{
    audio.musicState = MusicState::Gameplay;

    if (audio.gameplaySongLoaded && audio.gameplaySongMusic.getStatus() != sf::Music::Status::Playing)
    {
        audio.currentGameplaySongVol = 0.0f;
        audio.gameplaySongMusic.setVolume((0.0f) * musicScale);
        audio.gameplaySongMusic.play();
    }
}

static const float END_SONG_STARTS_AT = 7.75f;   // seconds into EndSong.mp3

void StartEndSong(GameAudio& audio)
{
    // Guard: ignore duplicate calls if the ending state is already active
    if (audio.musicState == MusicState::Ending)
        return;

    audio.musicState = MusicState::Ending;

    if (audio.endSongLoaded)
    {
        // The recording opens with 7 very quiet seconds: start right before the singing, at full volume,
        // so the song is heard the moment the prince lands on his friend's back.
        audio.currentEndSongVol = audio.targetEndSongVol;
        audio.endSongMusic.stop();
        audio.endSongMusic.setVolume((audio.currentEndSongVol) * musicScale);
        audio.endSongMusic.play();
        audio.endSongMusic.setPlayingOffset(sf::seconds(END_SONG_STARTS_AT));
    }
}

void UpdateAudio(GameAudio& audio, float dt, bool inCave, bool isWalking, bool onIce, bool isDragging,
                 float fireWallIntensity, float frozenFriendIntensity, float enemyFlightIntensity,
                 float friendFlightIntensity)
{
    // 1. Main Menu / Intro song (fades in during MenuIntro, fades out and stops otherwise)
    if (audio.beginSongLoaded)
    {
        float targetBegin = (audio.musicState == MusicState::MenuIntro) ? audio.targetBeginSongVol : 0.0f;
        audio.currentBeginSongVol = MoveTowards(audio.currentBeginSongVol, targetBegin, audio.beginSongFadeSpeed * dt);
        audio.beginSongMusic.setVolume((audio.currentBeginSongVol) * musicScale);

        if (audio.musicState != MusicState::MenuIntro &&
            audio.currentBeginSongVol <= 0.01f &&
            audio.beginSongMusic.getStatus() == sf::Music::Status::Playing)
        {
            audio.beginSongMusic.stop(); // Resets to 0:00 for the next time we return to the menu
        }
    }

    // 2. Gameplay background song (Background.mp3 - active ONLY during Gameplay)
    if (audio.gameplaySongLoaded)
    {
        float targetGameplay = (audio.musicState == MusicState::Gameplay)
            ? (inCave ? audio.caveGameplaySongVol : audio.outsideGameplaySongVol)
            : 0.0f;
        audio.currentGameplaySongVol = MoveTowards(audio.currentGameplaySongVol, targetGameplay, audio.gameplaySongFadeSpeed * dt);
        audio.gameplaySongMusic.setVolume((audio.currentGameplaySongVol) * musicScale);

        if (audio.musicState != MusicState::Gameplay &&
            audio.currentGameplaySongVol <= 0.01f &&
            audio.gameplaySongMusic.getStatus() == sf::Music::Status::Playing)
        {
            audio.gameplaySongMusic.stop();
        }
    }

    // 3. Two-layer ice-planet wind (active ONLY during Gameplay)
    float windStep = audio.windFadeSpeed * dt;
    bool windActive = (audio.musicState == MusicState::Gameplay);

    if (audio.midWindLoaded)
    {
        float targetMid = windActive ? (inCave ? audio.caveMidWindVol : audio.outsideMidWindVol) : 0.0f;
        audio.currentMidWindVol = MoveTowards(audio.currentMidWindVol, targetMid, windStep);
        audio.midWindMusic.setVolume((audio.currentMidWindVol) * sfxScale);
    }

    if (audio.lowWindLoaded)
    {
        float targetLow = windActive ? (inCave ? audio.caveLowWindVol : audio.outsideLowWindVol) : 0.0f;
        audio.currentLowWindVol = MoveTowards(audio.currentLowWindVol, targetLow, windStep);
        audio.lowWindMusic.setVolume((audio.currentLowWindVol) * sfxScale);
    }

    // 4. Ending song (fades in during Ending, fades out and stops when returning to Menu)
    if (audio.endSongLoaded)
    {
        float targetEnd = (audio.musicState == MusicState::Ending) ? audio.targetEndSongVol : 0.0f;
        audio.currentEndSongVol = MoveTowards(audio.currentEndSongVol, targetEnd, audio.endSongFadeSpeed * dt);
        audio.endSongMusic.setVolume((audio.currentEndSongVol) * musicScale);

        if (audio.musicState != MusicState::Ending &&
            audio.currentEndSongVol <= 0.01f &&
            audio.endSongMusic.getStatus() == sf::Music::Status::Playing)
        {
            audio.endSongMusic.stop();
        }
    }

    // 5. Smooth fade-in / fade-out for continuous loops (dragging, fire wall, frozen friend)
    UpdateLoopingSfx(audio.draggingSound, audio.currentDragVol, audio.maxDragVol,
                     audio.dragFadeSpeed, isDragging ? 1.0f : 0.0f, dt);
    UpdateLoopingSfx(audio.friendFireSound, audio.currentFriendFireVol, audio.maxFriendFireVol,
                     audio.friendFireFadeSpeed, fireWallIntensity, dt);
    UpdateLoopingSfx(audio.frozenFriendSound, audio.currentFrozenFriendVol, audio.maxFrozenFriendVol,
                     audio.frozenFriendFadeSpeed, frozenFriendIntensity, dt);

    // 5b. Rhythmic flying enemy wingbeats — skips trailing silence and speeds up as the enemy closes in
    if (audio.enemyFlightSounds[0].has_value() && audio.enemyFlightSounds[1].has_value())
    {
        float clamped = std::clamp(enemyFlightIntensity, 0.0f, 1.0f);
        float targetVol = clamped * audio.maxEnemyFlightVol;
        audio.currentEnemyFlightVol = MoveTowards(audio.currentEnemyFlightVol, targetVol, audio.enemyFlightFadeSpeed * dt);

        // Keep any currently playing wingbeats synced to the smooth volume
        for (int i = 0; i < 2; i++)
        {
            if (audio.enemyFlightSounds[i]->getStatus() == sf::Sound::Status::Playing)
            {
                audio.enemyFlightSounds[i]->setVolume((audio.currentEnemyFlightVol) * sfxScale);
                if (clamped <= 0.01f && audio.currentEnemyFlightVol <= 0.01f)
                    audio.enemyFlightSounds[i]->stop();
            }
        }

        if (clamped > 0.01f)
        {
            audio.enemyFlapTimer -= dt;
            if (audio.enemyFlapTimer <= 0.0f)
            {
                sf::Sound& flap = *audio.enemyFlightSounds[audio.nextEnemyFlapIndex];
                float basePitch = 0.96f + clamped * 0.10f; // Slightly higher pitch when close for urgency
                flap.setPitch(basePitch + RandomRange(-0.03f, 0.03f));
                flap.setVolume((audio.currentEnemyFlightVol) * sfxScale);
                flap.play();

                audio.nextEnemyFlapIndex = (audio.nextEnemyFlapIndex + 1) % 2;
                audio.enemyFlapTimer = audio.enemyFlapSlowInterval
                    - clamped * (audio.enemyFlapSlowInterval - audio.enemyFlapFastInterval);
            }
        }
        else
        {
            // Ready for an immediate flap as soon as the next chase starts
            audio.enemyFlapTimer = 0.05f;
        }
    }

    // 5c. Friend flight loop (Outro): fades in from FriendFlightBegin.wav and fades out on landing
    if (audio.friendFlightLoaded)
    {
        float clamped = std::clamp(friendFlightIntensity, 0.0f, 1.0f);
        float targetVol = clamped * audio.maxFriendFlightVol;
        float fadeSpeed = (targetVol > audio.currentFriendFlightVol)
            ? audio.friendFlightFadeInSpeed
            : audio.friendFlightFadeOutSpeed;

        if (clamped > 0.01f && audio.friendFlightMusic.getStatus() != sf::Music::Status::Playing)
        {
            audio.currentFriendFlightVol = 0.0f;
            audio.friendFlightMusic.setVolume((0.0f) * sfxScale);
            audio.friendFlightMusic.play();
        }

        audio.currentFriendFlightVol = MoveTowards(audio.currentFriendFlightVol, targetVol, fadeSpeed * dt);
        audio.friendFlightMusic.setVolume((audio.currentFriendFlightVol) * sfxScale);

        if (clamped <= 0.01f && audio.currentFriendFlightVol <= 0.01f &&
            audio.friendFlightMusic.getStatus() == sf::Music::Status::Playing)
        {
            audio.friendFlightMusic.stop(); // Resets cleanly to 0:00 for the next playthrough
        }
    }

    // 6. Left / right footstep rhythm — always lets landing cooldowns finish cleanly
    if (audio.stepTimer > 0.0f)
        audio.stepTimer -= dt;

    if (isWalking)
    {
        if (audio.stepTimer <= 0.0f)
        {
            float volume = inCave ? 50.0f : 62.0f;
            float minPitch = inCave ? 0.88f : 0.94f;
            float maxPitch = inCave ? 0.98f : 1.06f;

            if (onIce)
            {
                PlayNextVariant(audio.iceStepSounds, audio.iceStepCount, audio.nextIceStepIndex,
                                minPitch, maxPitch, volume);
            }
            else
            {
                PlayNextVariant(audio.snowStepSounds, audio.snowStepCount, audio.nextSnowStepIndex,
                                minPitch, maxPitch, volume);
            }

            audio.stepTimer = audio.stepInterval;
        }
    }
    else
    {
        if (audio.stepTimer < 0.06f)
            audio.stepTimer = 0.06f;
    }
}

void PlayJumpSound(GameAudio& audio)
{
    PlayNextVariant(audio.jumpSounds, audio.jumpCount, audio.nextJumpIndex, 0.96f, 1.04f, 80.0f);
}

void PlayLandSound(GameAudio& audio, bool onIce)
{
    std::optional<sf::Sound>& chosenSound = onIce ? audio.landIceSound : audio.landSnowSound;

    if (chosenSound.has_value())
    {
        chosenSound->setPitch(RandomRange(0.95f, 1.05f));
        chosenSound->setVolume((72.0f) * sfxScale);
        chosenSound->play();
    }

    // Count the landing as one full step beat so the first walking step follows naturally
    audio.stepTimer = audio.stepInterval;
}

void PlaySummonButtonSound(GameAudio& audio)
{
    if (audio.summonButtonSound.has_value())
    {
        audio.summonButtonSound->setVolume((85.0f) * sfxScale);
        audio.summonButtonSound->play();
    }
}

void PlayHitSound(GameAudio& audio)
{
    if (audio.hitSpikeSound.has_value())
    {
        audio.hitSpikeSound->setPitch(RandomRange(0.96f, 1.04f));
        audio.hitSpikeSound->setVolume((82.0f) * sfxScale);
        audio.hitSpikeSound->play();
    }
}

void PlayIceDmgSound(GameAudio& audio)
{
    if (audio.iceDmgSound.has_value())
    {
        audio.iceDmgSound->setPitch(RandomRange(0.96f, 1.04f));
        audio.iceDmgSound->setVolume((82.0f) * sfxScale);
        audio.iceDmgSound->play();
    }
}

void PlayPartCollectSound(GameAudio& audio)
{
    if (audio.partCollectSound.has_value())
    {
        audio.partCollectSound->setVolume((100.0f) * sfxScale);
        audio.partCollectSound->play();
    }
}

void PlayCheckpointSound(GameAudio& audio)
{
    if (audio.checkpointSound.has_value())
    {
        audio.checkpointSound->setVolume((82.0f) * sfxScale);
        audio.checkpointSound->play();
    }
}

void PlayCrashSound(GameAudio& audio)
{
    if (audio.crashSound.has_value())
    {
        audio.crashSound->setVolume((88.0f) * sfxScale);
        audio.crashSound->play();
    }
}

void StopCrashSound(GameAudio& audio)
{
    if (audio.crashSound.has_value())
        audio.crashSound->stop();
}

void PlayFriendFreedSound(GameAudio& audio)
{
    if (audio.friendFreedSound.has_value())
    {
        audio.friendFreedSound->setVolume((80.0f) * sfxScale);
        audio.friendFreedSound->play();
    }
}

void PlayFriendFlightBeginSound(GameAudio& audio)
{
    if (audio.friendFlightBeginSound.has_value())
    {
        audio.friendFlightBeginSound->setVolume((80.0f) * sfxScale);
        audio.friendFlightBeginSound->play();
    }
}

void PlayShipSound2(GameAudio& audio)
{
    if (audio.shipSound2.has_value())
    {
        audio.shipSound2->setVolume((11.0f) * sfxScale);
        if (audio.shipSound2->getStatus() != sf::Sound::Status::Playing)
            audio.shipSound2->play();
    }
}

void StartAlarmSound(GameAudio& audio)
{
    if (audio.shipSound2.has_value())
        audio.shipSound2->stop();

    if (audio.alarmSound.has_value())
    {
        audio.alarmSound->setVolume((72.0f) * sfxScale);
        if (audio.alarmSound->getStatus() != sf::Sound::Status::Playing)
            audio.alarmSound->play();
    }
}

void StopAlarmSound(GameAudio& audio)
{
    if (audio.alarmSound.has_value())
        audio.alarmSound->stop();
}

void PlayShipBreakingSound(GameAudio& audio)
{
    if (audio.shipBreakingSound.has_value())
    {
        audio.shipBreakingSound->setVolume((84.0f) * sfxScale);
        audio.shipBreakingSound->play();
    }
}

void PlayShipPartDroppedSound(GameAudio& audio)
{
    if (audio.shipPartDroppedSound.has_value())
    {
        audio.shipPartDroppedSound->setVolume((84.0f) * sfxScale);
        audio.shipPartDroppedSound->play();
    }
}

float GetShipPartDroppedDuration(const GameAudio& audio)
{
    if (audio.shipPartDroppedSound.has_value())
        return audio.shipPartDroppedBuffer.getDuration().asSeconds();
    return 0.0f;
}

void PlayPartGettingLostSound(GameAudio& audio)
{
    if (audio.partGettingLostSound.has_value())
    {
        audio.partGettingLostSound->setVolume((80.0f) * sfxScale);
        audio.partGettingLostSound->play();
    }
}

void PlayMonsterAppearanceSound(GameAudio& audio)
{
    if (audio.monsterAppearanceSound.has_value())
    {
        audio.monsterAppearanceSound->setVolume((88.0f) * sfxScale);
        audio.monsterAppearanceSound->play();
    }
}

void PlayPartsMergingSound(GameAudio& audio)
{
    if (audio.partsMergingSound.has_value())
    {
        audio.partsMergingSound->setVolume((100.0f) * sfxScale);
        audio.partsMergingSound->play();
    }
}

void PlayShipRepairedSound(GameAudio& audio)
{
    if (audio.shipRepairedSound.has_value())
    {
        audio.shipRepairedSound->setVolume((88.0f) * sfxScale);
        audio.shipRepairedSound->play();
    }
}

void PlayLaunchSound(GameAudio& audio)
{
    if (audio.launchSound.has_value())
    {
        audio.launchSound->setVolume((86.0f) * sfxScale);
        audio.launchSound->play();
    }
}

void StopIntroSfx(GameAudio& audio)
{
    if (audio.shipSound2.has_value())           audio.shipSound2->stop();
    if (audio.alarmSound.has_value())           audio.alarmSound->stop();
    if (audio.shipBreakingSound.has_value())    audio.shipBreakingSound->stop();
    if (audio.crashSound.has_value())           audio.crashSound->stop();
    if (audio.shipPartDroppedSound.has_value()) audio.shipPartDroppedSound->stop();
    if (audio.partGettingLostSound.has_value()) audio.partGettingLostSound->stop();
    if (audio.monsterAppearanceSound.has_value()) audio.monsterAppearanceSound->stop();
}

void StopOutroSfx(GameAudio& audio)
{
    if (audio.partsMergingSound.has_value())      audio.partsMergingSound->stop();
    if (audio.shipRepairedSound.has_value())      audio.shipRepairedSound->stop();
    if (audio.launchSound.has_value())            audio.launchSound->stop();
    if (audio.friendFlightBeginSound.has_value()) audio.friendFlightBeginSound->stop();
    if (audio.friendFlightLoaded)
    {
        audio.friendFlightMusic.stop();
        audio.currentFriendFlightVol = 0.0f;
        audio.friendFlightMusic.setVolume((0.0f) * sfxScale);
    }
}
