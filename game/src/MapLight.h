// ROBO-295: map lighting without shaders (ADR ROBO-289 decision 4). This file decides where the glows and particle
// emitters of a map go and bakes the light map (ambient, sun shadow from wall heights, light shafts, light pools); it
// knows nothing about OpenGL, so tests/test_map_light.cpp checks it. MapRender.cpp draws the light map over the floor
// and the walls (modulate 2x: 0.5 leaves a texel as it is), the glow sprites additively, and spawns the particles.
// Placement uses the same seeds as the map pieces (MapDecor.h, ADR ROBO-292): every client sees the same lights, and
// editing a cell only moves the lights next to it. Glow art: rv2-docs map-art-round-b HANDOFF-MAPB.md (cell roles).
#ifndef BV2_MAP_LIGHT_H
#define BV2_MAP_LIGHT_H

#include "MapDecor.h"
#include "MapThemes.h"

#include <cmath>
#include <vector>

namespace bv2
{
	namespace light
	{
		using decor::Grid;

		// Cells of the glow_sprites atlas (4 x 4, from 0, top row first), the same roles in every look
		enum GlowCell
		{
			GC_POOL_ROUND = 0,
			GC_POOL_OVAL,
			GC_SHAFT,
			GC_SPILL, // bright along the bottom edge: "bottom" = toward the wall the light comes from
			GC_FLOOR_A, // Foundry: lava crack
			GC_FLOOR_B, // Foundry: lava crack with a pool
			GC_FLOOR_GRATE,
			GC_FLOOR_COALS,
			GC_FACE_VENT,
			GC_FACE_LAMP,
			GC_FACE_SCREEN,
			GC_FACE_SLIT,
			GC_TOP_VENT,
			GC_TOP_STACK,
			GC_TOP_INDICATOR,
			GC_TOP_SKYLIGHT
		};

		enum GlowPlace
		{
			ON_FLOOR = 0,
			ON_FACE,
			ON_TOP
		};

		enum EmitKind
		{
			EMIT_NONE = 0,
			EMIT_EMBERS,
			EMIT_SMOKE,
			EMIT_STEAM,
			EMIT_DUST,
			EMIT_SPARKS
		};

		// Art from map art round B (ROBO-294). A look or pack without it still lights the map: the game makes its own soft
		// glow and the particles use the stock smoke and glow textures.
		const char* const GLOW_SPRITES = "glow_sprites"; // in textures/themes/<look>/, 4 x 4, light on black
		enum Effect
		{
			EFFECT_EMBER = 0,
			EFFECT_SMOKE,
			EFFECT_STEAM,
			EFFECT_DUST,
			EFFECT_COUNT
		};
		const char* const EFFECT_TEXTURES[EFFECT_COUNT] = {"textures/effects/ember", "textures/effects/smoke_soft",
														   "textures/effects/steam", "textures/effects/dust"};

		struct Colour
		{
			float r, g, b;
		};

		// How a look is lit. Light values multiply the art: 1 = as drawn; the light map stores them halved.
		struct LookLight
		{
			float ambient;
			Colour tint; // multiplies the whole light
			float sunX, sunY; // direction toward the sun on the floor plane (unit length)
			float sunRun; // shadow length in cells per unit of wall height
			float shadow; // light taken away in a full shadow, 0..1
			float shafts; // light added in a light shaft band
			float glowStrength; // glow sprites, additive
			int floorPerMille, facePerMille, topPerMille, dustPerMille; // how many cells, faces, tops, open cells get one
			int floorCells[2], faceCells[2], topCell; // glow cells used
			Colour floorColour, faceColour;
			float floorPool, facePool; // strength of the light pool a glow throws on the floor
			int floorEmit, faceEmit, topEmit;
		};

