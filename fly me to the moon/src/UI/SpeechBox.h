#pragma once

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <string>
#include "UiStyle.h"
#include "../Core/Game.h"

using namespace std;
using namespace sf;

// ==========================================
// SPEECH BOX: one look for everything that is said in the game
// ==========================================
// Used by the F dialogues (Interaction.cpp), the short lines during play (GameScreen.cpp) and the cutscenes.
// A line is written "SPEAKER|text", for example "PRINCE|My ship!". Speakers with a portrait: PRINCE,
// FRIEND, and LITTLE CREATURE (the friend while the ice still has it).
// The letters appear one by one; time = seconds since the line started.
// (header-only on purpose: no project file changes needed)

const float SPEECH_LETTERS_PER_SECOND = 42;
const float SPEECH_WIDTH = 760;
const float SPEECH_HEIGHT = 116;

struct SpeechArt
{
	Texture prince, friendly, sick;
	bool hasPrince = false, hasFriend = false, hasSick = false;
	bool tried = false;
};
inline SpeechArt speechArt;

inline void LoadSpeechArt()
{
	if (speechArt.tried) return;
	speechArt.tried = true;
	speechArt.hasPrince = speechArt.prince.loadFromFile("assets/ui/portrait_prince.png");
	speechArt.hasFriend = speechArt.friendly.loadFromFile("assets/ui/portrait_friend.png");
	speechArt.hasSick = speechArt.sick.loadFromFile("assets/ui/portrait_sick.png");
	speechArt.prince.setSmooth(true);
	speechArt.sick.setSmooth(true);
	speechArt.friendly.setSmooth(true);
}

inline string SpeechSpeaker(const string& line)
{
	size_t bar = line.find('|');
	return bar == string::npos ? "" : line.substr(0, bar);
}

inline string SpeechWords(const string& line)
{
	size_t bar = line.find('|');
	return bar == string::npos ? line : line.substr(bar + 1);
}

// Seconds until every letter of the line is on the screen
inline float SpeechTypingTime(const string& line)
{
	return SpeechWords(line).size() / SPEECH_LETTERS_PER_SECOND;
}

// Breaks a text into lines that fit (measured with the real font)
inline string WrapText(const Font& font, const string& words, unsigned size, float maxWidth)
{
	string out, row;
	size_t i = 0;
	while (i < words.size())
	{
		size_t space = words.find(' ', i);
		string word = words.substr(i, space == string::npos ? string::npos : space - i);
		string longer = row.empty() ? word : row + " " + word;
		if (!row.empty() && Text(font, longer, size).getLocalBounds().size.x > maxWidth)
		{
			out += row + "\n";
			row = word;
		}
		else row = longer;
		if (space == string::npos) break;
		i = space + 1;
	}
	return out + row;
}

