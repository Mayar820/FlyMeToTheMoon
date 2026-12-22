# Alpine Action — game text sprite kit

**Release 1.0 | Engine-independent RGBA PNG art + editable motion data + Canvas 2D reference renderer**

This is a working starting point for the approved icy lettering direction, not a font and not a collection of screenshots. Each word is a separate transparent image. Text transforms and particles are calculated at runtime. The background shown in the demo is a reconstruction from the supplied storyboard and is **preview-only**.

## Start here

1. Extract the entire ZIP; keep its folder structure.
2. Open `Animation_Lab.html` in a modern browser (a fully self-contained copy of the animation lab). Alternatively, open `demo/index.html` with the folder structure intact. No internet, installation or build step is required for the self-contained version.
3. Pick a word, press Replay, adjust width, opacity, playback speed, horizontal/vertical scale, rotation, skew and FX intensity. Drag the timeline to inspect a pose; click in the scene to move the anchor. Change artwork on ROAAAR and GOT IT! to compare variants.
4. Hand `sprites/`, `atlases/`, `data/` and `runtime/` to the game programmers. The preview and reference directory are not required in the game build.

## Contents

| Folder | Purpose |
|---|---|
| `sprites/words/` | 12 transparent wordmarks, one PNG per phrase |
| `sprites/variants/` | ROAAAR warm power variant and GOT IT! icy-blue variant; standard GOT IT! is gold |
| `sprites/fragments/` | CRACK and SNAP! left/right fracture textures with shared original canvas and center pivot |
| `sprites/fx/` | 11 reusable RGBA sprites: ice/gold spark, shard, snow puff, speed streak, ice/gold arc, shock ring, snowflake, ice/gold glow |
| `atlases/` | Two lossless texture atlases (words: 2048×2048, FX: 1024×1024), with JSON pixel rectangles and pivots |
| `data/manifest.json` | Sprite paths, native dimensions, atlas coordinates, labels and variant relationships |
| `data/animation_presets.json` | Editable normalized curves, layer overlays and emission settings for every word |
| `runtime/` | Dependency-free Canvas 2D reference implementation and generated configuration |
| `Animation_Lab.html` | Self-contained offline animation lab with embedded atlases |
| `demo/` | Editable animation lab and preview background |
| `reference/` | Master artwork, approved design reference and actual asset contact sheet |
| `tools/` | Config rebuild script for refreshing the JS demo after JSON edits |

## Word identifiers and motion direction

| ID | Word | Duration (s) | Suggested viewport width | Motion |
|---|---|---:|---:|---|
| roaaar | ROAAAR | 1.30 | 30% | Off-axis compression, punch, shiver, expanding impact ring, snow burst |
| run | RUN! | 0.92 | 25% | Enter left, settle with lean, hold, accelerate right |
| crack | CRACK | 1.05 | 28% | Sharp pop and tension, jagged split, ice burst, falling fragments |
| snap | SNAP! | 0.83 | 25% | Faster fracture with higher separation |
| brrr | BRRR | 1.30 | 23% | Small elastic squeeze, cold shiver, frost orbit, contraction |
| frozen | FROZEN! | 1.42 | 29% | Icy lock, hold, freeze orbit and brittle release |
| ouch | OUCH! | 0.88 | 24% | Upward recoil, independent squash/stretch, tiny impact sparks |
| got_it | GOT IT! | 1.45 | 26% | Warm reward pop, gold spiral sweep, gentle rise |
| click | CLICK | 0.56 | 17% | Compact mechanical confirmation, restrained sparkle |
| ka_chunk | KA-CHUNK | 1.03 | 28% | Heavy drop, contact compression and rebound |
| whoosh | WHOOSH | 1.12 | 27% | Spiral trajectory with directional streaks and curved sweep |
| vroom | VROOM | 0.97 | 28% | Engine-like vibration, lean, accelerating exit |

These values are defaults, not mandates. Position the effect near the source action, avoid covering the player, and preserve enough dwell time to read it. Scale down before adding larger effects. Use the dramatic overlays only for events that deserve them.

## Canvas 2D integration (tested reference)

Load these files in a page; the relative path below assumes the HTML is in the `demo/` directory. Adapt to your project's directory layout.

