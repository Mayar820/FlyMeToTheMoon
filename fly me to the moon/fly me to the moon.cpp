// Entry point. The game itself starts in RunGame (src/Core/Game.cpp).
//
// Team note: the level loop that used to be here (camera, fixed timestep, level exit, keys) now runs
// in src/Screens/GameScreen.cpp. Environment.cpp and Movement.cpp work as before.
// Please put new gameplay in your own files (or GameScreen.cpp), so this file stays small and nobody conflicts on it.

#include "src/Core/Game.h"


int main()
{
	return RunGame();
}
