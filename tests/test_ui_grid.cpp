// ROBO-305: the interface grid is 600 high and as wide as the viewport's aspect; 800 wide layouts anchor left, centre
// or right, and window pixels map back to the same grid units.
#include "UiGrid.h"

#include <cmath>
#include <cstdio>

static bool near(float a, float b)
{
	return std::fabs(a - b) < 0.5f;
}

int main()
{
	int failures = 0;
	auto check = [&](bool ok, const char* what)
	{ if (!ok) std::printf("FAIL %s\n", what), ++failures; };

	check(near(ui::gridWidth(800, 600), 800), "4:3 is 800 wide");
	check(near(ui::gridWidth(1920, 1080), 1066.7f), "16:9 is 1067 wide");
	check(near(ui::gridWidth(1280, 720), 1066.7f), "720p is the same grid as 1080p");
	check(near(ui::gridWidth(1920, 1200), 960), "16:10 is 960 wide");
	check(near(ui::gridWidth(3440, 1440), 1433.3f), "21:9 is 1433 wide");
	check(near(ui::gridWidth(1280, 1024), 800), "narrower than 4:3 keeps 800");
	check(near(ui::gridWidth(0, 0), 800), "empty window keeps 800");

	const float w = ui::gridWidth(1920, 1080);
	check(near(ui::anchorShift(ui::ANCHOR_LEFT, w), 0), "left anchor");
	check(near(ui::anchorShift(ui::ANCHOR_CENTRE, w), 133.3f), "centre anchor");
	check(near(ui::anchorShift(ui::ANCHOR_RIGHT, w), 266.7f), "right anchor");

	const view::Rect full = view::rect(1920, 1080, 1);
	check(near(ui::toGridX(1920, full), w) && near(ui::toGridY(1080, full), 600), "window corner is the grid corner");
	check(near(ui::toGridX(960, full), w / 2), "window centre is the grid centre");
	// a unit is square: 100 pixels across and down are the same number of units
	check(near(ui::toGridX(100, full), ui::toGridY(100, full)), "units are square");

	const view::Rect bars = view::rect(1920, 1080, 2);
	check(near(ui::gridWidth(bars.w, bars.h), 800), "bars viewport is the 800 grid");
	check(near(ui::toGridX(bars.x, bars), 0), "bars: x is counted from the viewport");

	if (failures == 0)
		std::printf("ok\n");
	return failures ? 1 : 0;
}
