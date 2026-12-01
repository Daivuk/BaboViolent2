// ROBO-303: a press released before the next game step still reads as down once (engine/zeven/src/dkwi_latch.h).
#include "dkwi_latch.h"

#include <cstdio>

int main()
{
	int failures = 0;
	auto check = [&](bool ok, const char* what)
	{ if (!ok) std::printf("FAIL %s\n", what), ++failures; };

	unsigned char level[1] = {0};
	unsigned char pressed[1] = {0};
	unsigned char out[1] = {0};
	auto event = [&](bool down)
	{
		level[0] = down ? 0x80 : 0;
		dkwLatchPresses(level, pressed, 1);
	};
	auto read = [&]()
	{
		dkwReadLatched(level, pressed, out, 1);
		return out[0];
	};

	check(read() == 0, "nothing pressed reads up");

	event(true);
	event(false); // a tap: press and release before one read
	check(read() == 0x80, "a tap reads down once");
	check(read() == 0, "then up on the next read");

	event(true);
	check(read() == 0x80, "held reads down");
	check(read() == 0x80, "held keeps reading down");
	event(false);
	check(read() == 0, "released reads up");

	if (failures == 0)
		std::printf("input_latch: all passed\n");
	return failures ? 1 : 0;
}
