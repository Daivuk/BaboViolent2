# ROBO-305: The interface grid is 600 units high and as wide as the screen's aspect

- Status: Accepted
- Date: 2026-12-03
- Affects: `game/src/UiGrid.h`, `CControl::anchor`, every 800x600 ortho in menus, in-match menu, HUD and editor overlays; `engine/zeven/src/dkf_ttf.cpp`, `CFont.cpp`; base of ROBO-262 (HUD) and ROBO-263 (menus)

## Context
- Menus, in-match menu and HUD were laid out on an 800x600 grid stretched over the window: 33% too wide at 16:9, 60% at 21:9. Only "Widescreen (Bars)" kept the proportions, by drawing the whole game 4:3.
- Owner choice (2026-12-03, option C of the design critique v2): the grid stays 600 high, its width follows the viewport, elements anchor left, centre or right. Rejected: keeping the stretch, a pillarboxed 4:3 UI, a 1080 high grid (C2, only if C proves too coarse), an HTML UI library.

## Decision
- **Grid:** 600 units high, `600 x viewport aspect` wide, never under 800 (`ui::gridWidth`). One unit is square; 1 unit = 1.8 px at 1080p. Mouse positions map through the same viewport (`ui::cursorX/Y`), so clicks land on what is drawn.
- **Anchors:** a layout written for the 800 grid sits at `ui::anchorShift`: 0 (left), `(W-800)/2` (centre), `W-800` (right). Top-level `CControl`s carry `anchor` (default centre) in `pos`, so their children, hit tests and scissors follow; immediate-mode drawing pushes `ui::pushOrtho(anchor)`. The HUD's health, heat and counters anchor right, the rest of the old HUD centre; the editor's cell readout right, its minimap left.
- **1 pixel lines:** `ui::pixel()` is the grid width of one window pixel.
- **Text:** the TTF atlas has 8 texels between glyph cells and trilinear mip filtering with a -0.5 LOD bias, so 14-24 px text blends mip levels instead of snapping to a soft one, with no bleed down to quarter size.
- **Widescreen (Bars)** leaves the Options list (shown as Stretch); `r_widescreen 2` still works, and its 4:3 viewport is simply an 800 grid.

## Consequences
- Existing pages keep their layout and lose only the stretch; at 16:9 they sit centred with the sides free, which ROBO-262 and ROBO-263 fill.
- Text still drawn in window pixels (chat, events, scores, tooltips) is unchanged until ROBO-262 moves it onto the grid.
