# ROBO-295: Map lighting is a baked light map with a modulate 2x blend, only over the map pieces

- Status: Accepted
- Date: 2026-12-01
- Affects: `game/src/MapLight.h`, `game/src/MapRender.cpp`, `game/src/CMaterial.*`, cvar `r_mapLighting`; implements [ROBO-289](ROBO-289-automatic-map-decoration-and-faked-lighting.md) decision 4; rv2-docs ROBO-294 (glow art), ROBO-295

## Context
- ADR ROBO-289 fakes light without shaders (ADR 0003): a baked light pass, additive glow sprites, particles. The concepts need both darker areas (Foundry, long Wasteland shadows) and brighter, tinted pools (lava, lamps).
- A plain multiply only darkens; an additive pass only brightens and washes out the dark.
- The old wall shadow is one hard quad per wall edge (`buildShadow`), the same in every look.

## Decision
- **One light map per wall layout**, 4 texels a cell, RGB, drawn over the floor and the walls with `glBlendFunc(GL_DST_COLOR, GL_SRC_COLOR)` (modulate 2x): a texel stores light / 2, so 0.5 leaves the art as drawn, lower darkens, higher brightens and tints. One extra textured pass for the floor and one for the walls.
- Baked from the wall heights (`MapLight.h`, tested in `tests/test_map_light.cpp`): ambient and tint per look, a sun shadow walked toward the sun over the wall heights, Wasteland's light shafts, and light pools from the glows, stopped by walls. Light is capped at 1.35 (readability, ROBO-289 decision 5).
- Glows and particle emitters are placed from the map piece seeds (ADR ROBO-292), so all clients agree and an edit moves only the lights next to it. Glow sprites are drawn additively every frame with a slow flicker (0.65 to 1); particles use the round B art when the pack has it, else the stock smoke and glow.
- **Glow sprites only with the glow art:** without the look's `glow_sprites` no glow sprite draws and no floor glow (or its pool) is placed; wall and top glows still bake their pools and emit. Rejected: a generated round placeholder blob, because with no lamp, vent or screen drawn it read as a floating spot with no source (owner playtest, 2026-12-01).
- **Only over the map pieces:** a pack without `floor_plate_0` (base pack, older packs, CI goldens) draws the old look, unlit. With lighting on, the sun shadow replaces the old wall shadow.
- `r_mapLighting` (Options "Map lighting", default on) switches all of it off at once, without a rebuild.

## Consequences
- Light is static except glow flicker and particles; moving lights wait for SDL_GPU.
- Scrap Deck's cut cables throw short spark bursts, an ember variant on the same texture.
- The look values (`LOOK_LIGHTS`) and particle settings are compiled in; they move to the pack with the rest of the look data.
- Wall sides get light along their height from the floor in front to their own top, so a lamp pool reaches the wall it stands at.
- Rejected: per-vertex colour lighting (too coarse for pools and shafts at one vertex per cell corner); separate multiply and additive passes (two passes for the same result); GLSL (ADR 0003).
