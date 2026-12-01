// ROBO-292, ROBO-293: map piece picks (game/src/MapDecor.h): neighbour patterns, determinism, and editing one cell
// changes only the picks next to it
#include "MapDecor.h"

#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <cstring>

using namespace bv2::decor;

static int g_fail = 0;

static void check(bool ok, const char* what)
{
	if (!ok)
	{
		std::printf("FAIL: %s\n", what);
		g_fail = 1;
	}
}

// Rows top (highest y) first: '.' floor, '1'-'5' wall height
static Grid grid(const char* const* rows, int h)
{
	Grid g;
	g.h = h;
	g.w = (int)std::strlen(rows[0]);
	g.heights.resize((size_t)g.w * g.h);
	for (int y = 0; y < h; ++y)
		for (int x = 0; x < g.w; ++x)
		{
			const char c = rows[h - 1 - y][x];
			g.heights[(size_t)y * g.w + x] = c == '.' ? 0 : c - '0';
		}
	return g;
}

int main()
{
	// rotation: a quarter turn counter-clockwise moves the art's bottom edge to the right
	float u = 0.5f, v = 0.0f;
	rotateUV(u, v, 1);
	check(u == 0.0f && v == 0.5f, "a quarter turn samples the bottom of the art at the cell's right edge");
	u = 0.25f, v = 0.75f;
	rotateUV(u, v, 4);
	check(u == 0.25f && v == 0.75f, "four quarter turns are none");

	check(cellHash(1, 2, 3, 4) == cellHash(1, 2, 3, 4) && cellHash(1, 2, 3, 4) != cellHash(1, 3, 2, 4), "cell hash");

	// a straight run, a single block, an L and a step down
	const char* rows[] = {
		"..........",
		".111111...",
		"..........",
		".3....2...",
		"......22..",
		".......21.",
		"..........",
	};
	const Grid g = grid(rows, 7);

	// run along y = 5 from x = 1 to 6: rims south and north, ends are corners (mirrored on the left), single block an end
	const WallPick mid = pickWall(g, 3, 5);
	check(mid.quarters[0].piece == TOP_EDGE && mid.quarters[0].rot == 0 && mid.quarters[2].piece == TOP_EDGE &&
			  mid.quarters[2].rot == 2,
		  "a run's top has the rim toward both drops");
	check(mid.faces[0].visible && mid.faces[2].visible && !mid.faces[1].visible && !mid.faces[3].visible,
		  "a run shows its south and north faces only");
	const WallPick left = pickWall(g, 1, 5), right = pickWall(g, 6, 5);
	check(left.quarters[0].piece == TOP_CORNER_OUT && left.quarters[0].rot == 0 && left.quarters[3].piece == TOP_CORNER_OUT,
		  "the run's left end has outer corners on the left");
	check(left.faces[0].piece == SIDE_CORNER && left.faces[0].mirror, "south face at the left end: corner guard on the left");
	check(right.faces[0].piece == SIDE_CORNER && !right.faces[0].mirror, "south face at the right end: guard on the right");
	check(left.faces[3].piece == SIDE_END, "the run's west face is one cell wide: an end");
	const WallPick single = pickWall(g, 1, 3);
	for (int f = 0; f < 4; ++f)
		check(single.faces[f].visible && single.faces[f].piece == SIDE_END && single.faces[f].z0 == 0,
			  "a single block shows four end faces from the floor");
	for (int q = 0; q < 4; ++q)
		check(single.quarters[q].piece == TOP_CORNER_OUT && single.quarters[q].rot == q, "a single block's top is four corners");

	// L at (6,3) (6,2) (7,2) (7,1) height 2 and (8,1) height 1: inner corner and a face from the lower wall up
	const WallPick inner = pickWall(g, 6, 2);
	check(inner.quarters[2].piece == TOP_CORNER_IN && inner.quarters[2].rot == 2, "concave corner gets the inner corner");
	const WallPick step = pickWall(g, 7, 1);
	check(step.faces[1].visible && step.faces[1].z0 == 1, "a face toward a lower wall starts at that wall's top");
	check(step.quarters[1].piece == TOP_EDGE || step.quarters[1].piece == TOP_CORNER_OUT, "a lower neighbour is a drop");

	// floor: grime toward each wall side, the inner corner where two meet, AO darkest at the wall
	bool grimeSouth = false;
	for (int x = 1; x <= 6 && !grimeSouth; ++x)
	{
		const FloorPick f = pickFloor(g, x, 6, 6);
		for (const Decal& d : f.decals)
			grimeSouth = grimeSouth || (d.cell == FLOOR_DECAL_GRIME && d.rot == 0);
	}
	check(grimeSouth, "floor north of a run has grime toward the run");
	check(std::fabs(floorAO(g, 3, 6, 0.5f, 0.0f) - 0.58f) < 1e-4f && floorAO(g, 3, 6, 0.5f, 0.5f) == 1.0f,
		  "contact shadow: 0.58 at the wall, none half a cell away");
	check(pickFloor(g, 4, 2, 1).plate == 0, "one plate: always the base plate");

	// determinism and locality on a larger random map
	Grid big;
	big.w = 40, big.h = 30;
	big.heights.resize((size_t)big.w * big.h);
	for (int i = 0; i < big.w * big.h; ++i)
		big.heights[i] = mix((uint32_t)i * 7919u) % 4 == 0 ? (int)(mix((uint32_t)i) % 5) + 1 : 0;
	Grid edited = big;
	const int ex = 17, ey = 11;
	edited.heights[(size_t)ey * big.w + ex] = big.heights[(size_t)ey * big.w + ex] ? 0 : 3;
	int base0 = 0, floors = 0;
	for (int y = 0; y < big.h; ++y)
		for (int x = 0; x < big.w; ++x)
		{
			const bool nearEdit = std::abs(x - ex) <= 1 && std::abs(y - ey) <= 1;
			if (big.at(x, y) && edited.at(x, y))
			{
				const WallPick a = pickWall(big, x, y);
				check(a == pickWall(big, x, y), "wall picks are deterministic");
				if (!nearEdit && !(a == pickWall(edited, x, y)))
					std::printf("FAIL: editing (%d,%d) changed the wall at (%d,%d)\n", ex, ey, x, y), g_fail = 1;
			}
			if (!big.at(x, y) && !edited.at(x, y))
			{
				const FloorPick a = pickFloor(big, x, y, 6);
				base0 += a.plate == 0, ++floors;
				if (!nearEdit && !(a == pickFloor(edited, x, y, 6)))
					std::printf("FAIL: editing (%d,%d) changed the floor at (%d,%d)\n", ex, ey, x, y), g_fail = 1;
			}
		}
	check(base0 * 3 >= floors, "the base plate shows on a third of the floor or more");

	// T-join: a run with a stub below its middle cell gets inner corners on both sides of the stub
	const char* tee[] = {".....", ".111.", "..1..", "....."};
	const WallPick t = pickWall(grid(tee, 4), 2, 2);
	check(t.quarters[0].piece == TOP_CORNER_IN && t.quarters[0].rot == 0 && t.quarters[1].piece == TOP_CORNER_IN &&
			  t.quarters[1].rot == 1 && t.quarters[2].piece == TOP_EDGE && t.quarters[2].rot == 2,
		  "T-join: inner corners beside the stub, rim along the far side");
	check(t.faces[2].visible && t.faces[2].piece != SIDE_END && t.faces[2].piece != SIDE_CORNER && !t.faces[0].visible,
		  "T-join: the far face runs on, no face toward the stub");

	// pillars every 4 cells along a long run, and only there
	const char* run[] = {"....................", ".2222222222222222222.", "...................."};
	const Grid r = grid(run, 3);
	int pillars = 0, last = -10;
	for (int x = 1; x <= 19; ++x)
		if (pickWall(r, x, 1).base == BASE_PILLAR)
		{
			check(x - last >= 4, "pillars at least 4 cells apart");
			check(pickWall(r, x, 1).faces[0].piece == SIDE_PILLAR, "a pillar head has a pillar side under it");
			last = x, ++pillars;
		}
	check(pillars >= 4, "a 19-cell run has 4 pillars or more");

	if (!g_fail)
		std::printf("ok: map decor\n");
	return g_fail;
}
