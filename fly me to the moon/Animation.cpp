
#include "Animation.h"
#include <iostream>

Animator::Animator(sf::Sprite& sprite, float footPadding)
    : m_sprite(sprite), m_footPadding(footPadding)
{
}

bool Animator::loadClip(const std::string& name,
    const std::vector<std::string>& files,
    float frameTime, bool loop)
{
    Clip clip;
    clip.frameTime = frameTime > 0.f ? frameTime : 0.1f;
    clip.loop = loop;

    const size_t firstNew = m_textures.size();

    for (const std::string& file : files)
    {
        m_textures.emplace_back();

        if (!m_textures.back().loadFromFile(file))
        {
            std::cout << "Could not load " << file << "\n";
            m_textures.resize(firstNew);
            return false;
        }

        clip.frames.push_back(&m_textures.back());
    }

    if (clip.frames.empty())
        return false;

    m_clips[name] = clip;
    return true;
}

bool Animator::hasClip(const std::string& name) const
{
    return m_clips.find(name) != m_clips.end();
}

sf::Vector2u Animator::frameSize(const std::string& clip) const
{
    auto it = m_clips.find(clip);

    if (it == m_clips.end())
        return { 1, 1 };

    return it->second.frames.front()->getSize();
}

sf::Vector2u Animator::currentFrameSize() const
{
    if (m_current.empty())
        return { 1, 1 };

    auto it = m_clips.find(m_current);

    if (it == m_clips.end() ||
        m_frame >= static_cast<int>(it->second.frames.size()))
        return { 1, 1 };

    return it->second.frames[m_frame]->getSize();
}

void Animator::play(const std::string& name)
{
    if (name == m_current)
        return;

    if (!hasClip(name))
        return;

    m_current = name;
    m_frame = 0;
    m_timer = 0.f;

    applyFrame();
}

void Animator::update(float dt)
{
    if (m_current.empty())
        return;

    const Clip& c = m_clips.at(m_current);
    const int count = static_cast<int>(c.frames.size());

    m_timer += dt;

    while (m_timer >= c.frameTime)
    {
        m_timer -= c.frameTime;

        if (m_frame + 1 < count)
            ++m_frame;
        else if (c.loop)
            m_frame = 0;
        else
        {
            m_timer = 0.f;
            break;
        }
    }

    applyFrame();
}

void Animator::applyFrame()
{
    const sf::Texture& tex =
        *m_clips.at(m_current).frames[m_frame];

    m_sprite.setTexture(tex, true);

    const sf::Vector2u s = tex.getSize();

    // Origin at the bottom-center of the frame.
    m_sprite.setOrigin({
        s.x / 2.f,
        static_cast<float>(s.y) - m_footPadding
        });
}
