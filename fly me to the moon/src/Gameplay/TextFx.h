#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <algorithm>
#include <iostream>
#include "../Core/Game.h"

using namespace sf;
using namespace std;

// ==========================================
// TEXT FX: animated game words ("ROAAAR", "RUN!", "CRACK"...)
// ==========================================
// The words are written with our own font, Ridgecut (assets/fonts/Ridgecut.otf, traced from the team's sheet,
// editable SVGs in tools/font/ridgecut_svg), and get their look from MATERIALS below (gradient, outline,
// drop shadow, shine), so the look can change without redrawing letters.
// The movement (squash & stretch, tilt, shiver, spiral, split, glow rings, particles) and the small effect
// sprites (sparks, shards, rings...) come from the art team's Alpine text pack: assets/textfx/
// (data/animation_presets.json, data/manifest.json, sprites/fx). This is a C++ port of the pack's
// reference runtime (runtime/alpine-text.js). Edit the JSON and the game picks it up.
//
// Use:  SpawnTextFx("roaaar", worldPosition, true);   (true = in the world, false = on the screen)
// Included only by GameScreen.cpp (header-only on purpose: no project file changes needed).

// ==========================================
// SETTINGS
// ==========================================

const char* const TEXT_FX_FOLDER = "assets/textfx/";
const float TEXT_FX_SIZE = 0.8f;          // everything a bit smaller than the pack's suggested widths
const float TEXT_FX_WORLD_VIEW = 1067;    // world width the camera shows (GameScreen: 600 tall at 16:9)
const float TEXT_FX_OPACITY = 0.95f;
const float TEXT_FX_EFFECTS_OPACITY = 0.8f;
const float TEXT_FX_INTENSITY = 0.75f;    // particles: 0 = none, 1 = full, 2 = extra
const int TEXT_FX_MAX = 5;                // at most this many words at once (the oldest goes first)

// ---- The words' look: Ridgecut + a material (change these freely) ----
const char* const TEXT_FX_FONT = "assets/fonts/Ridgecut.otf";
const unsigned TEXT_FX_FONT_SIZE = 150;   // the words are drawn this big once, then scaled by the animations

struct TextMaterial
{
	Color top, bottom;          // fill gradient, top to bottom
	Color outline;
	float outlineThickness;
	Color shadow;
	Vector2f shadowOffset;
	float shine;                // 0..1, a soft white gloss on the upper part of the letters
};

const TextMaterial MATERIAL_ICE   = { Color(250, 254, 255), Color(40, 150, 235), Color(16, 34, 74), 13, Color(10, 20, 45, 150), { 7, 10 }, 0.55f };
const TextMaterial MATERIAL_GOLD  = { Color(255, 248, 170), Color(245, 125, 20), Color(70, 32, 12), 13, Color(40, 18, 8, 150), { 7, 10 }, 0.5f };
const TextMaterial MATERIAL_POWER = { Color(255, 236, 120), Color(225, 60, 30), Color(60, 14, 18), 13, Color(35, 8, 10, 150), { 7, 10 }, 0.45f };

// ==========================================
// A SMALL JSON READER (just enough for the pack's two files)
// ==========================================

enum JsonType { JSON_NULL, JSON_NUMBER, JSON_STRING, JSON_BOOL, JSON_ARRAY, JSON_OBJECT };

struct JsonValue
{
	JsonType type = JSON_NULL;
	double number = 0;
	string text;
	bool flag = false;
	vector<JsonValue> items;     // array items, or object values
	vector<string> keys;         // object keys (same order as items)
};

static void JsonSkipSpaces(const string& s, size_t& i)
{
	while (i < s.size() && (s[i] == ' ' || s[i] == '\n' || s[i] == '\r' || s[i] == '\t')) i++;
}

static string JsonReadString(const string& s, size_t& i)
{
	string out;
	i++;   // opening quote
	while (i < s.size() && s[i] != '"')
	{
		if (s[i] == '\\' && i + 1 < s.size())
		{
			i++;
			if (s[i] == 'n') out += '\n';
			else if (s[i] == 't') out += '\t';
			else if (s[i] == 'u') { out += '?'; i += 4; }   // not needed by the pack
			else out += s[i];
		}
		else out += s[i];
		i++;
	}
	i++;   // closing quote
	return out;
}

