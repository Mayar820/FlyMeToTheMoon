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

// Returns a small random number between minVal and maxVal (used for natural pitch shifts)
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

    // 1. Two-layer wind ambience
    audio.midWindLoaded = LoadLoopTrack(audio.midWindMusic, folder + "FieldWind_MidPitch.wav", audio.currentMidWindVol);
    audio.lowWindLoaded = LoadLoopTrack(audio.lowWindMusic, folder + "FieldWind_LowPitch.wav", audio.currentLowWindVol);

    // 2. Looping dragging sound (starts silent and paused until the player pushes/pulls)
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

    // 3. Jump grunts (exact filenames with spaces)
    LoadVariantSfx(audio.jumpBuffers, audio.jumpSounds, audio.jumpCount, 2, folder + "jump 1.wav");
    LoadVariantSfx(audio.jumpBuffers, audio.jumpSounds, audio.jumpCount, 2, folder + "jump 2.wav");

    // 4. Alternating left and right footsteps on snow
    LoadVariantSfx(audio.snowStepBuffers, audio.snowStepSounds, audio.snowStepCount, 2, folder + "LeftFoot.wav");
    LoadVariantSfx(audio.snowStepBuffers, audio.snowStepSounds, audio.snowStepCount, 2, folder + "RightFoot.wav");

    // 5. Alternating left and right footsteps on ice
    LoadVariantSfx(audio.iceStepBuffers, audio.iceStepSounds, audio.iceStepCount, 2, folder + "IceLeft.wav");
    LoadVariantSfx(audio.iceStepBuffers, audio.iceStepSounds, audio.iceStepCount, 2, folder + "IceRight.wav");




    // 6. Surface-specific landings
    LoadSingleSfx(audio.landSnowBuffer, audio.landSnowSound, folder + "LandOnSnow.wav");
    LoadSingleSfx(audio.landIceBuffer, audio.landIceSound, folder + "LandOnIce.wav");

    // 7. Optional future sounds (safe to leave missing for now)
    LoadSingleSfx(audio.buttonBuffer, audio.buttonSound, folder + "button.wav");
    LoadSingleSfx(audio.hitBuffer, audio.hitSound, folder + "hit.wav");
    LoadSingleSfx(audio.levelClearBuffer, audio.levelClearSound, folder + "level_clear.wav");
}

void UpdateAudio(GameAudio& audio, float dt, bool inCave, bool isWalking, bool onIce, bool isDragging)
{
    float windStep = audio.windFadeSpeed * dt;

    // 1. Sharp mid-pitch wind: loud outside, almost silent inside caves
    if (audio.midWindLoaded)
    {
        float targetMid = inCave ? audio.caveMidWindVol : audio.outsideMidWindVol;
        audio.currentMidWindVol = MoveTowards(audio.currentMidWindVol, targetMid, windStep);
        audio.midWindMusic.setVolume(audio.currentMidWindVol);
    }

    // 2. Deep low-pitch wind: full body outside, muffled low rumble inside caves
    if (audio.lowWindLoaded)
    {
        float targetLow = inCave ? audio.caveLowWindVol : audio.outsideLowWindVol;
        audio.currentLowWindVol = MoveTowards(audio.currentLowWindVol, targetLow, windStep);
        audio.lowWindMusic.setVolume(audio.currentLowWindVol);
    }

    // 3. Smooth fade-in / fade-out for dragging rocks and crates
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

    // 4. Left / right footstep rhythm — switches automatically between ice and snow
// 4. Left / right footstep rhythm — switches automatically between ice and snow
    // Always let active cooldowns (like landing) count down in real time
    if (audio.stepTimer > 0.0f)
        audio.stepTimer -= dt;

    if (isWalking)
    {
        if (audio.stepTimer <= 0.0f)
        {
            // Slightly lower volumes leave room so overlapping sounds never distort or duck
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
        // Keep a small minimum wait so rapid A/D taps can't spam footsteps,
        // WITHOUT wiping out a longer cooldown (like a landing sound)
        if (audio.stepTimer < 0.06f)
            audio.stepTimer = 0.06f;
    }
}

void PlayJumpSound(GameAudio& audio)
{
    PlayNextVariant(audio.jumpSounds, audio.jumpCount, audio.nextJumpIndex, 0.96f, 1.04f, 85.0f);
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
        audio.buttonSound->play();
}

void PlayHitSound(GameAudio& audio)
{
    if (audio.hitSound.has_value())
        audio.hitSound->play();
}

void PlayLevelClearSound(GameAudio& audio)
{
    if (audio.levelClearSound.has_value())
        audio.levelClearSound->play();
}