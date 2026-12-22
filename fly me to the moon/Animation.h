
#pragma once
#include <SFML/Graphics.hpp>
#include <deque>
#include <map>
#include <string>
#include <vector>

class Animator
{
public:
    explicit Animator(sf::Sprite& sprite, float footPadding = 0.f);

    bool loadClip(const std::string& name,
        const std::vector<std::string>& files,
        float frameTime, bool loop = true);

    bool hasClip(const std::string& name) const;

    sf::Vector2u frameSize(const std::string& clip) const;

    // Returns the dimensions of the currently displayed frame.
    sf::Vector2u currentFrameSize() const;

    void play(const std::string& name);
    void update(float dt);

private:
    struct Clip
    {
        std::vector<const sf::Texture*> frames;
        float frameTime = 0.1f;
        bool loop = true;
    };

    void applyFrame();

    sf::Sprite& m_sprite;
    float m_footPadding;

    std::deque<sf::Texture> m_textures;
    std::map<std::string, Clip> m_clips;

    std::string m_current;
    int m_frame = 0;
    float m_timer = 0.f;
};