static JsonValue JsonParse(const string& s, size_t& i)
{
	JsonValue v;
	JsonSkipSpaces(s, i);
	if (i >= s.size()) return v;
	char c = s[i];
	if (c == '{')
	{
		v.type = JSON_OBJECT;
		i++;
		JsonSkipSpaces(s, i);
		while (i < s.size() && s[i] != '}')
		{
			string key = JsonReadString(s, i);
			JsonSkipSpaces(s, i);
			i++;   // ':'
			v.keys.push_back(key);
			v.items.push_back(JsonParse(s, i));
			JsonSkipSpaces(s, i);
			if (i < s.size() && s[i] == ',') i++;
			JsonSkipSpaces(s, i);
		}
		i++;
	}
	else if (c == '[')
	{
		v.type = JSON_ARRAY;
		i++;
		JsonSkipSpaces(s, i);
		while (i < s.size() && s[i] != ']')
		{
			v.items.push_back(JsonParse(s, i));
			JsonSkipSpaces(s, i);
			if (i < s.size() && s[i] == ',') i++;
			JsonSkipSpaces(s, i);
		}
		i++;
	}
	else if (c == '"') { v.type = JSON_STRING; v.text = JsonReadString(s, i); }
	else if (s.compare(i, 4, "true") == 0) { v.type = JSON_BOOL; v.flag = true; i += 4; }
	else if (s.compare(i, 5, "false") == 0) { v.type = JSON_BOOL; i += 5; }
	else if (s.compare(i, 4, "null") == 0) { i += 4; }
	else
	{
		v.type = JSON_NUMBER;
		char* end = nullptr;
		v.number = strtod(s.c_str() + i, &end);
		size_t next = end - s.c_str();
		i = (next > i) ? next : i + 1;   // never get stuck on a character that isn't a number
	}
	return v;
}

static const JsonValue* JsonGet(const JsonValue& object, const string& key)
{
	for (int i = 0; i < (int)object.keys.size(); i++)
		if (object.keys[i] == key) return &object.items[i];
	return nullptr;
}

static float JsonNumber(const JsonValue& object, const string& key, float fallback)
{
	const JsonValue* v = JsonGet(object, key);
	return (v && v->type == JSON_NUMBER) ? (float)v->number : fallback;
}

static string JsonText(const JsonValue& object, const string& key)
{
	const JsonValue* v = JsonGet(object, key);
	return (v && v->type == JSON_STRING) ? v->text : "";
}

static bool JsonLoadFile(const string& path, JsonValue& out)
{
	ifstream file(path, ios::binary);
	if (!file) return false;
	stringstream buffer;
	buffer << file.rdbuf();
	string s = buffer.str();
	size_t i = 0;
	out = JsonParse(s, i);
	return out.type == JSON_OBJECT;
}

// ==========================================
// THE MOTION DATA
// ==========================================

enum FxEase { EASE_LINEAR, EASE_IN_QUAD, EASE_OUT_QUAD, EASE_IN_CUBIC, EASE_OUT_CUBIC, EASE_IN_OUT_CUBIC,
	EASE_OUT_BACK, EASE_OUT_EXPO, EASE_OUT_SINE, EASE_STEP };

enum FxTrackId { TRACK_X, TRACK_Y, TRACK_OPACITY, TRACK_SCALE_X, TRACK_SCALE_Y, TRACK_ROTATION, TRACK_SKEW_X,
	TRACK_JITTER, TRACK_SPLIT, TRACK_COUNT };
const char* const TRACK_NAMES[TRACK_COUNT] = { "x", "y", "opacity", "scaleX", "scaleY", "rotation", "skewX", "jitter", "split" };

enum FxPattern { PATTERN_BURST, PATTERN_TRAIL, PATTERN_ORBIT, PATTERN_RISE };

struct FxKey
{
	float t = 0;
	float value = 0;
	FxEase ease = EASE_LINEAR;   // the easing INTO this key
};

struct FxTracks
{
	vector<FxKey> track[TRACK_COUNT];
};

struct FxOverlay
{
	string sprite;
	bool front = false;
	bool follow = false;
	FxTracks tracks;
};

struct FxEmitter
{
	string sprite;
	int count = 0;
	FxPattern pattern = PATTERN_BURST;
	float start = 0, spread = 0, life = 1, size = 0.1f, travel = 0.3f, gravity = 0;
	Vector2f origin;
	bool front = true;
	bool follow = false;
};

struct FxProfile
{
	string id;
	float duration = 1;
	float widthFraction = 0.25f;
	FxTracks tracks;
	bool hasSpiral = false;
	vector<FxKey> spiralRadius, spiralAngle;
	vector<FxOverlay> overlays;
	vector<FxEmitter> emitters;
	bool hasFragments = false;
	string fragments[2];
};

struct FxSprite
{
	string id;
	string category;             // "word", "variant", "fragment" (made from the font) or "fx" (a PNG)
	string text;                 // the word to write (words and variants)
	string base;                 // for variants and fragments: the word they belong to
	Texture texture;
	Vector2f pivot = { 0.5f, 0.5f };
	bool loaded = false;
};

