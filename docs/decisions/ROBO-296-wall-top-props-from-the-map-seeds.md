# ROBO-296: Wall-top props are flat sprites placed from the map seeds, runs along straight walls

- Status: Accepted
- Date: 2026-12-01
- Affects: `game/src/MapProps.h`, `game/src/MapRender.cpp`, cvar `r_mapProps`; implements [ROBO-289](ROBO-289-automatic-map-decoration-and-faked-lighting.md) (wall-top props); rv2-docs ROBO-294 (prop art, `wall_props` in art pack 14), ROBO-296

## Context
- The concepts show pipes, cables, vents and scrap on wall tops. Round B (ROBO-294) delivers a 4 x 4 `wall_props` atlas per look: cells 0 and 1 a pipe and a cable run that tile left to right, 2 and 3 their end caps, 4-15 loose props, each with a soft shadow toward the lower right.
- Props must stay visual only: never block shots or movement, never hide a player or a flag.

## Decision
- **Flat quads on the wall tops**, alpha blended with alpha test, a hair above the top and the pillar heads (0.005 over their 0.004) and below the light pass (0.006), so the map lighting lights them like the top under them. No collision, no game state: wall tops are where no player, flag or shot ever is, and every prop quad stays inside its wall cell.
- **Placed from the map piece seeds** (`decor::contentSeed`, salts 50-59; ADR ROBO-292): every client places the same props. Editing a cell moves the loose props near it and the runs on the wall it belongs to (a run is picked per straight wall segment, so splitting or growing the segment re-picks it).
- **Runs first:** on a straight wall of one height at least 3 cells long, a share of runs per look carries a pipe or cable run of 3-6 cells, with an end cap at each end (the start cap mirrored). Runs along y turn a quarter. **Then loose props** on a share of the free wall tops, at 0.8 of a cell, never turned or mirrored, so their shadow keeps its direction. Rates per look in `LOOK_PROPS` give about 10-15 % of wall tops on a typical map.
- **End caps fitted to the run from the art:** the art does not promise that a cap's pipe or cables enter at the run's height and thickness (pack 14's caps sit higher and thinner, owner playtest). At load the game measures both at the cell's left edge (`fitRuns`), moves and stretches each cap across the run to meet it, and centres the run with its caps across the cell so it stays on the wall top. Art it can't measure is drawn as it is.
- **Only over the map pieces and only with the art:** a pack without `floor_plate_0` or without the look's `wall_props` places none.
- `r_mapProps` (Options "Map props", default on) hides them without a rebuild.

## Consequences
- Rates and run lengths are compiled in, like the lighting values (ADR ROBO-295): tuning means a code change.
- Props do not cast shadows on the floor; the baked sun shadow of the wall already covers the drop.
- Rejected: props as 3D models (no art, more draw calls); props on the floor (they would hide players and pickups); rotating loose props (their baked shadow would point the wrong way).
