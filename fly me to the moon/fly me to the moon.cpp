// Entry point. Everything else lives in src/ (see src/Core/Game.h to understand the flow).
//
// Optional debug use:  "fly me to the moon.exe" --screenshot <title|credits|controls|game|hud> <output.png>

#include "src/Core/Game.h"
#include <string>

int main(int argc, char** argv)
{
	Game TheGame;

	if (argc == 4 && std::string(argv[1]) == "--screenshot")
		return TheGame.SaveScreenshot(argv[2], argv[3]) ? 0 : 1;

	TheGame.Run();
	return 0;
}
