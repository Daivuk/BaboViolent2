// ROBO-296: wall-top props (pipes, cables, vents, scrap) from the look's wall_props atlas (map art round B, ROBO-294).
// This file decides where they go; it knows nothing about OpenGL, so tests/test_map_props.cpp checks it. MapRender.cpp
// draws them on the wall tops. Placement uses the map piece seeds (MapDecor.h, ADR ROBO-292): every client sees the
// same props; editing a cell moves the loose props next to it and the runs on the wall it belongs to. Props are visual only: each one lies inside the top
// of its wall cell, where no player, flag or shot ever is.
#ifndef BV2_MAP_PROPS_H
#define BV2_MAP_PROPS_H

#include "MapDecor.h"
#include "MapThemes.h"

#include <algorithm>
#include <functional>
#include <vector>

namespace bv2
{
	namespace props
	{
		using decor::Grid;

		const char* const WALL_PROPS = "wall_props"; // in textures/themes/<look>/, 4 x 4 RGBA, shadow toward lower right

		// Cells of the wall_props atlas (4 x 4, from 0, top row first), the same roles in every look
		enum PropCell
		{
			PC_PIPE_RUN = 0, // tiles left to right
			PC_CABLE_RUN, // tiles left to right
			PC_PIPE_END, // closes a pipe run coming in from the left
			PC_CABLE_END, // closes a cable run coming in from the left
			PC_LOOSE_FIRST = 4, // 4 vent box, 5 stack, 6 valve, 7 hatch, 8-15 look-specific loose props
			PC_COUNT = 16
		};

		// Per look: how often a straight wall run carries a pipe or cable, and how often a free wall top gets a loose
		// prop, in 1/1000. Tuned so about 10-15 % of wall tops carry something (ROBO-289 grill).
		struct LookProps
		{
			int runPerMille;
			int loosePerMille;
		};

		const LookProps LOOK_PROPS[LOOK_COUNT] = {
			{150, 70}, // Wasteland: sandbags, rubble, jerrycans
			{200, 60}, // Foundry: pipes everywhere, scrap metal
			{120, 80}, // Winter Coming: snow caps, frozen crates
			{160, 80}, // Scrap Deck: tyres, doors, drums
		};

		const int RUN_MIN = 3; // a run needs this many cells of one straight wall of one height
		const int RUN_MAX = 6;

		struct Prop
		{
			int x = 0, y = 0; // the wall cell
			int z = 1; // its height: the prop lies on top
			int cell = 0; // wall_props atlas cell
			int rot = 0; // quarter turns (decor::rotateUV): 0 along x, 1 along y (art left to right = south to north)
			bool mirror = false; // u flipped in the art's frame, after the turn: a run's starting end cap
			float size = 1; // side of the quad, centred on the cell
		};

		// Where a cell's art goes across its run (the art frame's v, in cell units): the quad covers [offset, offset +
		// scale]. A run cell keeps scale 1; an end cap is moved and stretched so its pipe or cables meet the run's.
		struct CellFit
		{
			float offset = 0;
			float scale = 1;
		};

		// Alpha (0-255) of pixel (x, y) of an atlas cell, x left to right, y bottom to top, both 0..cellPx-1
		using AlphaAt = std::function<int(int cell, int x, int y)>;

		// The art does not promise that an end cap's pipe enters at the height and thickness of the run's (pack 14
		// does not: owner playtest of ROBO-296). This measures both at the cell's left edge, fits the cap onto the run,
		// and centres the run and its caps across the cell together so they stay on the wall top. Cells it can't
		// measure keep the identity fit.
		inline void fitRuns(int cellPx, const AlphaAt& alpha, CellFit fit[PC_COUNT])
		{
			for (int c = 0; c < PC_COUNT; ++c)
				fit[c] = CellFit();
			if (cellPx < 8)
				return;
			// rows [lo, hi) with an opaque pixel in columns [x0, x1); false when none
			auto span = [&](int cell, int x0, int x1, int& lo, int& hi)
			{
				lo = cellPx, hi = 0;
				for (int y = 0; y < cellPx; ++y)
					for (int x = x0; x < x1; ++x)
						if (alpha(cell, x, y) > 128)
						{
							lo = std::min(lo, y), hi = std::max(hi, y + 1);
							break;
						}
				return hi - lo >= 2;
			};
			const int edge = std::max(2, cellPx / 32); // the strip where the run enters: a few pixels in from the left
			for (int kind = 0; kind < 2; ++kind)
			{
				const int run = PC_PIPE_RUN + kind, cap = PC_PIPE_END + kind;
				int r0, r1, c0, c1, q0, q1, k0, k1;
				if (!span(run, 1, 1 + edge, r0, r1) || !span(cap, 1, 1 + edge, c0, c1) || !span(run, 0, cellPx, q0, q1) ||
					!span(cap, 0, cellPx, k0, k1))
					continue;
				const float sc = float(r1 - r0) / float(c1 - c0); // cap art pixels to run pixels
				if (sc < 0.5f || sc > 2.0f)
					continue; // not a cap for this run: leave it as drawn
				const float g0 = r0 - c0 * sc; // where the cap's bottom row lands, run pixels
				const float u0 = std::min<float>(q0, g0 + k0 * sc), u1 = std::max<float>(q1, g0 + k1 * sc);
				const float shift = (cellPx - u0 - u1) / 2; // centre what the run and its caps draw
				fit[run].offset = shift / cellPx;
				fit[cap].offset = (g0 + shift) / cellPx;
				fit[cap].scale = sc;
			}
		}

