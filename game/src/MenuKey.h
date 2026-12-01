// ROBO-304: the menu key is never a mouse button. Bound to one, every click toggles the menu and the game can't
// shoot (the shoot key is Mouse1 by default), and clicking the menu key box in Options then elsewhere did exactly that.
#ifndef MENUKEY_H
#define MENUKEY_H

#include "dikeys.h"
#include "dki.h"

namespace bv2
{
	inline bool isMouseButton(int key)
	{
		return key >= DKI_MOUSE_BUTTON1 && key <= DKI_MOUSE_BUTTON8;
	}

	// A saved menu key that is a mouse button loads as Esc.
	inline int menuKeyOrEscape(int key)
	{
		return isMouseButton(key) ? DIK_ESCAPE : key;
	}

	// The Options menu key box: a mouse button keeps the previous key.
	inline int menuKeyAfterBind(int bound, int previous)
	{
		return isMouseButton(bound) ? previous : bound;
	}
}

#endif