		// The four looks, in MapLook order. Readability rule (ROBO-289 decision 5): light never gets past MAX_LIGHT, the
		// colours keep out of team red and blue (Foundry is amber), and nothing flashes.
		const LookLight LOOK_LIGHTS[LOOK_COUNT] = {
			// Wasteland: low warm sun from the upper right, long shadows, light shafts through dust, few warm vents
			{0.95f, {1.05f, 0.98f, 0.90f}, 0.70710678f, 0.70710678f, 1.0f, 0.50f, 0.22f, 0.45f, 0, 12, 0, 12, {GC_FLOOR_GRATE, GC_FLOOR_GRATE}, {GC_FACE_VENT, GC_FACE_SLIT}, GC_TOP_VENT, {1.0f, 0.80f, 0.55f}, {1.0f, 0.80f, 0.55f}, 0.0f, 0.30f, EMIT_NONE, EMIT_DUST, EMIT_NONE},
			// Foundry: dark hall, lava cracks in the floor and furnace vents in the walls, embers and smoke
			{0.78f, {0.97f, 0.97f, 1.0f}, 0.70710678f, 0.70710678f, 0.5f, 0.18f, 0.0f, 1.0f, 20, 70, 15, 0, {GC_FLOOR_A, GC_FLOOR_B}, {GC_FACE_VENT, GC_FACE_VENT}, GC_TOP_STACK, {1.0f, 0.55f, 0.16f}, {1.0f, 0.58f, 0.20f}, 0.85f, 0.85f, EMIT_EMBERS, EMIT_SMOKE, EMIT_SMOKE},
			// Winter Coming: soft overcast, cold lamps on walls, warm steaming roof vents
			{0.95f, {0.97f, 1.0f, 1.03f}, -0.6f, 0.8f, 0.7f, 0.22f, 0.0f, 0.6f, 0, 25, 25, 0, {GC_FLOOR_GRATE, GC_FLOOR_GRATE}, {GC_FACE_LAMP, GC_FACE_LAMP}, GC_TOP_VENT, {1.0f, 0.88f, 0.70f}, {0.86f, 0.90f, 0.96f}, 0.0f, 0.45f, EMIT_NONE, EMIT_NONE, EMIT_STEAM},
			// Scrap Deck: dim yard, sodium lamps and blank screens, sparks from cut cables, steam from vents
			{0.88f, {1.0f, 0.98f, 0.95f}, 0.6f, 0.8f, 0.7f, 0.30f, 0.06f, 0.8f, 8, 35, 15, 0, {GC_FLOOR_A, GC_FLOOR_A}, {GC_FACE_LAMP, GC_FACE_SCREEN}, GC_TOP_VENT, {1.0f, 0.78f, 0.45f}, {1.0f, 0.76f, 0.42f}, 0.15f, 0.60f, EMIT_SPARKS, EMIT_NONE, EMIT_STEAM},
		};

		const float MAX_LIGHT = 1.35f;

		struct Glow
		{
			int place = ON_FLOOR;
			int cell = GC_POOL_ROUND; // glow_sprites atlas cell
			int x = 0, y = 0; // map cell (the wall for a face or a top)
			int face = -1; // ON_FACE: south, east, north, west (decor::DIR_X order)
			int rot = 0; // ON_FLOOR: quarter turns
			float z = 0; // ON_FACE: bottom of the glow band; ON_TOP: the wall height
			float poolX = 0, poolY = 0, poolRadius = 0, pool = 0; // light pool on the floor, pool = 0 none
			Colour colour = {1, 1, 1};
			int emit = EMIT_NONE;
			float phase = 0; // 0..1, flicker and emitter timing
		};

		// A particle emitter without a sprite (dust in the open)
		struct Emitter
		{
			float x, y, z;
			int kind;
			float phase;
		};

		struct Lights
		{
			std::vector<Glow> glows;
			std::vector<Emitter> emitters;
		};

		inline float unit(uint32_t h)
		{
			return (float)(h & 0xffffu) / 65535.0f;
		}

