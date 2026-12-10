#pragma once
#include <SFML/Graphics.hpp>
#include <deque>
#include <map>
#include <string>
#include <vector>

// Plays animations made of separate image files (one PNG per frame).
// The Animator owns the frame textures. It does not own the sprite; the sprite must outlive it.
class Animator
{
public:
    // footPadding = transparent pixels below the character's feet in the PNGs (0 if the feet touch the bottom edge)
    explicit Animator(sf::Sprite& sprite, float footPadding = 0.f);

    // Loads every file as one frame of the clip. Returns false (and prints the file name) if any fails.
    bool loadClip(const std::string& name, const std::vector<std::string>& files,
        float frameTime, bool loop = true);

    bool hasClip(const std::string& name) const;
    sf::Vector2u frameSize(const std::string& clip) const;   // size of the clip's first frame

    void play(const std::string& name);   // does nothing if that clip is already playing
    void update(float dt);                // call once per drawn frame

private:
    struct Clip
    {
        std::vector<const sf::Texture*> frames;
        float frameTime = 0.1f;
        bool  loop = true;
    };

    void applyFrame();

    sf::Sprite& m_sprite;
    float m_footPadding;
    std::deque<sf::Texture> m_textures;   // deque: textures never move in memory when more are added
    std::map<std::string, Clip> m_clips;
    std::string m_current;
    int   m_frame = 0;
    float m_timer = 0.f;
};