// bottom = the lower edge of the box on the screen. alpha 0..1. showNext = the small "F" key in the corner.
inline void DrawSpeechBox(RenderTarget& target, const string& line, float time, float alpha, float bottom, bool showNext = false)
{
	if (alpha <= 0.01f) return;
	LoadSpeechArt();
	const Font& font = game.uiFont;
	string speaker = SpeechSpeaker(line);
	bool isSick = speaker == "LITTLE CREATURE", isFriend = speaker == "FRIEND" || isSick;
	Color accent = isSick ? Color(196, 160, 214) : isFriend ? AMBER : SKY;

	float open = EaseOutCubic(time / 0.25f);
	Vector2f size = { SPEECH_WIDTH, SPEECH_HEIGHT };
	Vector2f at = { (WIDTH - size.x) / 2, bottom - size.y + (1 - open) * 24 };
	alpha *= open;

	ConvexShape shadow = MakeRoundedRect(at + Vector2f(0, 6), size, 22, 10);
	shadow.setFillColor(Color(0, 0, 0, (uint8_t)(80 * alpha)));
	target.draw(shadow);
	ConvexShape box = MakeRoundedRect(at, size, 22, 10);
	box.setFillColor(Color(22, 28, 48, (uint8_t)(238 * alpha)));
	box.setOutlineThickness(3);
	box.setOutlineColor(Faded(accent, alpha));
	target.draw(box);

	// The portrait stands in a round window that sticks out of the box on the left (the friend: on the right)
	const Texture* face = isSick ? (speechArt.hasSick ? &speechArt.sick : nullptr) : isFriend ? (speechArt.hasFriend ? &speechArt.friendly : nullptr)
		: (speaker == "PRINCE" && speechArt.hasPrince) ? &speechArt.prince : nullptr;
	float textLeft = at.x + 34, textWidth = size.x - 68;
	if (face)
	{
		const float R = 60;
		Vector2f c = { isFriend ? at.x + size.x - 62 : at.x + 62, at.y + size.y / 2 - 12 };
		CircleShape ring(R, 48);
		ring.setOrigin({ R, R });
		ring.setPosition(c);
		ring.setFillColor(isSick ? Color(66, 62, 104, (uint8_t)(255 * alpha)) : isFriend ? Color(92, 52, 44, (uint8_t)(255 * alpha)) : Color(58, 92, 140, (uint8_t)(255 * alpha)));
		ring.setOutlineThickness(4);
		ring.setOutlineColor(Faded(accent, alpha));
		target.draw(ring);
		Sprite s(*face);
		Vector2u t = face->getSize();
		float k = 112.f / t.y;
		float talk = time < SpeechTypingTime(line) ? sin(time * 22) * 1.8f : 0;   // it bobs while speaking
		s.setOrigin({ t.x / 2.f, (float)t.y });
		s.setScale({ k, k });
		s.setPosition({ c.x, c.y + 53 + talk });
		s.setColor(Color(255, 255, 255, (uint8_t)(255 * alpha)));
		target.draw(s);
		textWidth = size.x - 190;
		textLeft = isFriend ? at.x + 34 : at.x + 146;
	}

	if (!speaker.empty())
	{
		Text name(font, speaker == "PRINCE" ? "THE PRINCE" : speaker, 17);
		name.setLetterSpacing(1.6f);
		name.setFillColor(Faded(accent, alpha));
		name.setPosition({ textLeft, at.y + 14 });
		target.draw(name);
	}

	string all = WrapText(font, SpeechWords(line), 24, textWidth);
	Text words(font, all.substr(0, (size_t)max(0.f, time * SPEECH_LETTERS_PER_SECOND)), 24);
	words.setLineSpacing(0.95f);
	words.setFillColor(Faded(SNOW, alpha));
	words.setPosition({ textLeft, at.y + (speaker.empty() ? 26 : 40) });
	target.draw(words);

	if (showNext && time > SpeechTypingTime(line))
	{
		float bob = sin(time * 5) * 2;
		Vector2f p = { isFriend ? at.x + size.x - 170 : at.x + size.x - 40, at.y + size.y - 22 + bob };
		ConvexShape key = MakeRoundedRect(p - Vector2f(15, 15), { 30, 30 }, 7);
		key.setFillColor(Faded(SNOW, alpha));
		target.draw(key);
		target.draw(MakeCenteredText(font, "F", 19, p, Faded(NAVY, alpha)));
	}
}

// A drawn key with what it does next to it ("F  TALK"), centered on the screen
inline void DrawKeyHint(RenderTarget& target, const string& key, const string& action, float y, float time)
{
	const Font& font = game.uiFont;
	Text k(font, key, 21), a(font, action, 21);
	float keyWidth = max(38.f, k.getLocalBounds().size.x + 24);
	float width = keyWidth + 14 + a.getLocalBounds().size.x;
	float x = (WIDTH - width) / 2, press = max(0.f, sin(time * 4)) * 3;

	ConvexShape panel = MakeRoundedRect({ x - 14, y - 29 }, { width + 34, 58 }, 20, 8);
	panel.setFillColor(Color(22, 28, 48, 205));
	target.draw(panel);
	ConvexShape base = MakeRoundedRect({ x, y - 15 }, { keyWidth, 38 }, 9);
	base.setFillColor(Color(120, 140, 170));
	target.draw(base);
	ConvexShape face = MakeRoundedRect({ x, y - 20 + press }, { keyWidth, 38 }, 9);
	face.setFillColor(SNOW);
	target.draw(face);
	target.draw(MakeCenteredText(font, key, 21, { x + keyWidth / 2, y - 1 + press }, NAVY));
	Text label = MakeCenteredText(font, action, 21, { x + keyWidth + 14 + a.getLocalBounds().size.x / 2, y }, SNOW);
	target.draw(label);
}