		// Where the look's glows and emitters go on this map. Salts 40-49, apart from MapDecor's.
		// floorGlows false (the pack has no glow_sprites art): no glows on the open floor, since a round placeholder
		// blob in the middle of a tile reads as a random bright spot with no source; wall and top glows still throw their
		// pools and emit, their sprites need the art (Map::renderGlows).
		inline Lights placeLights(const Grid& g, int look, bool floorGlows = true)
		{
			const LookLight& L = LOOK_LIGHTS[look >= 0 && look < LOOK_COUNT ? look : LOOK_FALLBACK];
			Lights out;
			for (int y = 0; y < g.h; ++y)
				for (int x = 0; x < g.w; ++x)
				{
					const int hh = g.at(x, y);
					const uint32_t seed = decor::contentSeed(g, x, y);
					if (!hh)
					{
						// floor glows and dust only in the open: no wall on any side
						bool open = true;
						for (int s = 0; s < 4; ++s)
							open = open && g.at(x + decor::DIR_X[s], y + decor::DIR_Y[s]) == 0;
						if (!open)
							continue;
						const uint32_t h = decor::cellHash(seed, x, y, 40);
						if (floorGlows && (int)(h % 1000) < L.floorPerMille)
						{
							Glow G;
							G.place = ON_FLOOR;
							G.cell = L.floorCells[(h >> 10) & 1];
							G.x = x, G.y = y;
							G.rot = (int)((h >> 12) & 3);
							G.poolX = x + 0.5f, G.poolY = y + 0.5f, G.poolRadius = 1.8f, G.pool = L.floorPool;
							G.colour = L.floorColour;
							G.emit = L.floorEmit;
							G.phase = unit(h >> 14);
							out.glows.push_back(G);
						}
						const uint32_t d = decor::cellHash(seed, x, y, 41);
						if ((int)(d % 1000) < L.dustPerMille)
							out.emitters.push_back({x + 0.5f, y + 0.5f, 0.1f, EMIT_DUST, unit(d >> 10)});
						continue;
					}
					if (hh == decor::BORDER)
						continue;
					// wall faces that look onto the floor: a vent low on the wall, a lamp or screen near its top
					for (int f = 0; f < 4; ++f)
					{
						const int fx = x + decor::DIR_X[f], fy = y + decor::DIR_Y[f];
						if (g.at(fx, fy) != 0)
							continue;
						const uint32_t h = decor::cellHash(seed, x, y, 42 + f);
						if ((int)(h % 1000) >= L.facePerMille)
							continue;
						Glow G;
						G.place = ON_FACE;
						G.cell = L.faceCells[(h >> 10) & 1];
						G.x = x, G.y = y, G.face = f;
						G.z = G.cell == GC_FACE_VENT ? 0.0f : (float)(hh > 1 ? hh - 1 : 0);
						G.poolX = x + 0.5f + decor::DIR_X[f] * 0.9f, G.poolY = y + 0.5f + decor::DIR_Y[f] * 0.9f;
						G.poolRadius = 2.2f, G.pool = L.facePool;
						G.colour = L.faceColour;
						G.emit = L.faceEmit;
						G.phase = unit(h >> 14);
						out.glows.push_back(G);
					}
					// wall tops: a roof vent or stack
					const uint32_t t = decor::cellHash(seed, x, y, 46);
					if ((int)(t % 1000) < L.topPerMille)
					{
						Glow G;
						G.place = ON_TOP;
						G.cell = L.topCell;
						G.x = x, G.y = y, G.z = (float)hh;
						G.colour = L.floorColour;
						G.emit = L.topEmit;
						G.phase = unit(t >> 14);
						out.glows.push_back(G);
					}
				}
			return out;
		}

		// Height a shadow or a light ray meets at cell (x, y): the border outside the map casts nothing
		inline int blockerHeight(const Grid& g, int x, int y)
		{
			const int h = g.at(x, y);
			return h == decor::BORDER ? 0 : h;
		}

		// Sun shadow at a point at height z0: 0 lit, 1 fully shaded. Walks toward the sun while the ray is under the
		// tallest wall (5); a wall taller than the ray where it passes shades the point, softly at its top edge.
		inline float sunShadow(const Grid& g, const LookLight& L, float px, float py, float z0)
		{
			if (L.shadow <= 0 || L.sunRun <= 0)
				return 0;
			const float maxT = (5.0f - z0) * L.sunRun;
			float occ = 0;
			for (float t = 0.12f; t < maxT; t += 0.18f)
			{
				const float sx = px + L.sunX * t, sy = py + L.sunY * t;
				const int H = blockerHeight(g, (int)std::floor(sx), (int)std::floor(sy));
				const float z = z0 + t / L.sunRun;
				if ((float)H > z)
				{
					const float o = (H - z) * 4.0f;
					occ = o > occ ? (o > 1 ? 1 : o) : occ;
					if (occ >= 1)
						break;
				}
			}
			return occ;
		}

		// A light ray from a pool to a floor point gets through when no wall stands between them
		inline bool floorVisible(const Grid& g, float ax, float ay, float bx, float by)
		{
			const float dx = bx - ax, dy = by - ay;
			const float len = std::sqrt(dx * dx + dy * dy);
			const int steps = (int)(len / 0.25f);
			for (int i = 1; i < steps; ++i)
			{
				const float t = (float)i / steps;
				if (blockerHeight(g, (int)std::floor(ax + dx * t), (int)std::floor(ay + dy * t)) > 0)
					return false;
			}
			return true;
		}

