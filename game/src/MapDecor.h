// ROBO-292, ROBO-293: which map piece goes where. The renderer (MapRender.cpp) asks this file which floor plate, decals,
// wall-top quarters, wall side pieces and trims every cell gets; this file knows nothing about OpenGL, so
// tests/test_map_decor.cpp checks the picks. Every pick comes from the cell's neighbours (one cell around it) and a hash
// of that content plus the cell position (ADRs ROBO-289, ROBO-292), so all clients see the same map and editing one cell only
// changes the picks of the cells next to it. The rules follow the approved mock maps (rv2-docs map-art-round-a,
// tools/export_map_a.py `mock`). Piece contract: HANDOFF-MAPA.md "Conventions the code relies on".
#ifndef BV2_MAP_DECOR_H
#define BV2_MAP_DECOR_H

#include <cstdint>
#include <vector>

namespace bv2
{
	namespace decor
	{
		// Height of a cell as the rules see it: 0 floor, 1-5 a wall that tall, BORDER outside the map (a wall that never
		// shows a rim, a face or a drop)
		const int BORDER = 99;

		struct Grid
		{
			int w = 0, h = 0;
			std::vector<int> heights; // w * h, row by row from y = 0

			int at(int x, int y) const
			{
				return x < 0 || y < 0 || x >= w || y >= h ? BORDER : heights[(size_t)y * (size_t)w + (size_t)x];
			}
		};

		inline uint32_t mix(uint32_t h)
		{
			h ^= h >> 16;
			h *= 0x85ebca6bu;
			h ^= h >> 13;
			h *= 0xc2b2ae35u;
			h ^= h >> 16;
			return h;
		}

		// The same 32 bits on every platform for a seed, a cell and a salt (one salt per kind of pick)
		inline uint32_t cellHash(uint32_t seed, int x, int y, int salt)
		{
			uint32_t h = mix(seed ^ 0x9e3779b9u);
			h = mix(h ^ ((uint32_t)x * 0x27d4eb2du));
			h = mix(h ^ ((uint32_t)y * 0x165667b1u));
			return mix(h ^ ((uint32_t)salt * 0x9e3779b1u));
		}

		// Seed of a cell: FNV-1a of the heights of the cell and its 8 neighbours. The picks hash it with the cell position, so
		// they come from the map content around the cell: the same map gives the same pieces under any name, and editing a
		// cell changes only the picks of the cells next to it (ADR ROBO-292).
		inline uint32_t contentSeed(const Grid& g, int x, int y)
		{
			uint32_t h = 2166136261u;
			for (int dy = -1; dy <= 1; ++dy)
				for (int dx = -1; dx <= 1; ++dx)
					h = (h ^ (uint32_t)g.at(x + dx, y + dy)) * 16777619u;
			return h;
		}

		// Rotations are quarter turns counter-clockwise, as the art sees them (y up, "bottom" = toward -y). A piece drawn
		// with rotation k samples the art at rotateUV(point, k) for a point in the cell.
		inline void rotateUV(float& u, float& v, int k)
		{
			for (int i = 0; i < (k & 3); ++i)
			{
				const float t = u;
				u = v;
				v = 1.0f - t;
			}
		}

		// Floor decal atlas cells (4 x 4, counted from 0 left to right, top row first): 11 wall-base grime (grime toward
		// the bottom edge), 12 inner-corner grime (toward the bottom-left corner); the rest are loose marks
		const int FLOOR_DECAL_GRIME = 11;
		const int FLOOR_DECAL_CORNER = 12;
		// Wall decal atlas: 11 base grime (along the bottom edge); loose marks as for the floor
		const int WALL_DECAL_GRIME = 11;
		const int LOOSE_DECALS[] = {0, 1, 2, 3, 4, 5, 8, 9, 10, 13, 14, 15, 6, 7};
		const int LOOSE_DECAL_COUNT = (int)(sizeof(LOOSE_DECALS) / sizeof(LOOSE_DECALS[0]));

		struct Decal
		{
			int8_t cell = -1; // atlas cell, -1 none
			int8_t rot = 0;
			int8_t level = 0; // wall decals: wall unit above the face's base it sits on
			bool operator==(const Decal& o) const { return cell == o.cell && rot == o.rot && level == o.level; }
		};

		// Floor of one cell: plate variant and rotation, then up to 5 decals (one grime per wall side, the inner corner,
		// or one loose mark in the open)
		struct FloorPick
		{
			int plate = 0;
			int rot = 0;
			Decal decals[5];
			bool operator==(const FloorPick& o) const
			{
				for (int i = 0; i < 5; ++i)
					if (!(decals[i] == o.decals[i]))
						return false;
				return plate == o.plate && rot == o.rot;
			}
		};