struct FxParticle
{
	int emitter = 0;
	float index = 0, birth = 0, life = 1, angle = 0, size = 0, travel = 0, rotation = 0, spin = 0, offset = 0;
};

struct FxInstance
{
	int profile = 0;
	string variant;              // "" or a variant sprite id (e.g. "roaaar_power")
	Vector2f position;           // centre (world or screen pixels)
	bool worldSpace = true;
	float width = 200;           // nominal word width in pixels
	float elapsed = 0;           // negative = still waiting (delay)
	float rotation = 0;
	vector<FxParticle> particles;
};

struct TextFxSystem
{
	bool loaded = false;
	vector<FxProfile> profiles;
	vector<FxSprite> sprites;
	vector<FxInstance> instances;
	unsigned seed = 7;
};

static TextFxSystem textFx;   // the one text effect system (GameScreen, the intro and the outro use it)

// ==========================================
// LOADING
// ==========================================

static FxEase ParseEase(const string& name)
{
	if (name == "inQuad") return EASE_IN_QUAD;
	if (name == "outQuad") return EASE_OUT_QUAD;
	if (name == "inCubic") return EASE_IN_CUBIC;
	if (name == "outCubic") return EASE_OUT_CUBIC;
	if (name == "inOutCubic") return EASE_IN_OUT_CUBIC;
	if (name == "outBack") return EASE_OUT_BACK;
	if (name == "outExpo") return EASE_OUT_EXPO;
	if (name == "outSine") return EASE_OUT_SINE;
	if (name == "step") return EASE_STEP;
	return EASE_LINEAR;
}

static vector<FxKey> ParseKeys(const JsonValue* list)
{
	vector<FxKey> keys;
	if (!list || list->type != JSON_ARRAY) return keys;
	for (const JsonValue& k : list->items)
	{
		if (k.items.size() < 2) continue;
		FxKey key;
		key.t = (float)k.items[0].number;
		key.value = (float)k.items[1].number;
		if (k.items.size() >= 3) key.ease = ParseEase(k.items[2].text);
		keys.push_back(key);
	}
	return keys;
}

static FxTracks ParseTracks(const JsonValue* tracks)
{
	FxTracks out;
	if (!tracks) return out;
	for (int i = 0; i < TRACK_COUNT; i++)
		out.track[i] = ParseKeys(JsonGet(*tracks, TRACK_NAMES[i]));
	return out;
}

static int FindFxSprite(const string& id)
{
	for (int i = 0; i < (int)textFx.sprites.size(); i++)
		if (textFx.sprites[i].id == id) return i;
	return -1;
}

static int FindFxProfile(const string& id)
{
	for (int i = 0; i < (int)textFx.profiles.size(); i++)
		if (textFx.profiles[i].id == id) return i;
	return -1;
}

// ---- Drawing a word with Ridgecut and a material, once, into a texture ----

// Fill shader: a vertical gradient across the letters (gl_Vertex is the text's own, local position)
static const char* GRADIENT_VERTEX =
	"varying float localY;"
	"void main()"
	"{"
	"    gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;"
	"    gl_TexCoord[0] = gl_TextureMatrix[0] * gl_MultiTexCoord0;"
	"    gl_FrontColor = gl_Color;"
	"    localY = gl_Vertex.y;"
	"}";
static const char* GRADIENT_FRAGMENT =
	"uniform sampler2D texture;"
	"uniform float top;"
	"uniform float bottom;"
	"uniform vec4 colorTop;"
	"uniform vec4 colorBottom;"
	"varying float localY;"
	"void main()"
	"{"
	"    float t = clamp((localY - top) / (bottom - top), 0.0, 1.0);"
	"    vec4 c = mix(colorTop, colorBottom, t);"
	"    float a = texture2D(texture, gl_TexCoord[0].xy).a;"
	"    gl_FragColor = vec4(c.rgb, c.a * a * gl_Color.a);"
	"}";

static Font textFxFont;
static Shader gradientShader;
static int gradientState = 0;   // 0 = not tried, 1 = works, 2 = not available (plain colours instead)

static void DrawGradientText(RenderTarget& target, Text& text, Color top, Color bottom, float topY, float bottomY)
{
	if (gradientState == 0)
		gradientState = (Shader::isAvailable() && gradientShader.loadFromMemory(GRADIENT_VERTEX, GRADIENT_FRAGMENT)) ? 1 : 2;
	if (gradientState == 1)
	{
		gradientShader.setUniform("texture", Shader::CurrentTexture);
		gradientShader.setUniform("top", topY);
		gradientShader.setUniform("bottom", bottomY);
		gradientShader.setUniform("colorTop", Glsl::Vec4(top));
		gradientShader.setUniform("colorBottom", Glsl::Vec4(bottom));
		text.setFillColor(Color::White);
		target.draw(text, &gradientShader);
	}
	else
	{
		text.setFillColor(Color((top.r + bottom.r) / 2, (top.g + bottom.g) / 2, (top.b + bottom.b) / 2, top.a));
		target.draw(text);
	}
}

