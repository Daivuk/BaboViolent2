// ROBO-304: the menu key is never a mouse button, at load and in the Options key box (game/src/MenuKey.h).
#include "MenuKey.h"

#include <cstdio>

int main()
{
	int failures = 0;
	auto check = [&](bool ok, const char* what)
	{ if (!ok) std::printf("FAIL %s\n", what), ++failures; };

	check(bv2::menuKeyOrEscape(DKI_MOUSE_BUTTON1) == DIK_ESCAPE, "Mouse1 as menu key loads as Esc");
	check(bv2::menuKeyOrEscape(DKI_MOUSE_BUTTON8) == DIK_ESCAPE, "Mouse8 as menu key loads as Esc");
	check(bv2::menuKeyOrEscape(DIK_ESCAPE) == DIK_ESCAPE, "Esc stays Esc");
	check(bv2::menuKeyOrEscape(DIK_F10) == DIK_F10, "a keyboard key stays");
	check(bv2::menuKeyAfterBind(DKI_MOUSE_BUTTON1, DIK_ESCAPE) == DIK_ESCAPE, "binding a click keeps the previous menu key");
	check(bv2::menuKeyAfterBind(DIK_F10, DIK_ESCAPE) == DIK_F10, "binding a keyboard key takes it");
	check(!bv2::isMouseButton(DKI_JOY_BUTTON1), "a gamepad button is not a mouse button");

	if (failures == 0)
		std::printf("menu_key: all passed\n");
	return failures ? 1 : 0;
}