		// Directions of a cell's sides and of its wall faces, in this order everywhere: south (-y), east, north, west
		const int DIR_X[4] = {0, 1, 0, -1};
		const int DIR_Y[4] = {-1, 0, 1, 0};

		// plateCount: how many floor_plate_N files the look has (at least 1)
		inline FloorPick pickFloor(const Grid& g, int x, int y, int plateCount)
		{
			const uint32_t seed = contentSeed(g, x, y);
			FloorPick f;
			const uint32_t v = cellHash(seed, x, y, 0);
			// the base plate shows on a third of the cells at least, the variants share the rest
			f.plate = plateCount > 1 && v % 3 ? (int)((v >> 4) % (uint32_t)plateCount) : 0;
			f.rot = (int)((v >> 8) & 3);

			const uint32_t d = cellHash(seed, x, y, 1);
			bool wall[4];
			for (int s = 0; s < 4; ++s)
				wall[s] = g.at(x + DIR_X[s], y + DIR_Y[s]) != 0;
			int n = 0;
			if (d % 3)
			{
				// grime is drawn toward the bottom; side s is reached by s quarter turns
				for (int s = 0; s < 4; ++s)
					if (wall[s])
						f.decals[n].cell = FLOOR_DECAL_GRIME, f.decals[n++].rot = (int8_t)s;
				// inner corner: grime toward bottom-left, i.e. between side s and side s + 3 (west of south)
				for (int s = 0; s < 4; ++s)
					if (wall[s] && wall[(s + 3) & 3])
					{
						f.decals[n].cell = FLOOR_DECAL_CORNER, f.decals[n++].rot = (int8_t)s;
						break;
					}
			}
			if (!wall[0] && !wall[1] && !wall[2] && !wall[3] && d % 100 < 22)
			{
				f.decals[0].cell = (int8_t)LOOSE_DECALS[(d >> 8) % LOOSE_DECAL_COUNT];
				f.decals[0].rot = (int8_t)((d >> 16) & 3);
			}
			return f;
		}

		// Contact shadow (AO) on a floor cell at (u, v) inside it, 0..1: 1 = unshaded. Each wall side darkens the floor
		// next to it, down to 0.58 at the wall and back to none 0.38 of a cell away; sides multiply.
		inline float floorAO(const Grid& g, int x, int y, float u, float v)
		{
			auto ramp = [](float t)
			{
				const float a = t / 0.38f;
				return (a < 1.0f ? a : 1.0f) * 0.42f + 0.58f;
			};
			float ao = 1.0f;
			if (g.at(x, y - 1))
				ao *= ramp(v);
			if (g.at(x + 1, y))
				ao *= ramp(1.0f - u);
			if (g.at(x, y + 1))
				ao *= ramp(1.0f - v);
			if (g.at(x - 1, y))
				ao *= ramp(u);
			return ao;
		}

		enum TopPiece
		{
			TOP_FILL = 0, // the cell's base piece: fill A, fill B or the pillar head
			TOP_EDGE,
			TOP_CORNER_OUT,
			TOP_CORNER_IN
		};
		enum TopBase
		{
			BASE_FILL_A = 0,
			BASE_FILL_B,
			BASE_PILLAR
		};

		struct Quarter
		{
			int8_t piece = TOP_FILL;
			int8_t rot = 0;
			bool operator==(const Quarter& o) const { return piece == o.piece && rot == o.rot; }
		};

		// Wall side pieces
		enum SidePiece
		{
			SIDE_PLAIN = 0,
			SIDE_PANEL_A,
			SIDE_PANEL_B,
			SIDE_PILLAR,
			SIDE_CORNER,
			SIDE_END
		};

		struct Face
		{
			bool visible = false;
			int8_t piece = SIDE_PLAIN;
			bool mirror = false; // corner guard on the left: the art flipped left to right
			int z0 = 0; // where the face starts: 0 at the floor, else the height of the lower wall in front
			bool lipWorn = false;
			bool baseBuried = false;
			Decal decal; // a loose mark
			bool grime = false; // base grime along the bottom (only on faces that meet the floor)
			bool operator==(const Face& o) const
			{
				return visible == o.visible && piece == o.piece && mirror == o.mirror && z0 == o.z0 && lipWorn == o.lipWorn &&
					   baseBuried == o.baseBuried && decal == o.decal && grime == o.grime;
			}
		};

