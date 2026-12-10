tiles_atlas.png: the art team's first 64 px tile atlas ("Frozen World"), used for now as a PLACEHOLDER.

Layout: 8 columns x 10 rows of 64x64 cells, zero-based IDs 0-79, no margin, no spacing.
  e.g. 1-4 snow ground top, 5 rock fill, 24 gear, 25 power crystal, 26 tail fin, 28 snow pine,
       30 lantern, 72 young pine, 78 crashed ship, 79 repaired ship (full list in the team's tile museum).

Used by: src/UI/Hud.cpp (part icons) and src/Screens/GameScreen.cpp (preview scene).
Artists: replace this file with the final art at the same path and cell layout, and the game picks it up.
If the layout changes, update the tile IDs at the top of those two .cpp files.
