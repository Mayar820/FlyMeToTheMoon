Frostmoon.otf: the game's own font, used for titles, menus, HUD and credits.
Traced from the team's specimen sheet (tools/font/specimen.webp) by tools/font/trace_specimen.py.
Storybook capitals with swashes and star counters (O, Q, 0, A, M), real lowercase, digits and basic punctuation:
  ! ? . , ; : - ' / and space. Other characters show as an empty box, so add them to the specimen first.

To change a letter: edit tools/font/specimen.webp (same rows and order), then run the script; it rewrites Frostmoon.otf.
Loaded in src/Core/Game.cpp (UI_FONT_PATH, TITLE_FONT_PATH).
Do NOT commit fonts copied from C:\Windows\Fonts (they are licensed to that PC only).