		// Quarters: 0 bottom-left, 1 bottom-right, 2 top-right, 3 top-left (counter-clockwise from bottom-left, the corner
		// pieces' own corner)
		const int QUARTER_DX[4] = {-1, 1, 1, -1};
		const int QUARTER_DY[4] = {-1, -1, 1, 1};

		struct WallPick
		{
			int base = BASE_FILL_A;
			Quarter quarters[4];
			Face faces[4]; // south, east, north, west
			bool operator==(const WallPick& o) const
			{
				for (int i = 0; i < 4; ++i)
					if (!(quarters[i] == o.quarters[i]) || !(faces[i] == o.faces[i]))
						return false;
				return base == o.base;
			}
		};

		// A pillar every 4 cells along a straight run, the same lattice for the whole map so a run's pillars stay put
		// when the run grows. Run along x (axis 0) or y (axis 1); -1 not a pillar.
		inline int pillarAxis(const Grid& g, int x, int y)
		{
			const int hh = g.at(x, y);
			const bool runX = g.at(x - 1, y) == hh && g.at(x + 1, y) == hh;
			const bool runY = g.at(x, y - 1) == hh && g.at(x, y + 1) == hh;
			if (runX && !runY && (x & 3) == 0)
				return 0;
			if (runY && !runX && (y & 3) == 0)
				return 1;
			return -1;
		}

		// The pieces of wall cell (x, y) (g.at(x, y) > 0)
		inline WallPick pickWall(const Grid& g, int x, int y)
		{
			const uint32_t seed = contentSeed(g, x, y);
			WallPick w;
			const int hh = g.at(x, y);
			auto low = [&](int dx, int dy)
			{ return g.at(x + dx, y + dy) < hh; };

			// top: four quarters, each from its two sides and its diagonal
			bool cornerIn = false;
			for (int q = 0; q < 4; ++q)
			{
				const int dx = QUARTER_DX[q], dy = QUARTER_DY[q];
				const bool a = low(dx, 0), b = low(0, dy), d = low(dx, dy);
				Quarter& Q = w.quarters[q];
				if (a && b)
					Q.piece = TOP_CORNER_OUT, Q.rot = (int8_t)q;
				else if (a || b)
				{
					Q.piece = TOP_EDGE;
					// the rim faces the drop: side 0 south needs no turn, east 1, north 2, west 3
					Q.rot = (int8_t)(a ? (dx > 0 ? 1 : 3) : (dy > 0 ? 2 : 0));
				}
				else if (d)
					Q.piece = TOP_CORNER_IN, Q.rot = (int8_t)q, cornerIn = true;
			}
			const uint32_t t = cellHash(seed, x, y, 3);
			const int axis = pillarAxis(g, x, y);
			w.base = axis >= 0 && !cornerIn ? BASE_PILLAR : (t % 3 == 0 ? BASE_FILL_B : BASE_FILL_A);

			// sides
			for (int f = 0; f < 4; ++f)
			{
				Face& F = w.faces[f];
				const int front = g.at(x + DIR_X[f], y + DIR_Y[f]);
				if (front >= hh)
					continue;
				F.visible = true;
				F.z0 = front;
				// the viewer's right along face f is the next direction counter-clockwise: south face -> east
				const int r = (f + 1) & 3;
				const bool leftEnds = low(-DIR_X[r], -DIR_Y[r]);
				const bool rightEnds = low(DIR_X[r], DIR_Y[r]);
				const uint32_t v = cellHash(seed, x, y, 10 + f);
				if (leftEnds && rightEnds)
					F.piece = SIDE_END;
				else if (leftEnds || rightEnds)
					F.piece = SIDE_CORNER, F.mirror = leftEnds;
				else if (w.base == BASE_PILLAR && (axis == 0) == (f == 0 || f == 2))
					F.piece = SIDE_PILLAR;
				else
				{
					const int runPieces[4] = {SIDE_PLAIN, SIDE_PLAIN, SIDE_PANEL_A, SIDE_PANEL_B};
					F.piece = (int8_t)runPieces[v & 3];
				}
				F.lipWorn = (v >> 20) % 5 == 0;
				F.baseBuried = (v >> 12) % 3 == 0;
				const uint32_t d = cellHash(seed, x, y, 20 + f);
				if (d % 100 < 30)
				{
					F.decal.cell = (int8_t)LOOSE_DECALS[(d >> 8) % LOOSE_DECAL_COUNT];
					F.decal.level = (int8_t)((d >> 16) % (uint32_t)(hh - front));
				}
				F.grime = front == 0 && (d >> 24) % 5 < 2;
			}
			return w;
		}
	}
}

#endif