// The word in Ridgecut with its material: drop shadow, outline, gradient fill, shine
static bool RenderWord(const string& word, const TextMaterial& m, Texture& out)
{
	Text text(textFxFont, word, TEXT_FX_FONT_SIZE);
	FloatRect b = text.getLocalBounds();
	float pad = m.outlineThickness + max(m.shadowOffset.x, m.shadowOffset.y) + 10;
	Vector2u size = { (unsigned)ceilf(b.size.x + 2 * pad), (unsigned)ceilf(b.size.y + 2 * pad) };
	RenderTexture canvas;
	if (!canvas.resize(size)) return false;
	canvas.clear(Color::Transparent);
	Vector2f at = { pad - b.position.x, pad - b.position.y };

	// 1. Soft drop shadow: the outlined word stamped a few times around the offset
	text.setOutlineThickness(m.outlineThickness);
	for (int i = 0; i < 8; i++)
	{
		float a = i * 3.14159265f / 4;
		Color c = m.shadow;
		c.a = (uint8_t)(m.shadow.a / 5);
		text.setFillColor(c);
		text.setOutlineColor(c);
		text.setPosition(at + m.shadowOffset + Vector2f(cosf(a) * 3, sinf(a) * 3));
		canvas.draw(text);
	}
	// 2. Outline
	text.setPosition(at);
	text.setFillColor(m.outline);
	text.setOutlineColor(m.outline);
	canvas.draw(text);
	// 3. Gradient fill
	text.setOutlineThickness(0);
	DrawGradientText(canvas, text, m.top, m.bottom, b.position.y, b.position.y + b.size.y);
	// 4. Shine: white fading out over the upper part of the letters
	if (m.shine > 0)
		DrawGradientText(canvas, text, Color(255, 255, 255, (uint8_t)(255 * m.shine)), Color(255, 255, 255, 0),
			b.position.y, b.position.y + b.size.y * 0.45f);
	canvas.display();
	out = canvas.getTexture();
	out.setSmooth(true);
	return true;
}

// The two halves of a broken word (CRACK, SNAP!): same canvas, split along a jagged line down the middle
static void SplitWord(const Texture& word, Texture& left, Texture& right)
{
	Image whole = word.copyToImage();
	Vector2u size = whole.getSize();
	Image a = whole, b = whole;
	for (unsigned y = 0; y < size.y; y++)
	{
		float zigzag = (fmodf(y / 22.f, 2.f) < 1 ? fmodf(y / 22.f, 1.f) : 1 - fmodf(y / 22.f, 1.f)) * 26 - 13;
		float cut = size.x * 0.5f + zigzag + (y - size.y * 0.5f) * 0.12f;
		for (unsigned x = 0; x < size.x; x++)
		{
			if (x < cut) b.setPixel({ x, y }, Color::Transparent);
			else a.setPixel({ x, y }, Color::Transparent);
		}
	}
	if (left.loadFromImage(a)) left.setSmooth(true);
	if (right.loadFromImage(b)) right.setSmooth(true);
}

static const TextMaterial& MaterialFor(const string& id)
{
	if (id == "got_it") return MATERIAL_GOLD;
	if (id == "roaaar_power") return MATERIAL_POWER;
	return MATERIAL_ICE;   // everything else, and "got_it_ice"
}

