// The interface grid of this frame's viewport (ROBO-305, UiGrid.h)
#ifndef CONSOLE

#	include "UiGrid.h"
#	include "Zeven.h"

namespace ui
{
	float gridWidth()
	{
		const view::Rect v = view::current();
		return gridWidth(v.w, v.h);
	}

	float shift(Anchor a)
	{
		return anchorShift(a, gridWidth());
	}

	float pixel()
	{
		const view::Rect v = view::current();
		return v.h > 0 ? GRID_H / (float)v.h : 1;
	}

	int cursorX()
	{
		return static_cast<int>(toGridX(dkwGetCursorPos_main()[0], view::current()));
	}

	int cursorY()
	{
		return static_cast<int>(toGridY(dkwGetCursorPos_main()[1], view::current()));
	}

	void pushOrtho(Anchor a)
	{
		dkglPushOrtho(gridWidth(), GRID_H);
		glTranslatef(shift(a), 0, 0);
	}

	void popOrtho()
	{
		dkglPopOrtho();
	}

	void scissor(float x, float y, float w, float h)
	{
		const view::Rect v = view::current();
		const float s = (float)v.h / GRID_H;
		glScissor((GLint)((float)v.x + x * s), (GLint)((float)v.h - (y + h) * s), (GLsizei)(w * s + 1), (GLsizei)(h * s + 1));
	}
}

#endif
