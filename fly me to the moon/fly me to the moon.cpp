// Entry point. The game itself starts in RunGame (src/Core/Game.cpp).
//
// Team note: the level loop that used to be here (camera, fixed timestep, level exit, keys 1/2/3/H) now runs
// in src/Screens/GameScreen.cpp. Environment.cpp and Movement.cpp work as before.
// Please put new gameplay in your own files (or GameScreen.cpp), so this file stays small and nobody conflicts on it.
//
// Debug use:  "fly me to the moon.exe" --screenshot <title|credits|controls|game|hud> <output.png>

#include "src/Core/Game.h"


int main(int argc, char** argv)
{
	return RunGame(argc, argv);
}