// Loads the sprites and motion data once. If something is missing, the game simply shows no text effects.
static bool LoadTextFx()
{
	if (textFx.loaded) return true;
	string folder = TEXT_FX_FOLDER;
	JsonValue manifest, presets;
	if (!JsonLoadFile(folder + "data/manifest.json", manifest) || !JsonLoadFile(folder + "data/animation_presets.json", presets))
	{
		cout << "Text effects not found under " << folder << " (playing without them)\n";
		return false;
	}

	// Sprites (one PNG per word, variant, fragment and effect)
	const JsonValue* sprites = JsonGet(manifest, "sprites");
	if (sprites)
	{
		textFx.sprites.reserve(sprites->keys.size());   // Textures must not move once loaded
		for (int i = 0; i < (int)sprites->keys.size(); i++)
		{
			const JsonValue& s = sprites->items[i];
			textFx.sprites.emplace_back();
			FxSprite& sprite = textFx.sprites.back();
			sprite.id = sprites->keys[i];
			sprite.category = JsonText(s, "category");
			sprite.text = JsonText(s, "text");
			sprite.base = JsonText(s, "base");
			const JsonValue* pivot = JsonGet(s, "pivot");
			if (pivot && pivot->items.size() == 2) sprite.pivot = { (float)pivot->items[0].number, (float)pivot->items[1].number };
			if (sprite.category == "fx")   // sparks, shards, rings... stay the art team's pictures
			{
				sprite.loaded = sprite.texture.loadFromFile(folder + JsonText(s, "file"));
				sprite.texture.setSmooth(true);
			}
		}
	}

	// Words and variants: written with Ridgecut + a material. Then the broken halves of CRACK / SNAP!
	if (!textFxFont.openFromFile(TEXT_FX_FONT))
		cout << "Missing font: " << TEXT_FX_FONT << " (text effects need it)\n";
	else
	{
		for (FxSprite& sprite : textFx.sprites)
			if ((sprite.category == "word" || sprite.category == "variant") && !sprite.text.empty())
				sprite.loaded = RenderWord(sprite.text, MaterialFor(sprite.id), sprite.texture);
		for (FxSprite& sprite : textFx.sprites)
		{
			if (sprite.category != "fragment" || sprite.loaded) continue;
			int whole = FindFxSprite(sprite.base);
			int left = FindFxSprite(sprite.base + "_left");
			int right = FindFxSprite(sprite.base + "_right");
			if (whole < 0 || left < 0 || right < 0 || !textFx.sprites[whole].loaded) continue;
			SplitWord(textFx.sprites[whole].texture, textFx.sprites[left].texture, textFx.sprites[right].texture);
			textFx.sprites[left].loaded = true;
			textFx.sprites[right].loaded = true;
		}
	}

	// Animation profiles
	const JsonValue* profiles = JsonGet(presets, "profiles");
	if (profiles)
	{
		for (int i = 0; i < (int)profiles->keys.size(); i++)
		{
			const JsonValue& p = profiles->items[i];
			FxProfile profile;
			profile.id = profiles->keys[i];
			profile.duration = JsonNumber(p, "duration", 1);
			profile.widthFraction = JsonNumber(p, "widthFraction", 0.25f);
			profile.tracks = ParseTracks(JsonGet(p, "tracks"));
			if (const JsonValue* spiral = JsonGet(p, "spiral"))
			{
				profile.hasSpiral = true;
				profile.spiralRadius = ParseKeys(JsonGet(*spiral, "radius"));
				profile.spiralAngle = ParseKeys(JsonGet(*spiral, "angle"));
			}
			if (const JsonValue* overlays = JsonGet(p, "overlays"))
				for (const JsonValue& o : overlays->items)
				{
					FxOverlay overlay;
					overlay.sprite = JsonText(o, "sprite");
					overlay.front = JsonText(o, "layer") == "front";
					const JsonValue* follow = JsonGet(o, "follow");
					overlay.follow = follow && follow->flag;
					overlay.tracks = ParseTracks(JsonGet(o, "tracks"));
					profile.overlays.push_back(overlay);
				}
			if (const JsonValue* emitters = JsonGet(p, "emitters"))
				for (const JsonValue& e : emitters->items)
				{
					FxEmitter emitter;
					emitter.sprite = JsonText(e, "sprite");
					emitter.count = (int)JsonNumber(e, "count", 0);
					string pattern = JsonText(e, "pattern");
					emitter.pattern = pattern == "trail" ? PATTERN_TRAIL : pattern == "orbit" ? PATTERN_ORBIT : pattern == "rise" ? PATTERN_RISE : PATTERN_BURST;
					emitter.start = JsonNumber(e, "start", 0);
					emitter.spread = JsonNumber(e, "spread", 0);
					emitter.life = JsonNumber(e, "life", 1);
					emitter.size = JsonNumber(e, "size", 0.1f);
					emitter.travel = JsonNumber(e, "travel", 0.3f);
					emitter.gravity = JsonNumber(e, "gravity", 0);
					const JsonValue* origin = JsonGet(e, "origin");
					if (origin && origin->items.size() == 2) emitter.origin = { (float)origin->items[0].number, (float)origin->items[1].number };
					emitter.front = JsonText(e, "layer") != "back";
					const JsonValue* follow = JsonGet(e, "follow");
					emitter.follow = follow && follow->flag;
					profile.emitters.push_back(emitter);
				}
			if (const JsonValue* fragments = JsonGet(p, "fragments"))
				if (fragments->items.size() == 2)
				{
					profile.hasFragments = true;
					profile.fragments[0] = fragments->items[0].text;
					profile.fragments[1] = fragments->items[1].text;
				}
			textFx.profiles.push_back(profile);
		}
	}
	textFx.loaded = !textFx.profiles.empty();
	return textFx.loaded;
}

