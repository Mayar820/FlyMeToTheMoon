#include "Audio.h"
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <iostream>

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
        music.setVolume(startVolume);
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
    sound.setVolume(volume);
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
        audio.beginSongMusic.setVolume(0.0f);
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
        audio.gameplaySongMusic.setVolume(0.0f);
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
        audio.endSongMusic.setVolume(0.0f);
        audio.endSongLoaded = true;
    }
    else
    {
        std::cout << "Could not load " << folder << "EndSong.mp3 (ending song skipped)\n";
    }

    // 5. Looping dragging sound
    if (audio.draggingBuffer.loadFromFile(folder + "Dragging.wav"))
    {
        audio.draggingSound.emplace(audio.draggingBuffer);
        audio.draggingSound->setLooping(true);
        audio.draggingSound->setVolume(0.0f);
    }
    else
    {
        std::cout << "Could not load " << folder << "Dragging.wav (sound skipped)\n";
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

    // 10. Gameplay event sounds
    LoadSingleSfx(audio.hitSpikeBuffer, audio.hitSpikeSound, folder + "HitOrSpikeDmg.wav");
    LoadSingleSfx(audio.iceDmgBuffer, audio.iceDmgSound, folder + "IceDmg.wav");
    LoadSingleSfx(audio.partCollectBuffer, audio.partCollectSound, folder + "PartCollect.wav");
    LoadSingleSfx(audio.summonButtonBuffer, audio.summonButtonSound, folder + "SummonButton.wav");
    LoadSingleSfx(audio.buttonBuffer, audio.buttonSound, folder + "button.wav"); // Optional regular gate switch

    // Start in Main Menu mode by default (UI collaborator takes over from here)
    StartMenuMusic(audio);
}

void StartMenuMusic(GameAudio& audio)
{
    audio.musicState = MusicState::MenuIntro;

    if (audio.beginSongLoaded && audio.beginSongMusic.getStatus() != sf::Music::Status::Playing)
    {
        audio.currentBeginSongVol = 0.0f;
        audio.beginSongMusic.setVolume(0.0f);
        audio.beginSongMusic.play();
    }
}

void StartGameplayMusic(GameAudio& audio)
{
    audio.musicState = MusicState::Gameplay;

    if (audio.gameplaySongLoaded && audio.gameplaySongMusic.getStatus() != sf::Music::Status::Playing)
    {
        audio.currentGameplaySongVol = 0.0f;
        audio.gameplaySongMusic.setVolume(0.0f);
        audio.gameplaySongMusic.play();
    }
}

void StartEndSong(GameAudio& audio)
{
    // Guard: ignore duplicate calls if the ending state is already active
    if (audio.musicState == MusicState::Ending)
        return;

    audio.musicState = MusicState::Ending;

    if (audio.endSongLoaded)
    {
        audio.currentEndSongVol = 0.0f;
        audio.endSongMusic.stop(); // Guarantees playback starts cleanly at 0:00
        audio.endSongMusic.setVolume(0.0f);
        audio.endSongMusic.play();
    }
}

void UpdateAudio(GameAudio& audio, float dt, bool inCave, bool isWalking, bool onIce, bool isDragging)
{
    // 1. Main Menu / Intro song (fades in during MenuIntro, fades out and stops otherwise)
    if (audio.beginSongLoaded)
    {
        float targetBegin = (audio.musicState == MusicState::MenuIntro) ? audio.targetBeginSongVol : 0.0f;
        audio.currentBeginSongVol = MoveTowards(audio.currentBeginSongVol, targetBegin, audio.beginSongFadeSpeed * dt);
        audio.beginSongMusic.setVolume(audio.currentBeginSongVol);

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
        audio.gameplaySongMusic.setVolume(audio.currentGameplaySongVol);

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
        audio.midWindMusic.setVolume(audio.currentMidWindVol);
    }

    if (audio.lowWindLoaded)
    {
        float targetLow = windActive ? (inCave ? audio.caveLowWindVol : audio.outsideLowWindVol) : 0.0f;
        audio.currentLowWindVol = MoveTowards(audio.currentLowWindVol, targetLow, windStep);
        audio.lowWindMusic.setVolume(audio.currentLowWindVol);
    }

    // 4. Ending song (fades in during Ending, fades out and stops when returning to Menu)
    if (audio.endSongLoaded)
    {
        float targetEnd = (audio.musicState == MusicState::Ending) ? audio.targetEndSongVol : 0.0f;
        audio.currentEndSongVol = MoveTowards(audio.currentEndSongVol, targetEnd, audio.endSongFadeSpeed * dt);
        audio.endSongMusic.setVolume(audio.currentEndSongVol);

        if (audio.musicState != MusicState::Ending &&
            audio.currentEndSongVol <= 0.01f &&
            audio.endSongMusic.getStatus() == sf::Music::Status::Playing)
        {
            audio.endSongMusic.stop();
        }
    }

    // 5. Smooth fade-in / fade-out for dragging rocks and crates
    if (audio.draggingSound.has_value())
    {
        float targetDrag = isDragging ? audio.maxDragVol : 0.0f;
        audio.currentDragVol = MoveTowards(audio.currentDragVol, targetDrag, audio.dragFadeSpeed * dt);
        audio.draggingSound->setVolume(audio.currentDragVol);

        if (isDragging && audio.draggingSound->getStatus() != sf::Sound::Status::Playing)
            audio.draggingSound->play();
        else if (!isDragging && audio.currentDragVol <= 0.01f &&
                 audio.draggingSound->getStatus() == sf::Sound::Status::Playing)
            audio.draggingSound->pause();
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
        chosenSound->setVolume(72.0f);
        chosenSound->play();
    }

    // Count the landing as one full step beat so the first walking step follows naturally
    audio.stepTimer = audio.stepInterval;
}

void PlayButtonSound(GameAudio& audio)
{
    if (audio.buttonSound.has_value())
    {
        audio.buttonSound->setVolume(80.0f);
        audio.buttonSound->play();
    }
}

void PlaySummonButtonSound(GameAudio& audio)
{
    if (audio.summonButtonSound.has_value())
    {
        audio.summonButtonSound->setVolume(85.0f);
        audio.summonButtonSound->play();
    }
}

void PlayHitSound(GameAudio& audio)
{
    if (audio.hitSpikeSound.has_value())
    {
        audio.hitSpikeSound->setPitch(RandomRange(0.96f, 1.04f));
        audio.hitSpikeSound->setVolume(82.0f);
        audio.hitSpikeSound->play();
    }
}

void PlayIceDmgSound(GameAudio& audio)
{
    if (audio.iceDmgSound.has_value())
    {
        audio.iceDmgSound->setPitch(RandomRange(0.96f, 1.04f));
        audio.iceDmgSound->setVolume(82.0f);
        audio.iceDmgSound->play();
    }
}

void PlayPartCollectSound(GameAudio& audio)
{
    if (audio.partCollectSound.has_value())
    {
        audio.partCollectSound->setVolume(85.0f);
        audio.partCollectSound->play();
    }
}
