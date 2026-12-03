// The interface grid (ROBO-305): menus, in-match menu and HUD are laid out on a grid 600 units high whose width follows
// the viewport (800 at 4:3, 1067 at 16:9, 1400 at 21:9), so nothing is stretched. Layouts written for the old 800 wide
// grid anchor left, centre or right; the math is plain C++ so tests/test_ui_grid.cpp drives it without a window.
#pragma once

#include "ViewGeometry.h"

namespace ui
{
	const float GRID_H = 600;
	const float LEGACY_W = 800; // the width every layout before ROBO-305 assumed

	enum Anchor
	{
		ANCHOR_LEFT,
		ANCHOR_CENTRE,
		ANCHOR_RIGHT
	};

	// Grid width of a viewport; never under the legacy 800, so a 4:3 layout always fits
	inline float gridWidth(int vw, int vh)
	{
		if (vw <= 0 || vh <= 0)
			return LEGACY_W;
		const float w = GRID_H * static_cast<float>(vw) / static_cast<float>(vh);
		return w > LEGACY_W ? w : LEGACY_W;
	}

	// Where an 800 wide layout starts on a grid gridW wide
	inline float anchorShift(Anchor a, float gridW)
	{
		if (a == ANCHOR_LEFT)
			return 0;
		if (a == ANCHOR_RIGHT)
			return gridW - LEGACY_W;
		return (gridW - LEGACY_W) / 2;
	}

	// Window pixels (origin top-left) to grid units, for a viewport v; x left of the viewport gives negative units
	inline float toGridX(int px, const view::Rect& v)
	{
		return v.w > 0 ? (px - v.x) * gridWidth(v.w, v.h) / v.w : 0;
	}
	inline float toGridY(int py, const view::Rect& v)
	{
		return v.h > 0 ? py * GRID_H / v.h : 0;
	}

	// This frame's grid (client only, UiGrid.cpp)
	float gridWidth();
	float shift(Anchor a);
	float pixel(); // grid units per window pixel: a 1 pixel line is pixel() units wide

	// Cursor in grid units (no anchor shift)
	int cursorX();
	int cursorY();

	// dkglPushOrtho over the grid, translated so an 800 wide layout sits at the anchor
	void pushOrtho(Anchor a);
	void popOrtho();

	// glScissor for a rectangle in grid units (no anchor shift)
	void scissor(float x, float y, float w, float h);
}