// ==========================================
// THE MATHS (same formulas as the pack's runtime)
// ==========================================

static float FxClamp(float v, float lo = 0, float hi = 1) { return max(lo, min(hi, v)); }

static float FxEaseValue(FxEase e, float t)
{
	switch (e)
	{
	case EASE_IN_QUAD: return t * t;
	case EASE_OUT_QUAD: return 1 - (1 - t) * (1 - t);
	case EASE_IN_CUBIC: return t * t * t;
	case EASE_OUT_CUBIC: return 1 - powf(1 - t, 3);
	case EASE_IN_OUT_CUBIC: return t < 0.5f ? 4 * t * t * t : 1 - powf(-2 * t + 2, 3) / 2;
	case EASE_OUT_BACK: return 1 + 2.70158f * powf(t - 1, 3) + 1.70158f * powf(t - 1, 2);
	case EASE_OUT_EXPO: return t >= 1 ? 1 : 1 - powf(2, -10 * t);
	case EASE_OUT_SINE: return sinf(t * 3.14159265f / 2);
	case EASE_STEP: return t >= 1 ? 1.f : 0.f;
	default: return t;
	}
}

// The value of a curve at time t (0..1)
static float FxSample(const vector<FxKey>& keys, float t, float fallback)
{
	if (keys.empty()) return fallback;
	if (t <= keys[0].t) return keys[0].value;
	for (int i = 1; i < (int)keys.size(); i++)
	{
		const FxKey& a = keys[i - 1];
		const FxKey& b = keys[i];
		if (t <= b.t)
		{
			float span = (b.t - a.t) != 0 ? (b.t - a.t) : 1;
			return a.value + (b.value - a.value) * FxEaseValue(b.ease, FxClamp((t - a.t) / span));
		}
	}
	return keys.back().value;
}

struct FxPose
{
	float x = 0, y = 0, opacity = 1, scaleX = 1, scaleY = 1, rotation = 0, skewX = 0, jitter = 0, split = 0;
};

static FxPose FxSamplePose(const FxTracks& tracks, float t)
{
	FxPose p;
	p.x = FxSample(tracks.track[TRACK_X], t, 0);
	p.y = FxSample(tracks.track[TRACK_Y], t, 0);
	p.opacity = FxClamp(FxSample(tracks.track[TRACK_OPACITY], t, 1));
	p.scaleX = FxSample(tracks.track[TRACK_SCALE_X], t, 1);
	p.scaleY = FxSample(tracks.track[TRACK_SCALE_Y], t, 1);
	p.rotation = FxSample(tracks.track[TRACK_ROTATION], t, 0);
	p.skewX = FxSample(tracks.track[TRACK_SKEW_X], t, 0);
	p.jitter = FxSample(tracks.track[TRACK_JITTER], t, 0);
	p.split = max(0.f, FxSample(tracks.track[TRACK_SPLIT], t, 0));
	return p;
}

// The word's pose: its curves + the spiral path + a smooth shiver
static FxPose FxWordPose(const FxProfile& profile, float t)
{
	FxPose s = FxSamplePose(profile.tracks, t);
	if (profile.hasSpiral)
	{
		float r = FxSample(profile.spiralRadius, t, 0);
		float a = FxSample(profile.spiralAngle, t, 0) * 3.14159265f / 180;
		s.x += cosf(a) * r;
		s.y += sinf(a) * r * 0.65f;
	}
	float seconds = t * profile.duration;
	s.x += s.jitter * (0.68f * sinf(seconds * 132) + 0.32f * sinf(seconds * 233));
	s.y += s.jitter * 0.42f * cosf(seconds * 181);
	s.rotation += s.jitter * 92 * sinf(seconds * 149);
	return s;
}

// Repeatable random numbers (the pack's "mulberry32"), so every word plays the same way for a seed
static float FxRandom(unsigned& state)
{
	state += 0x6D2B79F5u;
	uint32_t t = state;
	t = (t ^ (t >> 15)) * (t | 1u);
	t ^= t + (t ^ (t >> 7)) * (t | 61u);
	return ((t ^ (t >> 14)) & 0xFFFFFFFFu) / 4294967296.0f;
}