```html
<script src="../runtime/config.js"></script>
<script src="../runtime/alpine-text.js"></script>
```

```js
const textFX = new AlpineText.System(window.AlpineTextData, '../');
await textFX.load(); // loads both atlases; do once

// Place in screen/UI coordinates, or project the world position to screen first.
const effect = textFX.spawn('roaaar', {
  x: playerScreenX, y: playerScreenY - 45,
  width: viewportWidth * 0.28,  // nominal pixel width; scale curve is applied on top
  opacity: 0.95, textOpacity: 1, fxOpacity: 0.75,
  scale: 1, scaleX: 1.0, scaleY: 0.92,
  rotation: 0, skewX: 0, speed: 1.15,
  fxIntensity: 0.7, seed: 42,
  // variant: 'roaaar_power'
});

// During the game loop, dt is in seconds. Draw after the game scene.
textFX.update(dtSeconds);
textFX.draw(ctx);

// Mutable live options, no need to re-export textures:
effect.options.opacity = 0.6;
effect.options.scaleX = 1.1;
effect.options.fxIntensity = 0.3;
effect.options.x = playerScreenX;
// For preview/scrubbing use effect.seek(0.45) and textFX.drawInstance(ctx, effect).
```

`System.spawn()` returns a `TextInstance`. Change `options` on the instance while playing. `update(dt)` automatically removes finished instances. `draw(ctx)` does not clear the canvas. `clear()` removes all effects. `instance.seek(t)` accepts normalized time 0–1. `instance.advance(dt)` advances a standalone instance; `instance.finished` reports completion. `instance.setSeed(n)` rebuilds deterministic particle samples. `AlpineText.sample(keys,t,fallback)` and `AlpineText.getPose(instance,t)` expose the data sampler and evaluated pose. The standalone demo deliberately uses the latter instance-based time control for looping and scrubbing.

### Live controls

| Parameter | Unit / range | Meaning |
|---|---|---|
| x, y | pixels | Center anchor |
| width | pixels, positive | Nominal sprite width |
| scale | positive | Uniform global scale |
| scaleX / scaleY | positive | Independent horizontal/vertical scale applied to all layers |
| rotation / skewX | degrees | Base rotation and X shear (skew clamped to ±60°) |
| opacity | 0–1 | Entire effect opacity |
| textOpacity | 0–1 | Text layer opacity multiplier |
| fxOpacity | 0–1 | Effects layer opacity multiplier |
| fxIntensity | 0–2 | Particle count/brightness and size intensity; 0 disables FX |
| speed | >= 0 | Time multiplier (0 pauses) |
| variant | null or compatible ID | `roaaar_power` or `got_it_ice` |
| seed | number | Deterministic particle distribution; call `setSeed()` to change |

## Porting to Unity, Godot, Unreal or another engine

The package does **not** require a particular engine. Import the PNG files as sprites/textures, or use the atlases and the source rectangles. The JS runtime is the working reference, not a compiled Unity/Godot/Unreal integration.

- **Texture import:** RGBA, straight alpha, sRGB color, bilinear filtering. Use lossless or high-quality RGBA compression; avoid alpha-destroying compression. For UI, avoid unnecessary mipmaps; for world-space text, use sufficient atlas padding and test mipmapping. Atlas frame origins are top-left, so flip Y when an engine uses bottom-left texture coordinates. Pivots are centered. Transparent padding is retained. Do not reinterpret straight alpha as premultiplied unless your pipeline explicitly converts it.
- **Rendering:** instantiate a parent at the action anchor, set base width and global opacity/scale; attach a back FX layer, text child, and front FX layer. Apply the sampled text pose to the text child. Place each FX sprite in its specified layer. Use a UI overlay or camera-facing world sprite as appropriate.
- **Unity:** import individual PNGs as `Sprite (2D and UI)`, center pivot, or slice atlas from JSON rectangles; use RectTransform, SpriteRenderer or custom mesh for shear. Drive transforms via an Update/animation system; use a particle system or pooled sprite quads. For splitting, use two children with the same pivot/canvas and animate separation.
- **Godot:** use Sprite2D/TextureRect or AtlasTexture regions, Node2D scale/rotation/skew, AnimationPlayer/Tween or custom curve sampler; pool FX nodes. Convert degrees to radians when required.
- **Unreal:** use UMG images or Paper2D sprites with independent render transforms and Niagara/pooled quads for effects.
- **Performance:** load atlases once, batch by texture/material where possible, pool instances and particle quads. Choose screen-space or world-space size consistently. Prefer reduced effects when several events overlap; provide a low-motion option.

