// ROBO-296: wall-top props (game/src/MapProps.h): placement is deterministic and local, props lie only on wall tops,
// runs follow straight walls of one height with an end cap at both ends, and about 10-15 % of wall tops carry one
#include "MapProps.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <tuple>
#include <utility>

using namespace bv2;
using namespace bv2::props;

static int g_fail = 0;

static void check(bool ok, const char* what)
{
	if (!ok)
	{
		std::printf("FAIL: %s\n", what);
		g_fail = 1;
	}
}

static Grid open(int w, int h)
{
	Grid g;
	g.w = w, g.h = h;
	g.heights.assign((size_t)w * h, 0);
	return g;
}

static void set(Grid& g, int x, int y, int h)
{
	g.heights[(size_t)y * g.w + x] = h;
}

static bool same(const std::vector<Prop>& a, const std::vector<Prop>& b)
{
	if (a.size() != b.size())
		return false;
	for (size_t i = 0; i < a.size(); ++i)
		if (a[i].x != b[i].x || a[i].y != b[i].y || a[i].cell != b[i].cell || a[i].rot != b[i].rot || a[i].mirror != b[i].mirror)
			return false;
	return true;
}

int main()
{
	// a 64 x 64 yard: long walls every 5 rows (heights vary along them), short columns, and scattered blocks
	Grid g = open(64, 64);
	for (int y = 2; y < 64; y += 5)
		for (int x = 1; x < 63; ++x)
			set(g, x, y, 1 + (x / 9) % 3);
	for (int x = 4; x < 64; x += 11)
		for (int y = 3; y < 6; ++y)
			set(g, x, y, 2);
	int tops = 0;
	for (int h : g.heights)
		tops += h > 0;

	for (int look = 0; look < LOOK_COUNT; ++look)
	{
		const std::vector<Prop> a = placeProps(g, look), b = placeProps(g, look);
		check(same(a, b), "the same map places the same props");
		check(!a.empty(), "every look places props on a big map");
		std::set<std::pair<int, int>> cells;
		for (const Prop& P : a)
		{
			check(g.at(P.x, P.y) > 0 && g.at(P.x, P.y) != decor::BORDER, "props lie only on wall tops");
			check(P.z == g.at(P.x, P.y), "a prop lies at its wall's height");
			check(P.size > 0 && P.size <= 1, "a prop stays inside its wall top");
			check(P.cell >= 0 && P.cell < PC_COUNT, "prop cell in the atlas");
			check(cells.insert({P.x, P.y}).second, "one prop per wall top");
			if (P.cell >= PC_LOOSE_FIRST)
				check(P.rot == 0 && !P.mirror, "loose props keep their shadow direction");
		}
		const double share = (double)a.size() / tops;
		std::printf("look %d: %zu props on %d wall tops (%.1f %%)\n", look, a.size(), tops, 100 * share);
		check(share >= 0.09 && share <= 0.16, "about 10-15 % of wall tops carry a prop");

		// runs: consecutive cells along their axis, one height, a cap at each end, the start cap mirrored
		for (size_t i = 0; i < a.size(); ++i)
		{
			const Prop& P = a[i];
			if (P.cell >= PC_LOOSE_FIRST || !P.mirror)
				continue;
			check(P.cell == PC_PIPE_END || P.cell == PC_CABLE_END, "a run starts with an end cap");
			const int kind = P.cell - PC_PIPE_END;
			size_t j = i + 1;
			int len = 1;
			while (j < a.size() && a[j].cell == PC_PIPE_RUN + kind && !a[j].mirror)
				++j, ++len;
			check(j < a.size() && a[j].cell == PC_PIPE_END + kind && !a[j].mirror, "a run ends with an end cap");
			++len;
			check(len >= RUN_MIN && len <= RUN_MAX, "run length in range");
			for (size_t k = i; k <= j && k < a.size(); ++k)
			{
				const int dx = P.rot == 0 ? (int)(k - i) : 0, dy = P.rot == 1 ? (int)(k - i) : 0;
				check(a[k].x == P.x + dx && a[k].y == P.y + dy, "a run follows its wall");
				check(a[k].z == P.z && a[k].rot == P.rot, "a run keeps one height and turn");
			}
		}
	}

	// editing an isolated cell (on no wall) moves only the props near it; an edit on a wall re-picks that wall's run
	// (ADR ROBO-296)
	{
		Grid e = g;
		set(e, 40, 40, 3);
		const std::vector<Prop> a = placeProps(g, 1), b = placeProps(e, 1);
		auto farFromEdit = [](const Prop& P)
		{ return std::abs(P.x - 40) > RUN_MAX + 2 || std::abs(P.y - 40) > RUN_MAX + 2; };
		std::set<std::tuple<int, int, int>> pa, pb;
		for (const Prop& P : a)
			if (farFromEdit(P))
				pa.insert({P.x, P.y, P.cell});
		for (const Prop& P : b)
			if (farFromEdit(P))
				pb.insert({P.x, P.y, P.cell});
		check(pa == pb, "editing an isolated cell moves only the props near it");
	}

	// end caps fitted onto their runs (owner playtest: caps sat higher and thinner than the run they close)
	{
		const int C = 64;
		// pipe run: a band over rows 24-43 the whole width; pipe end: a thinner band over rows 30-45 at the left, with
		// a flange below it down to row 10; cables already match
		auto alpha = [&](int cell, int x, int y)
		{
			switch (cell)
			{
				case PC_PIPE_RUN:
					return y >= 24 && y < 44 ? 255 : 0;
				case PC_PIPE_END:
					return (y >= 30 && y < 46 && x < 40) || (y >= 10 && y < 46 && x >= 30 && x < 40) ? 255 : 0;
				case PC_CABLE_RUN:
				case PC_CABLE_END:
					return y >= 28 && y < 36 ? 255 : 0;
				default:
					return 0;
			}
		};
		CellFit fit[PC_COUNT];
		fitRuns(C, alpha, fit);
		auto at = [&](int cell, float artRow)
		{ return (fit[cell].offset + artRow / C * fit[cell].scale) * C; };
		auto near = [](float a, float b)
		{ return std::fabs(a - b) < 0.01f; };
		check(fit[PC_PIPE_RUN].scale == 1, "a run cell keeps its size");
		check(near(at(PC_PIPE_END, 30), at(PC_PIPE_RUN, 24)) && near(at(PC_PIPE_END, 46), at(PC_PIPE_RUN, 44)),
			  "the cap's pipe meets the run's pipe");
		const float lo = std::min(at(PC_PIPE_END, 10), at(PC_PIPE_RUN, 24)), hi = std::max(at(PC_PIPE_END, 46), at(PC_PIPE_RUN, 44));
		check(near(lo + hi, (float)C), "a run and its caps are centred across the cell");
		check(lo >= 0 && hi <= C, "a fitted run stays on its wall top");
		check(near(at(PC_CABLE_END, 28), at(PC_CABLE_RUN, 28)) && near(fit[PC_CABLE_END].scale, 1),
			  "matching cables stay together");
		check(fit[PC_LOOSE_FIRST].offset == 0 && fit[PC_LOOSE_FIRST].scale == 1, "loose props are not moved");

		fitRuns(C, [](int, int, int)
				{ return 0; }, fit);
		check(fit[PC_PIPE_END].offset == 0 && fit[PC_PIPE_END].scale == 1, "art with nothing to measure is left as drawn");
	}

	// no walls, no props; the border is not a wall top
	check(placeProps(open(10, 10), 0).empty(), "an empty map has no props");

	if (!g_fail)
		std::printf("map_props: all checks passed\n");
	return g_fail;
}