static vector<FxParticle> FxMakeParticles(const FxProfile& profile, unsigned seed)
{
	vector<FxParticle> all;
	unsigned state = seed;
	for (int e = 0; e < (int)profile.emitters.size(); e++)
	{
		const FxEmitter& em = profile.emitters[e];
		for (int i = 0; i < em.count; i++)
		{
			FxParticle p;
			p.emitter = e;
			p.index = i / (float)max(1, em.count - 1);
			p.angle = 2 * 3.14159265f * (i / (float)em.count + FxRandom(state) * 0.10f);
			p.birth = em.start + em.spread * p.index;
			p.life = em.life * (0.80f + 0.20f * FxRandom(state));
			p.size = em.size * (0.72f + 0.55f * FxRandom(state));
			p.travel = em.travel * (0.70f + 0.50f * FxRandom(state));
			p.rotation = FxRandom(state) * 360;
			p.spin = (FxRandom(state) - 0.5f) * 340;
			p.offset = (FxRandom(state) - 0.5f) * 0.25f;
			all.push_back(p);
		}
	}
	return all;
}

// ==========================================
// SPAWN / UPDATE
// ==========================================

// Starts a word. position = its centre (world pixels if worldSpace, else screen pixels).
// sizeScale makes it bigger/smaller, delay waits before it starts, variant e.g. "roaaar_power".
static void SpawnTextFx(const string& id, Vector2f position, bool worldSpace, float sizeScale = 1, float delay = 0,
	const string& variant = "", float rotation = 0)
{
	if (!textFx.loaded) return;
	int p = FindFxProfile(id);
	if (p < 0) return;
	if ((int)textFx.instances.size() >= TEXT_FX_MAX)
		textFx.instances.erase(textFx.instances.begin());

	FxInstance fx;
	fx.profile = p;
	fx.position = position;
	fx.worldSpace = worldSpace;
	float view = worldSpace ? TEXT_FX_WORLD_VIEW : (float)WIDTH;
	fx.width = textFx.profiles[p].widthFraction * view * TEXT_FX_SIZE * sizeScale;
	fx.elapsed = -delay;
	fx.rotation = rotation;
	int v = variant.empty() ? -1 : FindFxSprite(variant);
	if (v >= 0 && textFx.sprites[v].base == id) fx.variant = variant;
	fx.particles = FxMakeParticles(textFx.profiles[p], textFx.seed++ * 7919u + 1);
	textFx.instances.push_back(fx);
}

// A world position -> screen pixels, for the normal game camera (600 world units tall, its left edge at cameraLeft).
// Words that should stay readable while the camera moves (e.g. during the chase) are placed on the screen.
static Vector2f TextFxWorldToScreen(Vector2f world, float cameraLeft)
{
	float scale = HEIGHT / 600.f;
	return { (world.x - cameraLeft) * scale, world.y * scale };
}

static void UpdateTextFx(float deltaTime)
{
	for (int i = 0; i < (int)textFx.instances.size(); i++)
		textFx.instances[i].elapsed += deltaTime;
	for (int i = (int)textFx.instances.size() - 1; i >= 0; i--)
		if (textFx.instances[i].elapsed >= textFx.profiles[textFx.instances[i].profile].duration)
			textFx.instances.erase(textFx.instances.begin() + i);
}

static void ClearTextFx()
{
	textFx.instances.clear();
}

// ==========================================
// DRAWING
// ==========================================

static Transform FxSkew(float degrees)
{
	float k = tanf(FxClamp(degrees, -60, 60) * 3.14159265f / 180);
	return Transform(1, k, 0, 0, 1, 0, 0, 0, 1);
}

// Draws one sprite "width" units wide (1 = the word's width) centred on (x, y), under transform "parent"
static void FxDrawSprite(RenderTarget& target, const Transform& parent, const string& id, float x, float y, float width,
	float alpha, float rotation = 0)
{
	int i = FindFxSprite(id);
	if (i < 0 || !textFx.sprites[i].loaded || alpha <= 0.003f) return;
	const FxSprite& s = textFx.sprites[i];
	Vector2u size = s.texture.getSize();
	Sprite sprite(s.texture);
	sprite.setOrigin({ size.x * s.pivot.x, size.y * s.pivot.y });
	sprite.setScale({ width / size.x, width / size.x });
	sprite.setPosition({ x, y });
	sprite.setRotation(degrees(rotation));
	sprite.setColor(Color(255, 255, 255, (uint8_t)(255 * FxClamp(alpha))));
	target.draw(sprite, RenderStates(parent));
}

