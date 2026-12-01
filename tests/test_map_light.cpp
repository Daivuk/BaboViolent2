// ROBO-295: map lighting (game/src/MapLight.h): glow placement is deterministic and local, the sun shadow falls away from
// the sun behind walls, light pools stop at walls, and light never passes the readability cap
#include "MapLight.h"

#include <cstdio>
#include <cstring>

using namespace bv2;
using namespace bv2::light;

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

// light map value (channel 0) at the centre of cell (x, y), T texels a cell
static float at(const std::vector<float>& L, const Grid& g, int T, int x, int y)
{
	const int tx = x * T + T / 2, ty = y * T + T / 2;
	return L[((size_t)ty * g.w * T + tx) * 3];
}

static bool same(const Lights& a, const Lights& b)
{
	if (a.glows.size() != b.glows.size() || a.emitters.size() != b.emitters.size())
		return false;
	for (size_t i = 0; i < a.glows.size(); ++i)
	{
		const Glow &p = a.glows[i], &q = b.glows[i];
		if (p.place != q.place || p.cell != q.cell || p.x != q.x || p.y != q.y || p.face != q.face || p.rot != q.rot || p.phase != q.phase)
			return false;
	}
	return true;
}

int main()
{
	// a 40 x 40 yard with wall runs every 6 cells: enough faces and open cells for every look to place something
	Grid g = open(40, 40);
	for (int y = 3; y < 40; y += 6)
		for (int x = 2; x < 38; ++x)
			set(g, x, y, 1 + (x / 7) % 3);

	for (int look = 0; look < LOOK_COUNT; ++look)
	{
		const Lights a = placeLights(g, look), b = placeLights(g, look);
		check(same(a, b), "the same map places the same lights");
		for (const Glow& G : placeLights(g, look, false).glows)
			check(G.place != ON_FLOOR, "no floor glows without the look's glow art");
		const LookLight& L = LOOK_LIGHTS[look];
		bool anyGlow = !a.glows.empty() || !a.emitters.empty();
		check(anyGlow, "every look places glows or emitters on a big map");
		for (const Glow& G : a.glows)
		{
			if (G.place == ON_FLOOR)
			{
				check(g.at(G.x, G.y) == 0, "floor glows sit on floor");
				for (int s = 0; s < 4; ++s)
					check(g.at(G.x + decor::DIR_X[s], G.y + decor::DIR_Y[s]) == 0, "floor glows only in the open");
				check(G.cell == L.floorCells[0] || G.cell == L.floorCells[1], "floor glow cell from the look");
			}
			else if (G.place == ON_FACE)
			{
				check(g.at(G.x, G.y) > 0, "face glows sit on walls");
				check(g.at(G.x + decor::DIR_X[G.face], G.y + decor::DIR_Y[G.face]) == 0, "face glows look onto the floor");
				check(G.z >= 0 && G.z < g.at(G.x, G.y), "face glows inside the wall's height");
			}
			else
				check(g.at(G.x, G.y) > 0 && G.z == (float)g.at(G.x, G.y), "top glows sit on wall tops");
			check(G.phase >= 0 && G.phase <= 1, "phase 0..1");
		}

		// light stays inside the readability cap and never goes negative
		const std::vector<float> light = bakeLight(g, look, a, 4);
		check(light.size() == (size_t)g.w * 4 * g.h * 4 * 3, "light map size");
		float lo = 9, hi = -9;
		for (float v : light)
			lo = v < lo ? v : lo, hi = v > hi ? v : hi;
		check(lo >= 0 && hi <= MAX_LIGHT, "light within 0..MAX_LIGHT");
		check(hi > 0.5f, "a light map is not black");
	}

	// editing one cell only moves the lights of the 3 x 3 block around it (seeds from MapDecor, ADR ROBO-292)
	{
		Grid e = g;
		set(e, 20, 20, 2);
		for (int look = 0; look < LOOK_COUNT; ++look)
		{
			const Lights a = placeLights(g, look), b = placeLights(e, look);
			auto farFromEdit = [](const Glow& G)
			{ return std::abs(G.x - 20) > 2 || std::abs(G.y - 20) > 2; };
			size_t na = 0, nb = 0;
			for (const Glow& G : a.glows)
				na += farFromEdit(G);
			for (const Glow& G : b.glows)
				nb += farFromEdit(G);
			check(na == nb, "an edit doesn't move lights far from it");
		}
	}

	// sun shadow: Wasteland's sun is up and to the right, so a tall wall shades the floor down and to the left of it
	{
		Grid s = open(12, 12);
		set(s, 6, 6, 5);
		const LookLight& L = LOOK_LIGHTS[LOOK_WASTELAND];
		check(sunShadow(s, L, 5.5f, 5.5f, 0) > 0.9f, "the floor below-left of a tall wall is in its shadow");
		check(sunShadow(s, L, 7.5f, 7.5f, 0) == 0, "the floor above-right of it is in the sun");
		check(sunShadow(s, L, 6.5f, 6.5f, 5) == 0, "the wall's own top is in the sun");
		Grid low = open(12, 12);
		set(low, 6, 6, 1);
		check(sunShadow(low, L, 3.5f, 3.5f, 0) == 0, "a low wall casts a short shadow");
		check(sunShadow(s, L, 3.5f, 3.5f, 0) > 0.5f, "a tall wall casts a long one");
	}

	// light pools stop at walls
	{
		Grid p = open(12, 5);
		for (int y = 0; y < 5; ++y)
			set(p, 6, y, 3);
		Lights l;
		Glow G;
		G.place = ON_FLOOR, G.x = 4, G.y = 2, G.poolX = 4.5f, G.poolY = 2.5f, G.poolRadius = 4, G.pool = 0.5f;
		l.glows.push_back(G);
		const std::vector<float> base = bakeLight(p, LOOK_FOUNDRY, Lights(), 4), lit = bakeLight(p, LOOK_FOUNDRY, l, 4);
		check(at(lit, p, 4, 4, 2) > at(base, p, 4, 4, 2) + 0.2f, "a pool lights the floor around it");
		check(at(lit, p, 4, 7, 2) == at(base, p, 4, 7, 2), "a pool doesn't light through a wall");
	}

	// flicker stays calm: nothing flashes
	{
		Glow G;
		G.cell = GC_FACE_LAMP, G.phase = 0.3f;
		float lo = 9, hi = -9;
		for (float t = 0; t < 30; t += 0.01f)
		{
			const float f = flicker(G, t);
			lo = f < lo ? f : lo, hi = f > hi ? f : hi;
		}
		check(lo >= 0.65f && hi <= 1.0f, "flicker within 0.65..1");
	}

	if (!g_fail)
		std::printf("map_light: ok\n");
	return g_fail;
}
