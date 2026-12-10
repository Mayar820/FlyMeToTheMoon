# Text effects in this game

- **Words** (ROAAAR, RUN!, CRACK...) are drawn by the game with our own font **Ridgecut**
  (`assets/fonts/Ridgecut.otf`, editable SVGs + rebuild script in `tools/font/`) and a **material**
  (gradient, outline, drop shadow, shine) defined at the top of `src/Gameplay/TextFx.h`.
  The art team's word pictures from the pack are not used, so they are not included here.
- **Motion** (`data/animation_presets.json`) and the **effect sprites** (`sprites/fx/`: sparks, shards, rings, glows)
  come from the art team's Alpine text pack (see `README.md`). Edit the JSON and the game picks it up.
- `data/manifest.json` still lists the pack's word pictures; the game uses their `text` and replaces the picture
  with Ridgecut, and makes the CRACK / SNAP! halves from that.