### JSON motion data contract

`data/animation_presets.json` uses normalized animation time `t = clamp(elapsedSeconds * speed / duration, 0, 1)` (if elapsed already includes speed, do not multiply twice). Every track uses `[t, value, easingIntoThisKey]` tuples. Interpolate the previous value to the current value using the **destination** key's easing. Clamp before first/after last key. Supported easing functions and their formulas are in `runtime/alpine-text.js`. Defaults: `x,y,rotation,skewX,jitter,split=0`; `scaleX,scaleY,opacity=1`. `x`, `y`, `jitter`, `split` and spiral radius are in nominal word-width units. Angles are degrees. Use y-down screen coordinates, center pivot. The transform order follows the runtime: global anchor/rotate/scale/skew; local position/rotate/skew/scale. Jitter is smooth deterministic multi-frequency oscillation, not frame-dependent random shake. For a profile with `spiral`, add `radius*cos(angle)` to x and `0.65*radius*sin(angle)` to y.

`overlays` describe separately rendered sprite tracks, `layer` (`back` or `front`) and `follow` (follow the text pose position, not its local rotation). `emitters` describe seeded particle births (`start`, `spread`, `life`, normalized), `count`, `pattern` (`burst`, `trail`, `orbit`, `rise`), `size` and `travel` (word-width units), optional `gravity`, `origin`, `layer`, and `follow`. The reference source defines size, alpha and movement equations. Keeping simulation time-based means changing playback speed does not affect the shape of the motion. For a game-native particle implementation these values are editable starting points, not a required API.

For CRACK/SNAP!, before `split > 0.001` render the intact word. Afterwards use both full-canvas fragment PNGs, offset left/right by `±split*width`, rotate them in opposite directions, and drop them with the y curve. Fragment textures are not independently cropped; their original shared pivot is intentional. The fracture is a two-part word, not a per-letter shatter. Smaller flying pieces are the separate ice shard sprite.

After editing either JSON file, run `node tools/rebuild-config.mjs` from the kit root (Node is only required for rebuilding the embedded config, not for opening the demo). Or load both JSON files directly from your own engine. The self-contained HTML is a frozen snapshot; after editing the data, use `demo/index.html` to preview the new settings.

## Art, resolution and limitations

- These are generated raster wordmarks, not a TTF/OTF, vector source, or fully editable individual glyphs. The approved snowy visual direction is preserved; the wordmarks were generated as a separate coherent master, rather than enlarged from tiny frames of the design reference.
- Word PNGs have a native width of 408–510 px including padding and are intended for compact on-screen cues; they are not native 4K assets. At a 1080p viewport, use modest cue widths, or regenerate higher-resolution art for large/4K display rather than relying on upscaling. Inspect in the actual game at target device sizes.
- Snow caps, bevels and color fills are baked into the lettering. Independent runtime overlays, colors variants, opacity, transform and particle controls are supplied. The 12 fixed phrases cannot be freely retyped without more artwork. Individual letters are not layered; the fracture words have two authored pieces.
- The sprite effects are standalone assets and the motion is parametric; no pre-rendered 12-frame animations are required. The animation lab uses the supplied art and curves, and is not a capture of the final game engine. No production-engine import, game-specific event wiring, shader, or performance validation has been performed.

## Verification

All 29 PNGs were checked for actual alpha transparency, correct dimensions, and exact pixel matches to their atlas rectangles. All 12 presets were checked for valid references and ordered keyframes; the self-contained lab was exercised in Chromium using its actual HTML content. Each preset rendered nonempty canvas pixels at its mid-animation pose, timeline scrubbing worked, and setting overall opacity to zero cleared all drawn pixels. The test environment blocked direct local-file navigation, so the folder-based demo’s file-URL launch was not independently verified; the embedded lab is the recommended preview.