		// Where the look's props go on this map. Salts 50-59, apart from MapDecor's and MapLight's.
		inline std::vector<Prop> placeProps(const Grid& g, int look)
		{
			const LookProps& L = LOOK_PROPS[look >= 0 && look < LOOK_COUNT ? look : LOOK_FALLBACK];
			std::vector<Prop> out;
			std::vector<char> used((size_t)g.w * (size_t)g.h, 0);
			auto top = [&](int x, int y)
			{
				const int h = g.at(x, y);
				return h > 0 && h != decor::BORDER ? h : 0;
			};

			// runs first: along x (axis 0) then along y (axis 1), on straight walls of one height
			for (int axis = 0; axis < 2; ++axis)
			{
				const int outer = axis == 0 ? g.h : g.w, inner = axis == 0 ? g.w : g.h;
				for (int o = 0; o < outer; ++o)
				{
					int i = 0;
					while (i < inner)
					{
						const int x0 = axis == 0 ? i : o, y0 = axis == 0 ? o : i;
						const int h = top(x0, y0);
						int n = 1;
						while (h && i + n < inner && top(axis == 0 ? i + n : o, axis == 0 ? o : i + n) == h)
							++n;
						if (h && n >= RUN_MIN)
						{
							const uint32_t r = decor::cellHash(decor::contentSeed(g, x0, y0), x0, y0, 50 + axis);
							if ((int)(r % 1000) < L.runPerMille)
							{
								const int len = std::min(n, RUN_MIN + (int)((r >> 10) % (RUN_MAX - RUN_MIN + 1)));
								const int start = i + (int)((r >> 13) % (uint32_t)(n - len + 1));
								const int kind = (int)((r >> 17) & 1); // 0 pipe, 1 cable
								bool free = true;
								for (int k = 0; k < len; ++k)
								{
									const int x = axis == 0 ? start + k : o, y = axis == 0 ? o : start + k;
									free = free && !used[(size_t)y * g.w + x];
								}
								for (int k = 0; free && k < len; ++k)
								{
									Prop P;
									P.x = axis == 0 ? start + k : o, P.y = axis == 0 ? o : start + k;
									P.z = h;
									P.rot = axis;
									P.cell = k == 0 || k == len - 1 ? PC_PIPE_END + kind : PC_PIPE_RUN + kind;
									P.mirror = k == 0; // the end cap at the start faces the other way
									used[(size_t)P.y * g.w + P.x] = 1;
									out.push_back(P);
								}
							}
						}
						i += n;
					}
				}
			}

			// loose props on the wall tops left
			for (int y = 0; y < g.h; ++y)
				for (int x = 0; x < g.w; ++x)
				{
					const int h = top(x, y);
					if (!h || used[(size_t)y * g.w + x])
						continue;
					const uint32_t r = decor::cellHash(decor::contentSeed(g, x, y), x, y, 52);
					if ((int)(r % 1000) >= L.loosePerMille)
						continue;
					Prop P;
					P.x = x, P.y = y, P.z = h;
					P.cell = PC_LOOSE_FIRST + (int)((r >> 10) % (PC_COUNT - PC_LOOSE_FIRST));
					P.size = 0.8f; // loose props keep their shadow direction: no turn, no mirror
					out.push_back(P);
				}
			return out;
		}
	}
}

#endif
