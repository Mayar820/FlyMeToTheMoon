#include "LevelSession.h"
#include "../../Environment.h"   // the team's level data + drawing
#include "../../Movement.h"      // the team's player movement
#include <algorithm>

namespace FlyMoon
{

// The team's levels are built for a world 600 units tall (ground around y = 500).
// The camera always shows the full 600 height and as much width as the window's shape allows.
static const float WORLD_VIEW_HEIGHT = 600.f;
static const float FIXED_STEP = 1.f / 120.f;   // same fixed timestep the team used in main()
static const float MAX_FRAME = 0.05f;          // avoids a huge catch-up after a pause or a window drag

struct LevelSession::Impl
{
	LevelEnvironment Env;
	EnvironmentTextures Textures;
	Player ThePlayer;
	sf::View Camera;
	float Accumulator = 0.f;
	bool bShowHitboxes = false;

	void StartLevel(int LevelNumber)
	{
		LoadLevel(Env, LevelNumber);
		InitPlayer(ThePlayer, Env.spawnPoint);
		Accumulator = 0.f;
	}

	void FollowPlayer()
	{
		float HalfWidth = Camera.getSize().x / 2.f;
		float CameraX = std::max(HalfWidth, ThePlayer.shape.getPosition().x + 100.f);
		Camera.setCenter({ CameraX, WORLD_VIEW_HEIGHT / 2.f });
	}
};


LevelSession::LevelSession(sf::Vector2f ScreenSize)
	: Data(std::make_unique<Impl>())
{
	float ViewWidth = WORLD_VIEW_HEIGHT * ScreenSize.x / ScreenSize.y;
	Data->Camera = sf::View(sf::FloatRect({ 0.f, 0.f }, { ViewWidth, WORLD_VIEW_HEIGHT }));
	LoadEnvironmentTextures(Data->Textures);   // falls back to colored boxes if a PNG is missing
	Data->StartLevel(1);
	Data->FollowPlayer();
}


LevelSession::~LevelSession() = default;


bool LevelSession::HandleDebugKey(sf::Keyboard::Key Key)
{
	using K = sf::Keyboard::Key;
	if (Key == K::Num1) { Data->StartLevel(1); return true; }
	if (Key == K::Num2) { Data->StartLevel(2); return true; }
	if (Key == K::Num3) { Data->StartLevel(3); return true; }
	if (Key == K::H) Data->bShowHitboxes = !Data->bShowHitboxes;
	return false;
}


bool LevelSession::Update(float DeltaSeconds)
{
	Data->Accumulator += std::min(DeltaSeconds, MAX_FRAME);
	while (Data->Accumulator >= FIXED_STEP)
	{
		UpdateEnvironment(Data->Env, FIXED_STEP);
		UpdatePlayer(Data->ThePlayer, Data->Env, FIXED_STEP);
		Data->Accumulator -= FIXED_STEP;
	}
	Data->FollowPlayer();

	return !Data->Env.gameCompleted && IsAtLevelExit(Data->Env, Data->ThePlayer.shape.getGlobalBounds());
}


bool LevelSession::AdvanceToNextLevel()
{
	if (!::AdvanceToNextLevel(Data->Env))   // the team's function (sets gameCompleted after level 3)
		return false;
	InitPlayer(Data->ThePlayer, Data->Env.spawnPoint);
	Data->FollowPlayer();
	return true;
}


void LevelSession::Draw(sf::RenderTarget& Target) const
{
	Target.clear(Data->Env.skyColor);
	DrawEnvironment(Target, Data->Camera, Data->Env, Data->Textures, Data->bShowHitboxes);   // leaves the camera view set
	Target.draw(Data->ThePlayer.shape);
	Target.setView(Target.getDefaultView());   // HUD and menus draw in screen pixels
}


int LevelSession::GetLevelNumber() const
{
	return Data->Env.levelNumber;
}

}   // namespace FlyMoon