static void FxDrawLayer(RenderTarget& target, const Transform& base, const FxInstance& fx, const FxPose& word, float t,
	bool front, float fxAlpha)
{
	const FxProfile& p = textFx.profiles[fx.profile];
	if (fxAlpha <= 0) return;
	float intensity = FxClamp(TEXT_FX_INTENSITY, 0, 2);

	// Glow rings, arcs, glows
	for (const FxOverlay& ov : p.overlays)
	{
		if (ov.front != front) continue;
		FxPose a = FxSamplePose(ov.tracks, t);
		if (a.opacity <= 0) continue;
		Transform m = base;
		m.translate({ a.x + (ov.follow ? word.x : 0), a.y + (ov.follow ? word.y : 0) });
		m.rotate(degrees(a.rotation));
		m.scale({ a.scaleX, a.scaleY });
		FxDrawSprite(target, m, ov.sprite, 0, 0, 1, a.opacity * fxAlpha);
	}

	// Particles: sparks, shards, snow puffs, streaks
	for (const FxParticle& particle : fx.particles)
	{
		const FxEmitter& e = p.emitters[particle.emitter];
		if (e.front != front || particle.index > min(1.f, intensity)) continue;
		float u = (t - particle.birth) / particle.life;
		if (u < 0 || u >= 1) continue;
		float z = 1 - (1 - u) * (1 - u);
		float x = e.origin.x, y = e.origin.y, rotation = particle.rotation + particle.spin * u;
		if (e.pattern == PATTERN_BURST)
		{
			x += cosf(particle.angle) * particle.travel * z;
			y += sinf(particle.angle) * particle.travel * 0.58f * z + e.gravity * u * u;
		}
		else if (e.pattern == PATTERN_TRAIL)
		{
			x -= 0.22f + particle.travel * z;
			y += particle.offset * 0.65f + u * 0.045f;
			rotation = -7 + particle.offset * 20;
		}
		else if (e.pattern == PATTERN_ORBIT)
		{
			float a = particle.angle + u * 2.5f;
			float r = particle.travel * (0.68f + 0.32f * u);
			x += r * cosf(a);
			y += r * 0.62f * sinf(a);
		}
		else   // rise
		{
			x += particle.offset * 0.95f + sinf(u * 5 + particle.angle) * 0.045f;
			y -= particle.travel * z;
		}
		if (e.follow) { x += word.x; y += word.y; }
		float alpha = FxClamp(min(1.f, min(u * 10, (1 - u) * 3.5f)));
		bool puff = e.pattern == PATTERN_BURST && e.sprite == "snow_puff";
		float size = particle.size * (puff ? (0.65f + z * 0.70f) : (0.80f + 0.20f * sinf(u * 3.14159265f))) * min(1.3f, max(0.75f, intensity));
		FxDrawSprite(target, base, e.sprite, x, y, size, alpha * fxAlpha, rotation);
	}
}

static void FxDrawInstance(RenderTarget& target, const FxInstance& fx)
{
	const FxProfile& p = textFx.profiles[fx.profile];
	if (fx.elapsed < 0) return;
	float t = FxClamp(fx.elapsed / p.duration);
	FxPose s = FxWordPose(p, t);

	// The whole effect lives in "word width" units: 1 = the word's width on screen
	Transform base;
	base.translate(fx.position);
	base.rotate(degrees(fx.rotation));
	base.scale({ fx.width, fx.width });
	float fxAlpha = TEXT_FX_OPACITY * TEXT_FX_EFFECTS_OPACITY * min(1.f, TEXT_FX_INTENSITY);

	FxDrawLayer(target, base, fx, s, t, false, fxAlpha);

	// The word itself (or its two broken halves for CRACK / SNAP!)
	Transform w = base;
	w.translate({ s.x, s.y });
	w.rotate(degrees(s.rotation));
	w = w * FxSkew(s.skewX);
	w.scale({ s.scaleX, s.scaleY });
	float alpha = TEXT_FX_OPACITY * s.opacity;
	if (p.hasFragments && s.split > 0.001f && fx.variant.empty())
	{
		for (int j = 0; j < 2; j++)
		{
			float sign = (j == 0) ? -1.f : 1.f;
			Transform f = w;
			f.translate({ sign * s.split, s.split * (j == 0 ? 0.15f : 0.35f) });
			f.rotate(radians(sign * s.split * 1.35f));
			FxDrawSprite(target, f, p.fragments[j], 0, 0, 1, alpha);
		}
	}
	else
		FxDrawSprite(target, w, fx.variant.empty() ? p.id : fx.variant, 0, 0, 1, alpha);

	FxDrawLayer(target, base, fx, s, t, true, fxAlpha);
}

// Draws the words that live in the world (call with the camera view) or on the screen (default view)
static void DrawTextFx(RenderTarget& target, bool worldSpace)
{
	for (const FxInstance& fx : textFx.instances)
		if (fx.worldSpace == worldSpace)
			FxDrawInstance(target, fx);
}
