# ROBO-292: Map pieces are seeded by the cells around them, not the whole map

- Status: Accepted
- Date: 2026-12-01
- Affects: `game/src/MapDecor.h`, `game/src/MapRender.cpp`; refines [ROBO-289](ROBO-289-automatic-map-decoration-and-faked-lighting.md) decision 1; rv2-docs ROBO-292, ROBO-293

## Context
- ADR ROBO-289 and ROBO-292/293 pick every piece "from a hash of the map content plus the cell position", and ROBO-293 asks that editing one cell only changes the pieces next to it.
- A hash of the whole cell data changes with every edit, so every plate, decal and wall piece on the map would reshuffle in the editor.
- The approved mock maps (rv2-docs map-art-round-a `tools/export_map_a.py`) hashed the whole cell data; they were a one-off picture, not a contract for the seed.

## Decision
- The content hashed is local: FNV-1a of the heights of the cell and its 8 neighbours (`contentSeed`), mixed with the cell position and a salt per kind of pick. Every pick reads only that 3 x 3 block.
- Pillars sit on a fixed lattice, every 4th cell along a straight run, so a run keeps its pillars when it grows.

## Consequences
- The same map looks the same under any name and on every client; editing a cell changes only the 3 x 3 around it (`tests/test_map_decor.cpp`).
- Large open floor areas vary by position only; that is enough with six plates, four rotations and loose decals.
- Rejected: a hash of the whole cell data (every edit reshuffles the map); a seed from the map name (saving under another name reshuffles the map).