		inline float shaftBand(const LookLight& L, float px, float py)
		{
			if (L.shafts <= 0)
				return 0;
			// bands across the sun direction, every 5.5 cells, a third of the period wide
			const float u = px * L.sunX + py * L.sunY;
			const float s = 0.5f + 0.5f * std::sin(u * 6.2831853f / 5.5f);
			const float b = (s - 0.62f) / 0.38f;
			return b <= 0 ? 0 : b * b * (3 - 2 * b);
		}

		// The light map: `texelsPerCell` texels per cell, RGB floats row by row from y = 0. A floor texel holds the light
		// on the floor; a wall texel the light on that wall's top.
		inline std::vector<float> bakeLight(const Grid& g, int look, const Lights& lights, int texelsPerCell)
		{
			const LookLight& L = LOOK_LIGHTS[look >= 0 && look < LOOK_COUNT ? look : LOOK_FALLBACK];
			const int T = texelsPerCell, W = g.w * T, H = g.h * T;
			std::vector<float> light((size_t)W * H * 3);
			for (int ty = 0; ty < H; ++ty)
				for (int tx = 0; tx < W; ++tx)
				{
					const float px = (tx + 0.5f) / T, py = (ty + 0.5f) / T;
					const int z0 = blockerHeight(g, tx / T, ty / T);
					const float shade = sunShadow(g, L, px, py, (float)z0);
					float v = L.ambient * (1 - L.shadow * shade);
					if (!z0)
						v += L.shafts * shaftBand(L, px, py) * (1 - shade);
					float* o = &light[((size_t)ty * W + tx) * 3];
					o[0] = v, o[1] = v, o[2] = v;
				}
			// light pools: floor only, blocked by walls
			for (const Glow& G : lights.glows)
			{
				if (G.pool <= 0 || G.poolRadius <= 0)
					continue;
				const int x0 = (int)std::floor((G.poolX - G.poolRadius) * T), x1 = (int)std::ceil((G.poolX + G.poolRadius) * T);
				const int y0 = (int)std::floor((G.poolY - G.poolRadius) * T), y1 = (int)std::ceil((G.poolY + G.poolRadius) * T);
				for (int ty = y0 < 0 ? 0 : y0; ty < (y1 > H ? H : y1); ++ty)
					for (int tx = x0 < 0 ? 0 : x0; tx < (x1 > W ? W : x1); ++tx)
					{
						if (blockerHeight(g, tx / T, ty / T))
							continue;
						const float px = (tx + 0.5f) / T, py = (ty + 0.5f) / T;
						const float dx = px - G.poolX, dy = py - G.poolY;
						const float d = std::sqrt(dx * dx + dy * dy) / G.poolRadius;
						if (d >= 1 || !floorVisible(g, G.poolX, G.poolY, px, py))
							continue;
						const float f = (1 - d) * (1 - d) * G.pool;
						float* o = &light[((size_t)ty * W + tx) * 3];
						o[0] += G.colour.r * f, o[1] += G.colour.g * f, o[2] += G.colour.b * f;
					}
			}
			const float tint[3] = {L.tint.r, L.tint.g, L.tint.b};
			for (size_t i = 0; i < light.size(); ++i)
			{
				const float v = light[i] * tint[i % 3];
				light[i] = v < 0 ? 0 : (v > MAX_LIGHT ? MAX_LIGHT : v);
			}
			return light;
		}

		// Glow sprite brightness at time t (seconds): a slow, small flicker so nothing flashes. Lava breathes, lamps
		// buzz a little.
		inline float flicker(const Glow& G, float t)
		{
			const float p = G.phase * 6.2831853f;
			const bool lava = G.cell == GC_FLOOR_A || G.cell == GC_FLOOR_B || G.cell == GC_FACE_VENT;
			const float slow = std::sin(t * (lava ? 0.9f : 2.3f) + p);
			const float fast = std::sin(t * (lava ? 2.1f : 7.7f) + p * 3.0f);
			return 0.84f + 0.10f * slow + 0.06f * slow * fast;
		}
	}
}

#endif
