// Entry point. Everything else lives in src/ (see src/Core/Game.h to understand the flow).
//
// Team note: the level loop that used to be here (camera, fixed timestep, level exit, keys 1/2/3/H) now runs
// in src/Gameplay/LevelSession.cpp, shown by src/Screens/GameScreen.cpp. Environment.cpp and Movement.cpp work as before.
// New gameplay goes in your own files (or LevelSession / GameScreen), so this file stays small and nobody conflicts on it.
//
// Optional debug use:  "fly me to the moon.exe" --screenshot <title|credits|controls|game|hud> <output.png>

#include "src/Core/Game.h"
#include <string>

int main(int argc, char** argv)
{
	FlyMoon::Game TheGame;   // all our code lives in namespace FlyMoon, so it never clashes with names in the team's files

	if (argc == 4 && std::string(argv[1]) == "--screenshot")
		return TheGame.SaveScreenshot(argv[2], argv[3]) ? 0 : 1;

	TheGame.Run();
	return 0;
}
