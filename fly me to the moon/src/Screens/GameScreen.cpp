#include "GameScreen.h"
#include "TitleScreen.h"
#include "CreditsScreen.h"
#include "../Core/Game.h"

namespace FlyMoon
{

static const char* LEVEL_NAMES[] = { "LEVEL 1 - CRASH SITE", "LEVEL 2 - GIANT MOUNTAINS", "LEVEL 3 - THE CHASE" };
static const char* PART_NAMES[] = { "THE POWER CRYSTAL", "THE GEAR", "THE TAIL FIN" };   // EShipPart order
static const float ENDING_DELAY = 3.5f;   // seconds on the "all parts" message before the credits


GameScreen::GameScreen(Game& InGame)
	: Screen(InGame), Level(InGame.GetSize()),
	  TheHud(InGame.GetUiFont(), InGame.GetTileAtlas(), InGame.GetSize()),
	  HowToPlay(InGame.GetUiFont(), InGame.GetTitleFont(), InGame.GetSize())
{
	SyncLevelName();

	if (!TheGame.HasSeenControls())
	{
		HowToPlay.Show();
		TheGame.MarkControlsSeen();
		bWasShowingControls = true;   // the goal hint appears once the panel closes (see Update)
	}
	else
		TheHud.ShowHint("FIND THE 3 LOST SHIP PARTS", 4.f);
}


void GameScreen::HandleEvent(const sf::Event& Event)
{
	// While "how to play" is open, any key or click closes it and nothing else reacts
	if (HowToPlay.IsVisible())
	{
		if (Event.is<sf::Event::KeyPressed>() || Event.is<sf::Event::MouseButtonPressed>())
			HowToPlay.Dismiss();
		return;
	}

	const auto* Key = Event.getIf<sf::Event::KeyPressed>();
	if (!Key)
		return;

	if (Key->code == sf::Keyboard::Key::Escape)
	{
		TheGame.ChangeScreen(std::make_unique<TitleScreen>(TheGame));
		return;
	}

	if (Level.HandleDebugKey(Key->code))   // the team's 1 / 2 / 3 level keys
	{
		EndingTimer = -1.f;
		SyncLevelName();
	}
}


void GameScreen::Update(float DeltaSeconds)
{
	HowToPlay.Update(DeltaSeconds);
	if (bWasShowingControls && !HowToPlay.IsVisible())   // panel just finished closing
	{
		bWasShowingControls = false;
		TheHud.ShowHint("FIND THE 3 LOST SHIP PARTS", 4.f);
	}

	// The world waits while the panel is open (movement reads the keyboard directly)
	if (!HowToPlay.IsVisible() && Level.Update(DeltaSeconds))
		OnLevelExitReached();

	if (EndingTimer > 0.f)
	{
		EndingTimer -= DeltaSeconds;
		if (EndingTimer <= 0.f)
			TheGame.ChangeScreen(std::make_unique<CreditsScreen>(TheGame));
	}

	TheHud.Update(TheGame.GetState(), DeltaSeconds);
}


void GameScreen::OnLevelExitReached()
{
	// For now the level's exit zone stands for its ship part (the team's levels have no part pickups yet).
	// When a real pickup exists, set CollectedParts there instead and keep this for the exit only.
	int Finished = Level.GetLevelNumber();
	if (Finished >= 1 && Finished <= 3)
	{
		TheGame.GetState().CollectedParts[Finished - 1] = true;
		TheHud.ShowHint(std::string("YOU FOUND ") + PART_NAMES[Finished - 1], 3.f);
	}

	if (Level.AdvanceToNextLevel())
		SyncLevelName();
	else
	{
		TheHud.ShowHint("ALL THREE PARTS!  TIME TO FLY HOME", ENDING_DELAY);
		EndingTimer = ENDING_DELAY;
	}
}


void GameScreen::SyncLevelName()
{
	int Number = Level.GetLevelNumber();
	if (Number >= 1 && Number <= 3)
		TheGame.GetState().LevelName = LEVEL_NAMES[Number - 1];
}


void GameScreen::Draw(sf::RenderTarget& Target)
{
	Level.Draw(Target);                        // world (camera view), then back to the screen view
	TheHud.Draw(Target, TheGame.GetState());   // HUD on top of the world
	HowToPlay.Draw(Target);                    // panel on top of everything (draws nothing when hidden)
}

}   // namespace FlyMoon
