/*
	Copyright 2012 bitHeads inc.

	This file is part of the BaboViolent 2 source code.

	The BaboViolent 2 source code is free software: you can redistribute it and/or 
	modify it under the terms of the GNU General Public License as published by the 
	Free Software Foundation, either version 3 of the License, or (at your option) 
	any later version.

	The BaboViolent 2 source code is distributed in the hope that it will be useful, 
	but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or 
	FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

	You should have received a copy of the GNU General Public License along with the 
	BaboViolent 2 source code. If not, see http://www.gnu.org/licenses/.
*/

#include "Map.h"
#include "MapThemes.h"
#include "Game.h"
#include "Console.h"
#include "SpawnOverlay.h"
#include "AssetRegistry.h"
#include "dkt_image.h"

#include <cmath>
#include <cstdio>
#include <vector>

#ifndef CONSOLE
#	ifdef RENDER_LAYER_TOGGLE
extern int renderToggle;
#	endif

//
// Affichage
//

void Map::buildAll()
{
	buildGround();
	buildShadow();
	buildWalls();
	buildLight();
	buildProps();
}

void Map::buildGround()
{
	if (groundMesh)
		delete groundMesh;

	CMaterial base(tex_dirt);
	CMaterial base_weather(tex_dirt, CMaterial::BLEND_ALPHA);
	CMaterial splat(tex_grass, CMaterial::BLEND_ALPHA);

	CMeshBuilder builder(base);

	//--- Yay splatting!
	if (gameVar.r_terrainSplater)
	{
		//--- Reflections on?
		if (gameVar.r_reflection && (weather == WEATHER_RAIN || bv2::themeLook(theme) == bv2::LOOK_WINTER_COMING))
		{
			//--- Use a blended version
			builder.bind(base_weather);
			builder.colour(1, 1, 1, .6f);
		}

		//--- Base texture
		buildGroundLayer(builder);

		//--- Splat: the floor over the dirt, the look's plates when it has them (ROBO-292)
		if (hasFloorPieces())
			buildGroundPieces(builder, true);
		else
		{
			builder.bind(splat);
			buildGroundLayer(builder, true);
		}
	}
	else if (hasFloorPieces())
		buildGroundPieces(builder, false);
	else
	{
		//--- No splatting, just render splat texture
		builder.bind(splat);
		buildGroundLayer(builder);
	}

	groundMesh = builder.compile();
}

void Map::buildGroundLayer(CMeshBuilder& builder, bool splat)
{
	for (int j = 0; j < size[1]; ++j)
	{
		for (int i = 0; i < size[0]; ++i)
		{
			float x = static_cast<float>(i);
			float y = static_cast<float>(j);

			if (splat)
				builder.colour(1, 1, 1, 1 - cells[j * size[0] + i].splater[0]);
			builder.vertex(x, y + 1, 0, (float)(x) * .5f, (float)(y + 1) * .5f);

			if (splat)
				builder.colour(1, 1, 1, 1 - cells[j * size[0] + i].splater[1]);
			builder.vertex(x, y, 0, (float)(x) * .5f, (float)(y) * .5f);

			if (splat)
				builder.colour(1, 1, 1, 1 - cells[j * size[0] + i].splater[2]);
			builder.vertex(x + 1, y, 0, (float)(x + 1) * .5f, (float)(y) * .5f);

			if (splat)
				builder.colour(1, 1, 1, 1 - cells[j * size[0] + i].splater[2]);
			builder.vertex(x + 1, y, 0, (float)(x + 1) * .5f, (float)(y) * .5f);

			if (splat)
				builder.colour(1, 1, 1, 1 - cells[j * size[0] + i].splater[3]);
			builder.vertex(x + 1, y + 1, 0, (float)(x + 1) * .5f, (float)(y + 1) * .5f);

			if (splat)
				builder.colour(1, 1, 1, 1 - cells[j * size[0] + i].splater[0]);
			builder.vertex(x, y + 1, 0, (float)(x) * .5f, (float)(y + 1) * .5f);
		}
	}
}

void Map::buildShadow()
{
	if (shadowMesh)
		delete shadowMesh;

	CMaterial shadow(CMaterial::no_texture, CMaterial::BLEND_ALPHA, true);

	CMeshBuilder builder(shadow);

	int i, j;

	for (j = 1; j < size[1]; ++j)
	{
		for (i = 0; i < size[0] - 1; ++i)
		{
			if (!cells[j * size[0] + i].passable)
			{
				if (cells[(j - 1) * size[0] + i].passable)
				{
					builder.colour(0, 0, 0, .7f);

					builder.vertex((float)i + 1, (float)j, 0);
					builder.vertex((float)i, (float)j, 0);
					builder.colour(0, 0, 0, .0f);
					builder.vertex((float)i + 1, (float)j - 1, 0);

					builder.vertex((float)i + 1, (float)j - 1, 0);
					builder.vertex((float)i + 2.0f, (float)j - 1, 0);
					builder.colour(0, 0, 0, .7f);
					builder.vertex((float)i + 1, (float)j, 0);
				}

				if (cells[(j)*size[0] + i + 1].passable)
				{
					builder.colour(0, 0, 0, .7f);
					builder.vertex((float)i + 1, (float)j + 1, 0);
					builder.vertex((float)i + 1, (float)j, 0);
					builder.colour(0, 0, 0, .0f);
					builder.vertex((float)i + 2.0f, (float)j - 1, 0);

					builder.vertex((float)i + 2.0f, (float)j - 1, 0);
					builder.vertex((float)i + 2.0f, (float)j, 0);
					builder.colour(0, 0, 0, .7f);
					builder.vertex((float)i + 1, (float)j + 1, 0);
				}
			}
		}
	}

	shadowMesh = builder.compile();
}

void Map::buildWalls()
{
	if (wallMesh)
		delete wallMesh;

	CMaterial wall(tex_wall, CMaterial::BLEND_NONE, true);
	CMeshBuilder builder(wall);

	if (hasWallPieces())
	{
		buildWallPieces(builder);
		wallMesh = builder.compile();
		return;
	}

	int i, j, h;
	for (j = 0; j < size[1]; ++j)
	{
		for (i = 0; i < size[0]; ++i)
		{
			if (!cells[j * size[0] + i].passable)
			{
				h = cells[j * size[0] + i].height;
				buildWallBlock(builder, i, j, h);
			}
		}
	}

	wallMesh = builder.compile();
}

void Map::buildWallBlock(CMeshBuilder& builder, int x, int y, int h)
{ //since this calls renderWallSide, it would also require that opengl be set to render quads
	float fx = static_cast<float>(x);
	float fy = static_cast<float>(y);
	float fh = static_cast<float>(h);

	//the block's corners...
	float corner000[3] = {fx, fy, 0};
	float corner001[3] = {fx, fy, fh};
	float corner010[3] = {fx, fy + 1, 0};
	float corner011[3] = {fx, fy + 1, fh};
	float corner100[3] = {fx + 1, fy, 0};
	float corner101[3] = {fx + 1, fy, fh};
	float corner110[3] = {fx + 1, fy + 1, 0};
	float corner111[3] = {fx + 1, fy + 1, fh};

	float shadowL = 1.0f;
	float shadowR = 1.0f;
	float shadowT = 1.0f;
	float shadowB = 1.0f;
	if (gameVar.r_shadowQuality > 0)
	{
		shadowL = 0.8f;
		shadowR = 0.4f;
		shadowT = 0.7f;
		shadowB = 0.35f;
	}

	map_cell* cell_top = (y + 1 < size[1] ? &cells[(y + 1) * size[0] + x] : 0);
	map_cell* cell_left = (x - 1 >= 0 ? &cells[y * size[0] + x - 1] : 0);
	map_cell* cell_diag = y + 1 < size[1] && x - 1 >= 0 ? &cells[(y + 1) * size[0] + x - 1] : 0;
	bool bTop = cell_top && !cell_top->passable ? cell_top->height > cells[y * size[0] + x].height : false;
	bool bLeft = cell_left && !cell_left->passable ? cell_left->height > cells[y * size[0] + x].height : false;
	bool bDiag = cell_diag && !cell_diag->passable ? cell_diag->height > cells[y * size[0] + x].height : false;

	//top of wall
	buildWallTop(builder, corner001, corner101, corner111, corner011, bTop, bLeft, bDiag);

	//bottom wall side if visible
	if (y != 0 && (cells[(y - 1) * size[0] + x].passable || cells[(y - 1) * size[0] + x].height < h))
		buildWallSide(builder, corner000, corner100, corner101, corner001, shadowB, fh);

	//right wall side if visible
	if (x < size[0] - 1 && (cells[y * size[0] + (x + 1)].passable || cells[y * size[0] + (x + 1)].height < h))
		buildWallSide(builder, corner100, corner110, corner111, corner101, shadowR, fh);

	//top wall side if visible
	if (y < size[1] - 1 && (cells[(y + 1) * size[0] + x].passable || cells[(y + 1) * size[0] + x].height < h))
		buildWallSide(builder, corner110, corner010, corner011, corner111, shadowT, fh);

	//left wall side if visible
	if (x != 0 && (cells[y * size[0] + (x - 1)].passable || cells[y * size[0] + (x - 1)].height < h))
		buildWallSide(builder, corner010, corner000, corner001, corner011, shadowL, fh);
}

void Map::buildWallTop(CMeshBuilder& builder, float* vert1, float* vert2, float* vert3, float* vert4, bool top, bool left, bool diag)
{ //I don't think this will work if opengl isn't set to render quads before it's called
	float s = 0.4f;
	builder.colour(1, 1, 1);

	if (left || diag)
		builder.colour(s, s, s);
	builder.vertex(vert4[0], vert4[1], vert4[2], 0, 1);
	if (!left && diag)
		builder.colour(1, 1, 1);
	builder.vertex(vert1[0], vert1[1], vert1[2], 0, 0);
	builder.colour(1, 1, 1);
	builder.vertex(vert2[0], vert2[1], vert2[2], 1, 0);

	if (top)
		builder.colour(s, s, s);
	builder.vertex(vert3[0], vert3[1], vert3[2], 1, 1);
	if (!top && diag)
		builder.colour(s, s, s);
	builder.vertex(vert4[0], vert4[1], vert4[2], 0, 1);
	builder.colour(1, 1, 1);
	builder.vertex(vert2[0], vert2[1], vert2[2], 1, 0);
}

void Map::buildWallSide(CMeshBuilder& builder, float* vert1, float* vert2, float* vert3, float* vert4, float brightness, float h)
{ //I don't think this will work if opengl isn't set to render quads before it's called
	builder.colour(brightness, brightness, brightness);

	builder.vertex(vert4[0], vert4[1], vert4[2], 0, h);
	builder.vertex(vert1[0], vert1[1], vert1[2], 0, 0);
	builder.vertex(vert2[0], vert2[1], vert2[2], 1, 0);

	builder.vertex(vert3[0], vert3[1], vert3[2], 1, h);
	builder.vertex(vert4[0], vert4[1], vert4[2], 0, h);
	builder.vertex(vert2[0], vert2[1], vert2[2], 1, 0);
}

//
// ROBO-292, ROBO-293: the floor and walls from the look's map pieces. MapDecor.h picks the pieces; this part only
// turns the picks into quads. Piece contract: rv2-docs map-art-round-a HANDOFF-MAPA.md.
//

namespace
{
	using namespace bv2::decor;

	// A quad as two triangles, corners counter-clockwise from bottom-left (the old wall code's winding)
	void quad(CMeshBuilder& b, const float p[4][3], const float uv[4][2], const float shade[4], float alpha[4] = 0)
	{
		static const int order[6] = {3, 0, 1, 2, 3, 1};
		for (int i : order)
		{
			b.colour(shade[i], shade[i], shade[i], alpha ? alpha[i] : 1.0f);
			b.vertex(p[i][0], p[i][1], p[i][2], uv[i][0], uv[i][1]);
		}
	}

	// uv of a point (u, v) in a cell for atlas cell `cell` (4 x 4, top row first) turned `rot` quarter turns
	void atlasUV(int cell, int rot, float u, float v, float out[2])
	{
		rotateUV(u, v, rot);
		out[0] = ((cell & 3) + u) * 0.25f;
		out[1] = 1.0f - ((cell >> 2) + 1 - v) * 0.25f; // PNG rows load bottom first: the top row is v near 1
	}

	// Ends of wall face f (south, east, north, west) of cell (x, y), left then right as one stands in front of it
	void faceEnds(int f, float x, float y, float left[2], float right[2])
	{
		static const float L[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
		static const float R[4][2] = {{1, 0}, {1, 1}, {0, 1}, {0, 0}};
		left[0] = x + L[f][0], left[1] = y + L[f][1];
		right[0] = x + R[f][0], right[1] = y + R[f][1];
	}

	// One band of wall face f from height za to zb, u from u0 (left) to u1, v from va to vb, pushed `out` off the face
	void faceBand(CMeshBuilder& b, int f, int x, int y, float za, float zb, float u0, float u1, float va, float vb,
				  float shade, float out = 0)
	{
		float l[2], r[2];
		faceEnds(f, (float)x, (float)y, l, r);
		const float ox = DIR_X[f] * out, oy = DIR_Y[f] * out;
		const float p[4][3] = {{l[0] + ox, l[1] + oy, za}, {r[0] + ox, r[1] + oy, za}, {r[0] + ox, r[1] + oy, zb}, {l[0] + ox, l[1] + oy, zb}};
		const float uv[4][2] = {{u0, va}, {u1, va}, {u1, vb}, {u0, vb}};
		const float s[4] = {shade, shade, shade, shade};
		quad(b, p, uv, s);
	}

	bool readable(const char* path)
	{
		FILE* f = path ? fopen(path, "rb") : 0;
		if (f)
			fclose(f);
		return f != 0;
	}
}

void Map::loadMapPieces(const char* lookFolder)
{
	deleteMapPieces();
	int loaded = 0;
	for (int i = 0; i < bv2::PIECE_COUNT; ++i)
	{
		char* path = bv2::assetPath(bv2::themeTextureId(lookFolder, bv2::MAP_PIECES[i]).c_str());
		// a pack without the piece (older packs, the base pack) leaves 0 quietly: the old floor and walls draw
		if (readable(path))
			tex_piece[i] = dktCreateTextureFromFile(path, DKT_FILTER_BILINEAR);
		loaded += tex_piece[i] != 0;
	}
	// one line per map load; the art-pack autotest waits for it per look (tests/autotest/art-pack-looks.txt, ROBO-302)
	console->add(CString("Map look %s: %d of %d map pieces", lookFolder, loaded, (int)bv2::PIECE_COUNT));

	// ROBO-295: the look's glow sprites, where the pack has them (no placeholder: a blob with no lamp drawn reads as a
	// floating spot); the round B particles where the pack has them
	char* glowPath = bv2::assetPath(bv2::themeTextureId(lookFolder, bv2::light::GLOW_SPRITES).c_str());
	glowAtlas = readable(glowPath);
	if (glowAtlas)
	{
		tex_glow = dktCreateTextureFromFile(glowPath, DKT_FILTER_BILINEAR);
		glBindTexture(GL_TEXTURE_2D, tex_glow);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	}
	// ROBO-296: the look's wall-top props, where the pack has them
	char* propsPath = bv2::assetPath(bv2::themeTextureId(lookFolder, bv2::props::WALL_PROPS).c_str());
	if (readable(propsPath))
	{
		// fit the end caps onto the runs from the art itself, before the texture call reuses assetPath's buffer
		for (bv2::props::CellFit& f : propFit)
			f = bv2::props::CellFit();
		bv2::DecodedImage art;
		if (bv2::decodeImageFile(propsPath, art) && art.bytesPerPixel == 4 && art.width == art.height && art.width >= 32)
		{
			const int cellPx = art.width / 4;
			bv2::props::fitRuns(cellPx, [&](int cell, int x, int y)
								{
									// rows run bottom to top; atlas row 0 is the top one
									const int row = art.height - ((cell >> 2) + 1) * cellPx + y, col = (cell & 3) * cellPx + x;
									return (int)art.pixels[((size_t)row * art.width + col) * 4 + 3]; }, propFit);
		}
		tex_props = dktCreateTextureFromFile(propsPath, DKT_FILTER_BILINEAR);
		glBindTexture(GL_TEXTURE_2D, tex_props);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	}
	for (int i = 0; i < bv2::light::EFFECT_COUNT; ++i)
	{
		char* path = bv2::assetPath(bv2::light::EFFECT_TEXTURES[i]);
		if (readable(path))
			tex_effect[i] = dktCreateTextureFromFile(path, DKT_FILTER_LINEAR);
	}
}

void Map::deleteMapPieces()
{
	for (unsigned int& t : tex_piece)
		if (t)
			dktDeleteTexture(&t);
	if (tex_floorAO)
		dktDeleteTexture(&tex_floorAO);
	for (unsigned int* t : {&tex_light, &tex_glow, &tex_props})
		if (*t)
			dktDeleteTexture(t);
	for (unsigned int& t : tex_effect)
		if (t)
			dktDeleteTexture(&t);
	glowAtlas = false;
}

bool Map::hasFloorPieces() const
{
	return tex_piece[bv2::PIECE_FLOOR_PLATE_0] != 0;
}

bool Map::hasWallPieces() const
{
	static const int needed[] = {bv2::PIECE_TOP_FILL_A, bv2::PIECE_TOP_EDGE, bv2::PIECE_TOP_CORNER_OUT, bv2::PIECE_TOP_CORNER_IN,
								 bv2::PIECE_SIDE_PLAIN};
	for (int n : needed)
		if (!tex_piece[n])
			return false;
	return true;
}

bv2::decor::Grid Map::decorGrid() const
{
	Grid g;
	g.w = size[0];
	g.h = size[1];
	g.heights.resize((size_t)size[0] * (size_t)size[1]);
	for (size_t i = 0; i < g.heights.size(); ++i)
		g.heights[i] = cells[i].passable ? 0 : (cells[i].height > 0 ? cells[i].height : 1);
	return g;
}

void Map::buildGroundPieces(CMeshBuilder& builder, bool splat)
{
	const Grid g = decorGrid();

	// the plates the look has, in id order (a dropped variant leaves no gap)
	unsigned int plates[bv2::FLOOR_PLATE_COUNT];
	int plateCount = 0;
	for (int i = 0; i < bv2::FLOOR_PLATE_COUNT; ++i)
		if (tex_piece[bv2::PIECE_FLOOR_PLATE_0 + i])
			plates[plateCount++] = tex_piece[bv2::PIECE_FLOOR_PLATE_0 + i];

	static const float corner[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
	static const int splatIndex[4] = {1, 2, 3, 0}; // splater[] order of those corners (buildGroundLayer)
	const float white[4] = {1, 1, 1, 1};
	std::vector<FloorPick> picks((size_t)g.w * (size_t)g.h);
	for (int j = 0; j < g.h; ++j)
		for (int i = 0; i < g.w; ++i)
		{
			if (g.at(i, j))
				continue;
			const FloorPick& f = picks[(size_t)j * g.w + i] = pickFloor(g, i, j, plateCount);
			builder.bind(CMaterial(plates[f.plate], splat ? CMaterial::BLEND_ALPHA : CMaterial::BLEND_NONE, true));
			float p[4][3], uv[4][2], alpha[4];
			for (int k = 0; k < 4; ++k)
			{
				p[k][0] = i + corner[k][0], p[k][1] = j + corner[k][1], p[k][2] = 0;
				uv[k][0] = corner[k][0], uv[k][1] = corner[k][1];
				rotateUV(uv[k][0], uv[k][1], f.rot);
				alpha[k] = splat ? 1 - cells[j * size[0] + i].splater[splatIndex[k]] : 1;
			}
			quad(builder, p, uv, white, alpha);
		}

	// decals over every plate, then the contact shadow over both
	if (tex_piece[bv2::PIECE_FLOOR_DECALS])
	{
		builder.bind(CMaterial(tex_piece[bv2::PIECE_FLOOR_DECALS], CMaterial::BLEND_ALPHA, true));
		for (int j = 0; j < g.h; ++j)
			for (int i = 0; i < g.w; ++i)
			{
				if (g.at(i, j))
					continue;
				for (const Decal& d : picks[(size_t)j * g.w + i].decals)
				{
					if (d.cell < 0)
						continue;
					float p[4][3], uv[4][2];
					for (int k = 0; k < 4; ++k)
					{
						p[k][0] = i + corner[k][0], p[k][1] = j + corner[k][1], p[k][2] = 0;
						atlasUV(d.cell, d.rot, corner[k][0], corner[k][1], uv[k]);
					}
					quad(builder, p, uv, white);
				}
			}
	}
	buildFloorAO(builder, g);
}

void Map::bakeFloorAO(const Grid& g, int T, int tw, int th)
{
	std::vector<unsigned char> data((size_t)tw * th * 4, 0);
	for (int y = 0; y < g.h * T; ++y)
		for (int x = 0; x < g.w * T; ++x)
		{
			const int cx = x / T, cy = y / T;
			// under a wall: as dark as the floor right at it, so filtering doesn't lighten the line along the wall
			const float ao = g.at(cx, cy) ? 0.58f : floorAO(g, cx, cy, (x % T + 0.5f) / T, (y % T + 0.5f) / T);
			data[((size_t)y * tw + x) * 4 + 3] = (unsigned char)((1.0f - ao) * 255.0f + 0.5f);
		}
	dktCreateTextureFromBuffer(&tex_floorAO, data.data(), tw, th, 4, DKT_FILTER_LINEAR);
	glBindTexture(GL_TEXTURE_2D, tex_floorAO);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

void Map::buildFloorAO(CMeshBuilder& builder, const Grid& g)
{
	// 8 texels a cell in a power-of-two texture, black with the shadow in alpha, one quad over the map
	const int T = 8;
	int tw = 1, th = 1;
	while (tw < g.w * T)
		tw <<= 1;
	while (th < g.h * T)
		th <<= 1;
	// rebake when the walls change; the map size only changes with a reload, which deletes tex_floorAO
	if (!tex_floorAO || floorAOHeights != g.heights)
	{
		floorAOHeights = g.heights;
		bakeFloorAO(g, T, tw, th);
	}

	builder.bind(CMaterial(tex_floorAO, CMaterial::BLEND_ALPHA, true));
	const float u1 = (float)(g.w * T) / tw, v1 = (float)(g.h * T) / th;
	const float p[4][3] = {{0, 0, 0}, {(float)g.w, 0, 0}, {(float)g.w, (float)g.h, 0}, {0, (float)g.h, 0}};
	const float uv[4][2] = {{0, 0}, {u1, 0}, {u1, v1}, {0, v1}};
	const float white[4] = {1, 1, 1, 1};
	quad(builder, p, uv, white);
}

void Map::buildWallPieces(CMeshBuilder& builder)
{
	const Grid g = decorGrid();
	auto tex = [&](int piece, int fallback)
	{ return tex_piece[piece] ? tex_piece[piece] : tex_piece[fallback]; };

	// sides darkened by direction as before (south, east, north, west)
	float faceShade[4] = {1, 1, 1, 1};
	if (gameVar.r_shadowQuality > 0)
	{
		faceShade[0] = 0.35f;
		faceShade[1] = 0.4f;
		faceShade[2] = 0.7f;
		faceShade[3] = 0.8f;
	}
	const bool trims = tex_piece[bv2::PIECE_TRIM_LIP] && tex_piece[bv2::PIECE_TRIM_BASE];
	const float TRIM = 0.25f; // a trim strip is a quarter unit tall
	std::vector<WallPick> picks((size_t)g.w * (size_t)g.h);

	for (int j = 0; j < g.h; ++j)
		for (int i = 0; i < g.w; ++i)
		{
			const int hh = g.at(i, j);
			if (!hh)
				continue;
			const WallPick& w = picks[(size_t)j * g.w + i] = pickWall(g, i, j);
			const float z = (float)hh;

			// top: taller walls to the left, above or diagonally darken it, as the old top did
			auto taller = [&](int dx, int dy)
			{
				const int n = g.at(i + dx, j + dy);
				return n != BORDER && n > hh;
			};
			const float s = 0.4f;
			const bool tl = taller(-1, 0), tt = taller(0, 1), td = taller(-1, 1);
			const float cs[4] = {tl ? s : 1, 1, tt ? s : 1, tl || tt || td ? s : 1}; // BL, BR, TR, TL
			auto shadeAt = [&](float u, float v)
			{
				return (cs[0] * (1 - u) + cs[1] * u) * (1 - v) + (cs[3] * (1 - u) + cs[2] * u) * v;
			};
			const unsigned int baseTex = w.base == BASE_PILLAR	 ? tex(bv2::PIECE_TOP_PILLAR, bv2::PIECE_TOP_FILL_A)
										 : w.base == BASE_FILL_B ? tex(bv2::PIECE_TOP_FILL_B, bv2::PIECE_TOP_FILL_A)
																 : tex_piece[bv2::PIECE_TOP_FILL_A];
			static const int pieceTex[4] = {-1, bv2::PIECE_TOP_EDGE, bv2::PIECE_TOP_CORNER_OUT, bv2::PIECE_TOP_CORNER_IN};
			bool anyEdge = false;
			for (int q = 0; q < 4; ++q)
			{
				const Quarter& Q = w.quarters[q];
				anyEdge = anyEdge || Q.piece != TOP_FILL;
				builder.bind(CMaterial(Q.piece == TOP_FILL ? baseTex : tex_piece[pieceTex[Q.piece]], CMaterial::BLEND_NONE, true));
				const float qu = (q == 1 || q == 2) ? 0.5f : 0.0f, qv = q >= 2 ? 0.5f : 0.0f;
				const float c[4][2] = {{qu, qv}, {qu + 0.5f, qv}, {qu + 0.5f, qv + 0.5f}, {qu, qv + 0.5f}};
				float p[4][3], uv[4][2], sh[4];
				for (int k = 0; k < 4; ++k)
				{
					p[k][0] = i + c[k][0], p[k][1] = j + c[k][1], p[k][2] = z;
					uv[k][0] = c[k][0], uv[k][1] = c[k][1];
					rotateUV(uv[k][0], uv[k][1], Q.rot);
					sh[k] = shadeAt(c[k][0], c[k][1]);
				}
				quad(builder, p, uv, sh);
			}
			// a pillar head on a wall with rims: the head over everything but the rims, a hair above the top
			if (w.base == BASE_PILLAR && anyEdge && tex_piece[bv2::PIECE_TOP_PILLAR])
			{
				builder.bind(CMaterial(tex_piece[bv2::PIECE_TOP_PILLAR], CMaterial::BLEND_NONE, true));
				const float RIM = 0.125f;
				const float u0 = g.at(i - 1, j) < hh ? RIM : 0, u1 = g.at(i + 1, j) < hh ? 1 - RIM : 1;
				const float v0 = g.at(i, j - 1) < hh ? RIM : 0, v1 = g.at(i, j + 1) < hh ? 1 - RIM : 1;
				const float c[4][2] = {{u0, v0}, {u1, v0}, {u1, v1}, {u0, v1}};
				float p[4][3], uv[4][2], sh[4];
				for (int k = 0; k < 4; ++k)
				{
					p[k][0] = i + c[k][0], p[k][1] = j + c[k][1], p[k][2] = z + 0.004f;
					uv[k][0] = c[k][0], uv[k][1] = c[k][1];
					sh[k] = shadeAt(c[k][0], c[k][1]);
				}
				quad(builder, p, uv, sh);
			}

			// sides: base trim, the side repeated up the wall, top lip
			for (int f = 0; f < 4; ++f)
			{
				const Face& F = w.faces[f];
				if (!F.visible)
					continue;
				const float u0 = F.mirror ? 1.0f : 0.0f, u1 = F.mirror ? 0.0f : 1.0f;
				const float z0 = (float)F.z0;
				builder.bind(CMaterial(tex(bv2::PIECE_SIDE_PLAIN + F.piece, bv2::PIECE_SIDE_PLAIN), CMaterial::BLEND_NONE, true));
				if (!trims)
				{
					faceBand(builder, f, i, j, z0, z, u0, u1, 0, z - z0, faceShade[f]);
					continue;
				}
				faceBand(builder, f, i, j, z0 + TRIM, z - TRIM, u0, u1, TRIM, z - z0 - TRIM, faceShade[f]);
				builder.bind(CMaterial(F.baseBuried ? tex(bv2::PIECE_TRIM_BASE_BURIED, bv2::PIECE_TRIM_BASE) : tex_piece[bv2::PIECE_TRIM_BASE],
									   CMaterial::BLEND_NONE, true));
				faceBand(builder, f, i, j, z0, z0 + TRIM, 0, 1, 0, 1, faceShade[f]);
				builder.bind(CMaterial(F.lipWorn ? tex(bv2::PIECE_TRIM_LIP_WORN, bv2::PIECE_TRIM_LIP) : tex_piece[bv2::PIECE_TRIM_LIP],
									   CMaterial::BLEND_NONE, true));
				faceBand(builder, f, i, j, z - TRIM, z, 0, 1, 0, 1, faceShade[f]);
			}
		}

	// wall decals last: blended over the opaque pieces, a hair off the face
	if (!tex_piece[bv2::PIECE_WALL_DECALS])
		return;
	builder.bind(CMaterial(tex_piece[bv2::PIECE_WALL_DECALS], CMaterial::BLEND_ALPHA, true));
	const float LIFT = 0.004f; // not OUT: a Windows header macro
	for (int j = 0; j < g.h; ++j)
		for (int i = 0; i < g.w; ++i)
		{
			if (!g.at(i, j))
				continue;
			const WallPick& w = picks[(size_t)j * g.w + i];
			for (int f = 0; f < 4; ++f)
			{
				const Face& F = w.faces[f];
				if (!F.visible)
					continue;
				const int cellsToDraw[2] = {F.grime ? WALL_DECAL_GRIME : -1, F.decal.cell};
				const float levels[2] = {0, (float)F.decal.level};
				for (int n = 0; n < 2; ++n)
				{
					if (cellsToDraw[n] < 0)
						continue;
					float a[2], b[2];
					atlasUV(cellsToDraw[n], 0, 0, 0, a);
					atlasUV(cellsToDraw[n], 0, 1, 1, b);
					const float za = F.z0 + levels[n];
					faceBand(builder, f, i, j, za, za + 1, a[0], b[0], a[1], b[1], faceShade[f], LIFT);
				}
			}
		}
}

// ROBO-295: map lighting (MapLight.h, ADR ROBO-289 decision 4). The light map is baked once per wall layout and laid over
// the floor and the walls with a modulate 2x blend; the glows are redrawn every frame with a slow flicker.

bool Map::lightingOn() const
{
	return gameVar.r_mapLighting && tex_light != 0;
}

int Map::mapLook() const
{
	return bv2::themeLook(gameVar.cl_grassTextureForAllMaps ? THEME_GRASS : theme);
}

namespace
{
	// Light map texture coordinates of a point on the map plane
	void lightUV(float x, float y, int T, int tw, int th, float out[2])
	{
		out[0] = x * T / tw;
		out[1] = y * T / th;
	}
}

void Map::buildLight()
{
	delete lightFloorMesh;
	delete lightWallMesh;
	lightFloorMesh = lightWallMesh = 0;
	// only over the new map pieces: a pack without them (older packs, the base pack, CI) draws the old look, unlit
	if (isServer || !hasFloorPieces())
	{
		if (tex_light)
			dktDeleteTexture(&tex_light);
		lights = bv2::light::Lights();
		emitTimers.clear();
		return;
	}

	const Grid g = decorGrid();
	const int T = 4; // light changes slowly: 4 texels a cell, filtered
	int tw = 1, th = 1;
	while (tw < g.w * T)
		tw <<= 1;
	while (th < g.h * T)
		th <<= 1;
	// rebake when the walls change; a reload or a look change deletes tex_light
	if (!tex_light || lightHeights != g.heights || lightTexW != tw || lightTexH != th)
	{
		lightHeights = g.heights;
		lightTexW = tw, lightTexH = th;
		const int look = mapLook();
		lights = bv2::light::placeLights(g, look, glowAtlas);
		emitTimers.assign(lights.glows.size() + lights.emitters.size(), 0.0f);
		for (size_t i = 0; i < emitTimers.size(); ++i)
			emitTimers[i] = i < lights.glows.size() ? lights.glows[i].phase : lights.emitters[i - lights.glows.size()].phase;
		const std::vector<float> light = bv2::light::bakeLight(g, look, lights, T);
		// stored halved for the 2x blend; outside the map stays neutral
		std::vector<unsigned char> data((size_t)tw * th * 4, 128);
		for (int y = 0; y < g.h * T; ++y)
			for (int x = 0; x < g.w * T; ++x)
				for (int c = 0; c < 3; ++c)
					data[((size_t)y * tw + x) * 4 + c] = (unsigned char)(light[((size_t)y * g.w * T + x) * 3 + c] * 127.5f + 0.5f);
		if (tex_light)
			dktDeleteTexture(&tex_light);
		dktCreateTextureFromBuffer(&tex_light, data.data(), tw, th, 4, DKT_FILTER_LINEAR);
		glBindTexture(GL_TEXTURE_2D, tex_light);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	}

	const CMaterial lit(tex_light, CMaterial::BLEND_MODULATE2X, true);
	const float white[4] = {1, 1, 1, 1};
	{
		CMeshBuilder b(lit);
		const float p[4][3] = {{0, 0, 0}, {(float)g.w, 0, 0}, {(float)g.w, (float)g.h, 0}, {0, (float)g.h, 0}};
		float uv[4][2];
		for (int k = 0; k < 4; ++k)
			lightUV(p[k][0], p[k][1], T, tw, th, uv[k]);
		quad(b, p, uv, white);
		lightFloorMesh = b.compile();
	}

	// walls: the top takes the light of its own texels; a face runs from the light on the floor (or lower wall) in front
	// of it at the bottom to the light on its own top at the top. Lifted off the art like the wall decals.
	CMeshBuilder b(lit);
	const float LIFT = 0.006f;
	const float half = 0.5f / T; // half a texel: sample just in front of a face, or just inside the top
	for (int j = 0; j < g.h; ++j)
		for (int i = 0; i < g.w; ++i)
		{
			const int hh = g.at(i, j);
			if (!hh)
				continue;
			const float z = (float)hh;
			{
				const float p[4][3] = {{(float)i, (float)j, z + LIFT}, {i + 1.0f, (float)j, z + LIFT}, {i + 1.0f, j + 1.0f, z + LIFT}, {(float)i, j + 1.0f, z + LIFT}};
				float uv[4][2];
				for (int k = 0; k < 4; ++k)
					lightUV(p[k][0], p[k][1], T, tw, th, uv[k]);
				quad(b, p, uv, white);
			}
			for (int f = 0; f < 4; ++f)
			{
				const int front = g.at(i + DIR_X[f], j + DIR_Y[f]);
				if (front >= hh)
					continue;
				float l[2], r[2];
				faceEnds(f, (float)i, (float)j, l, r);
				const float ox = DIR_X[f] * LIFT, oy = DIR_Y[f] * LIFT;
				const float z0 = (float)front;
				const float p[4][3] = {{l[0] + ox, l[1] + oy, z0}, {r[0] + ox, r[1] + oy, z0}, {r[0] + ox, r[1] + oy, z}, {l[0] + ox, l[1] + oy, z}};
				float uv[4][2];
				// along the face, a hair inside the ends so a corner doesn't pick up the next cell's light
				const float in = 0.02f;
				const float lx = l[0] + (r[0] - l[0]) * in, ly = l[1] + (r[1] - l[1]) * in;
				const float rx = r[0] + (l[0] - r[0]) * in, ry = r[1] + (l[1] - r[1]) * in;
				lightUV(lx + DIR_X[f] * half, ly + DIR_Y[f] * half, T, tw, th, uv[0]);
				lightUV(rx + DIR_X[f] * half, ry + DIR_Y[f] * half, T, tw, th, uv[1]);
				lightUV(rx - DIR_X[f] * half, ry - DIR_Y[f] * half, T, tw, th, uv[2]);
				lightUV(lx - DIR_X[f] * half, ly - DIR_Y[f] * half, T, tw, th, uv[3]);
				quad(b, p, uv, white);
			}
		}
	lightWallMesh = b.compile();
}

void Map::renderLightFloor()
{
	if (lightingOn() && lightFloorMesh)
		lightFloorMesh->render();
}

void Map::renderLightWalls()
{
	if (!lightingOn() || !lightWallMesh)
		return;
	glPushAttrib(GL_DEPTH_BUFFER_BIT);
	glDepthMask(GL_FALSE);
	glDepthFunc(GL_LEQUAL);
	lightWallMesh->render();
	glPopAttrib();
}

namespace
{
	// A flat glow quad: corners in counter-clockwise order from the art's bottom-left
	void glowQuad(int cell, int rot, const float p[4][3])
	{
		static const float corner[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
		for (int k = 0; k < 4; ++k)
		{
			float uv[2];
			atlasUV(cell, rot, corner[k][0], corner[k][1], uv);
			glTexCoord2f(uv[0], uv[1]);
			glVertex3f(p[k][0], p[k][1], p[k][2]);
		}
	}
}

void Map::renderGlows()
{
	// without the look's glow_sprites art there is no lamp, vent or screen to draw, and a placeholder blob reads as a
	// floating spot (owner playtest): the wall and top glows' baked pools carry the light until the round B art lands
	if (!lightingOn() || !glowAtlas || lights.glows.empty())
		return;
	using namespace bv2::light;
	const LookLight& L = LOOK_LIGHTS[mapLook()];

	glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT);
	glDepthMask(GL_FALSE);
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LEQUAL);
	glDisable(GL_LIGHTING);
	glDisable(GL_CULL_FACE);
	glEnable(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D, tex_glow);
	glEnable(GL_BLEND);
	glBlendFunc(GL_ONE, GL_ONE); // light on black: black adds nothing

	glBegin(GL_QUADS);
	for (const Glow& G : lights.glows)
	{
		const float k = L.glowStrength * flicker(G, lightTime);
		glColor3f(G.colour.r * k, G.colour.g * k, G.colour.b * k);
		if (G.place == ON_FLOOR)
		{
			const float s = 1.3f, x0 = G.x + 0.5f - s / 2, y0 = G.y + 0.5f - s / 2, zz = 0.01f;
			const float p[4][3] = {{x0, y0, zz}, {x0 + s, y0, zz}, {x0 + s, y0 + s, zz}, {x0, y0 + s, zz}};
			glowQuad(G.cell, G.rot, p);
		}
		else if (G.place == ON_TOP)
		{
			const float s = 0.6f, x0 = G.x + 0.5f - s / 2, y0 = G.y + 0.5f - s / 2, zz = G.z + 0.012f;
			const float p[4][3] = {{x0, y0, zz}, {x0 + s, y0, zz}, {x0 + s, y0 + s, zz}, {x0, y0 + s, zz}};
			glowQuad(G.cell, 0, p);
		}
		else
		{
			// on the face: a band 0.7 wide and tall in the middle of its unit, a hair off the wall
			float l[2], r[2];
			faceEnds(G.face, (float)G.x, (float)G.y, l, r);
			const float ox = DIR_X[G.face] * 0.01f, oy = DIR_Y[G.face] * 0.01f, a = 0.15f, bnd = 0.85f;
			const float ax = l[0] + (r[0] - l[0]) * a + ox, ay = l[1] + (r[1] - l[1]) * a + oy;
			const float bx = l[0] + (r[0] - l[0]) * bnd + ox, by = l[1] + (r[1] - l[1]) * bnd + oy;
			const float p[4][3] = {{ax, ay, G.z + a}, {bx, by, G.z + a}, {bx, by, G.z + bnd}, {ax, ay, G.z + bnd}};
			glowQuad(G.cell, 0, p);
			// and its spill on the floor cell in front, the art's bottom toward the wall
			const int fx = G.x + DIR_X[G.face], fy = G.y + DIR_Y[G.face];
			glColor3f(G.colour.r * k * 0.5f, G.colour.g * k * 0.5f, G.colour.b * k * 0.5f);
			const float q[4][3] = {{(float)fx, (float)fy, 0.01f}, {fx + 1.0f, (float)fy, 0.01f}, {fx + 1.0f, fy + 1.0f, 0.01f}, {(float)fx, fy + 1.0f, 0.01f}};
			glowQuad(GC_SPILL, (G.face + 2) & 3, q);
		}
	}
	glEnd();
	glPopAttrib();
}

void Map::buildProps()
{
	// only over the new map pieces, like the lighting: the old look has no wall tops to put them on
	props.clear();
	if (isServer || !tex_props || !hasFloorPieces())
		return;
	const bv2::decor::Grid g = decorGrid();
	props = bv2::props::placeProps(g, mapLook());
	int tops = 0;
	for (int h : g.heights)
		tops += h > 0 && h != bv2::decor::BORDER;
	// one line per build; the art-pack autotest waits for it per look (tests/autotest/art-pack-looks.txt)
	console->add(CString("Map props %s: %d on %d wall tops", bv2::LOOK_FOLDERS[mapLook()], (int)props.size(), tops));
}

void Map::renderProps()
{
	if (!gameVar.r_mapProps || !tex_props || props.empty())
		return;
	glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT);
	glDisable(GL_LIGHTING);
	glDisable(GL_CULL_FACE);
	glEnable(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D, tex_props);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_ALPHA_TEST); // clear texels write no depth
	glAlphaFunc(GL_GREATER, 0.05f);
	glColor4f(1, 1, 1, 1);
	static const float corner[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
	glBegin(GL_QUADS);
	for (const bv2::props::Prop& P : props)
	{
		const float s = P.size, x0 = P.x + 0.5f - s / 2, y0 = P.y + 0.5f - s / 2, z = P.z + 0.005f;
		const bv2::props::CellFit& fit = propFit[P.cell];
		for (int k = 0; k < 4; ++k)
		{
			// a corner of the art, placed in the art's frame across the run by its fit, then mirrored along the art's
			// left-right (the run's direction) and turned back from the art's frame into the map's
			float uv[2], u = corner[k][0], v = fit.offset + corner[k][1] * fit.scale;
			atlasUV(P.cell, 0, corner[k][0], corner[k][1], uv);
			if (P.mirror)
				u = 1 - u;
			bv2::decor::rotateUV(u, v, (4 - P.rot) & 3);
			glTexCoord2fv(uv);
			glVertex3f(x0 + u * s, y0 + v * s, z);
		}
	}
	glEnd();
	glPopAttrib();
}

void Map::updateLights(float delay)
{
	lightTime += delay;
	if (!lightingOn() || emitTimers.empty())
		return;
	using namespace bv2::light;
	const float rate = gameVar.r_reducedParticles ? 0.5f : 1.0f;
	auto nearCamera = [&](float x, float y)
	{ return std::fabs(x - camLookAt[0]) < 14 && std::fabs(y - camLookAt[1]) < 11; };
	auto rnd = [](float a, float b)
	{ return a + (b - a) * (float)(rand() % 1000) / 999.0f; };

	auto spawn = [&](int kind, const CVector3f& pos, float spread)
	{
		const CVector3f lo = pos - CVector3f(spread, spread, 0), hi = pos + CVector3f(spread, spread, 0);
		unsigned int* glow = tex_effect[EFFECT_EMBER] ? &tex_effect[EFFECT_EMBER] : &gameVar.tex_shotGlow;
		unsigned int* smoke = tex_effect[EFFECT_SMOKE] ? &tex_effect[EFFECT_SMOKE] : &gameVar.tex_smoke1;
		unsigned int* steam = tex_effect[EFFECT_STEAM] ? &tex_effect[EFFECT_STEAM] : &gameVar.tex_smoke1;
		unsigned int* dust = tex_effect[EFFECT_DUST] ? &tex_effect[EFFECT_DUST] : &gameVar.tex_smoke1;
		switch (kind)
		{
			case EMIT_EMBERS: // rise toward the camera and fade, amber
				dkpCreateParticleEx(lo, hi, CVector3f(0, 0, 1), 0.3f, 0.9f, 0, 35, 0.04f, 0.07f, 0.01f, 0.02f, 1.0f, 2.2f,
									CColor4f(1, 0.7f, 0.3f, 1), CColor4f(1, 0.6f, 0.2f, 1), CColor4f(1, 0.5f, 0.1f, 0), CColor4f(1, 0.45f, 0.1f, 0),
									0, 360, -90, 90, -0.02f, 0.2f, 1, 1, glow, 0, DKP_SRC_ALPHA, DKP_ONE);
				break;
			case EMIT_SPARKS: // a short burst that falls back
				dkpCreateParticleEx(lo, hi, CVector3f(0, 0, 1), 1.0f, 2.2f, 20, 70, 0.03f, 0.05f, 0.01f, 0.01f, 0.3f, 0.7f,
									CColor4f(1, 0.85f, 0.55f, 1), CColor4f(1, 0.8f, 0.5f, 1), CColor4f(1, 0.6f, 0.2f, 0), CColor4f(1, 0.6f, 0.2f, 0),
									0, 360, 0, 0, 0.15f, 0.3f, 3, 6, glow, 0, DKP_SRC_ALPHA, DKP_ONE);
				break;
			case EMIT_SMOKE: // dark, slow, wide
				dkpCreateParticleEx(lo, hi, CVector3f(0, 0, 1), 0.15f, 0.35f, 0, 30, 0.2f, 0.3f, 0.6f, 0.9f, 2.0f, 3.5f,
									CColor4f(0.25f, 0.24f, 0.23f, 0.35f), CColor4f(0.3f, 0.28f, 0.26f, 0.3f), CColor4f(0.3f, 0.3f, 0.3f, 0), CColor4f(0.35f, 0.33f, 0.3f, 0),
									0, 360, -20, 20, 0, 0.3f, 1, 1, smoke, 0, DKP_SRC_ALPHA, DKP_ONE_MINUS_SRC_ALPHA);
				break;
			case EMIT_STEAM: // pale, quick to vanish
				dkpCreateParticleEx(lo, hi, CVector3f(0, 0, 1), 0.2f, 0.4f, 0, 25, 0.12f, 0.18f, 0.4f, 0.6f, 1.2f, 2.2f,
									CColor4f(0.9f, 0.92f, 0.95f, 0.25f), CColor4f(0.9f, 0.9f, 0.9f, 0.2f), CColor4f(0.9f, 0.92f, 0.95f, 0), CColor4f(0.9f, 0.9f, 0.9f, 0),
									0, 360, -30, 30, 0, 0.3f, 1, 1, steam, 0, DKP_SRC_ALPHA, DKP_ONE_MINUS_SRC_ALPHA);
				break;
			case EMIT_DUST: // drifts along the floor away from the sun
			{
				const LookLight& L = LOOK_LIGHTS[mapLook()];
				dkpCreateParticleEx(lo, hi, CVector3f(-L.sunX, -L.sunY, 0.1f), 0.1f, 0.25f, 0, 20, 0.4f, 0.6f, 0.8f, 1.1f, 3.0f, 5.0f,
									CColor4f(0.85f, 0.75f, 0.65f, 0.10f), CColor4f(0.8f, 0.7f, 0.6f, 0.08f), CColor4f(0.85f, 0.75f, 0.65f, 0), CColor4f(0.8f, 0.7f, 0.6f, 0),
									0, 360, -10, 10, 0, 0.05f, 1, 1, dust, 0, DKP_SRC_ALPHA, DKP_ONE_MINUS_SRC_ALPHA);
				break;
			}
		}
	};
	auto interval = [](int kind)
	{
		switch (kind)
		{
			case EMIT_EMBERS:
				return 0.35f;
			case EMIT_SMOKE:
				return 0.7f;
			case EMIT_STEAM:
				return 0.5f;
			case EMIT_DUST:
				return 1.8f;
			case EMIT_SPARKS:
				return 3.0f;
		}
		return 1.0f;
	};

	for (size_t i = 0; i < emitTimers.size(); ++i)
	{
		int kind;
		CVector3f pos;
		float spread = 0.1f;
		if (i < lights.glows.size())
		{
			const Glow& G = lights.glows[i];
			kind = G.emit;
			if (G.place == ON_FLOOR)
				pos = CVector3f(G.x + 0.5f, G.y + 0.5f, 0.05f), spread = 0.4f;
			else if (G.place == ON_TOP)
				pos = CVector3f(G.x + 0.5f, G.y + 0.5f, G.z + 0.1f), spread = 0.15f;
			else
				pos = CVector3f(G.x + 0.5f + DIR_X[G.face] * 0.6f, G.y + 0.5f + DIR_Y[G.face] * 0.6f, G.z + 0.5f), spread = 0.2f;
		}
		else
		{
			const Emitter& E = lights.emitters[i - lights.glows.size()];
			kind = E.kind;
			pos = CVector3f(E.x, E.y, E.z), spread = 0.5f;
		}
		if (kind == EMIT_NONE || !nearCamera(pos[0], pos[1]))
			continue;
		emitTimers[i] -= delay * rate;
		if (emitTimers[i] > 0)
			continue;
		emitTimers[i] = interval(kind) * rnd(0.6f, 1.4f);
		spawn(kind, pos, spread);
	}
}

void Map::renderGround()
{
	glPushAttrib(GL_ENABLE_BIT);
	glDepthMask(GL_FALSE);
	//--- Render the map
	groundMesh->render();
	renderLightFloor();

	// render the grid for the editor
	if (isEditor)
	{
		glDisable(GL_BLEND);
		glDisable(GL_DEPTH_TEST);
		glDisable(GL_TEXTURE_2D);
		glDisable(GL_LIGHTING);
		glLineWidth(2);
		glColor3f(0.0f, 0.0f, 0.0f);
		for (int j = 0; j < size[1]; ++j)
		{
			for (int i = 0; i < size[0]; ++i)
			{
				glBegin(GL_LINE_LOOP);
				glVertex2i(i, j + 1);
				glVertex2i(i, j);
				glVertex2i(i + 1, j);
				glVertex2i(i + 1, j + 1);
				glEnd();
			}
		}
		// A line from the DM spawn farthest from the blue spawns to each blue spawn (red lines), and the same for red
		int fromBlue = spawns::farthestFrom(dm_spawns, blue_spawns);
		int fromRed = spawns::farthestFrom(dm_spawns, red_spawns);
		glLineWidth(2);
		for (int i = 0; fromBlue >= 0 && i < (int)blue_spawns.size(); i++)
		{
			glColor3f(1.0, 0.0, 0.0);
			glBegin(GL_LINES);
			glVertex2f(dm_spawns[fromBlue][0], dm_spawns[fromBlue][1]);
			glVertex2f(blue_spawns[i][0], blue_spawns[i][1]);
			glEnd();
		}
		for (int i = 0; fromRed >= 0 && i < (int)red_spawns.size(); i++)
		{
			glColor3f(0.0, 0.0, 1.0);
			glBegin(GL_LINES);
			glVertex2f(dm_spawns[fromRed][0], dm_spawns[fromRed][1]);
			glVertex2f(red_spawns[i][0], red_spawns[i][1]);
			glEnd();
		}
	}

	glDepthMask(GL_TRUE);
	glPopAttrib();

	//--- Render path finding
	if (aStar && gameVar.d_showNodes)
	{
		glPushAttrib(GL_ENABLE_BIT);
		glDisable(GL_LIGHTING);
		glLineWidth(1);
		for (CPathNode* p = aStar->GetNodes(); p; p = p->next)
		{
			glColor3f(1, 1, 0);
			glBegin(GL_LINE_LOOP);
			glVertex2f(p->m_centerX - (float)p->m_sizeX * .45f, p->m_centerY + (float)p->m_sizeY * .45f);
			glVertex2f(p->m_centerX - (float)p->m_sizeX * .45f, p->m_centerY - (float)p->m_sizeY * .45f);
			glVertex2f(p->m_centerX + (float)p->m_sizeX * .45f, p->m_centerY - (float)p->m_sizeY * .45f);
			glVertex2f(p->m_centerX + (float)p->m_sizeX * .45f, p->m_centerY + (float)p->m_sizeY * .45f);
			glEnd();
		}
		glPopAttrib();
	}
}

void Map::renderShadow()
{
	// with map lighting on, the baked sun shadow takes the old wall shadow's place
	if (gameVar.r_shadowQuality == 0 || lightingOn())
		return;

	shadowMesh->render();
}

void Map::renderWalls()
{
	wallMesh->render();
	renderProps(); // over the pillar heads (0.004), under the light pass (0.006), which lies a hair above them and lights them with the wall tops
	renderLightWalls();

	// Tout est fini, on peut maintenant renderer le plancher dans le zbuffer
	glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
	glBegin(GL_QUADS);
	glVertex2i(0, size[1] + 1);
	glVertex2i(0, 0);
	glVertex2i(size[0] + 1, 0);
	glVertex2i(size[0] + 1, size[1] + 1);
	glEnd();
	glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

	// glows last: the floor is in the depth buffer now, so players and walls in front hide them
	renderGlows();
}

#endif
//
// Pour faire une collision sur un CF
//
void Map::performCollision(CoordFrame& lastCF, CoordFrame& CF, float radius)
{
	if (dko_mapLM)
	{
		//--- Simple dko ray test
		int n;
		CVector3f intersect;
		CVector3f p1 = lastCF.position * 10.0f;
		CVector3f p2 = CF.position * 10.0f;
		CVector3f lastP2 = p2;
		CVector3f normal;
		bool result;
		while ((result = dkoSphereIntersection(dko_mapLM, p1.s, p2.s, radius * 10, intersect.s, normal.s, n)))
		{
			p2 = intersect + normal * .01f;
			CVector3f reste = lastP2 - p2;
			lastP2 = p2;

			// On le slide
			CVector3f right = cross(cross(normal, reste), normal);
			normalize(right);

			// On test avec notre projection
			p2 += right * dot(reste, right);

			//--- Project also the velocity
			CF.vel = right * dot(CF.vel, right);
		}

		//--- Update position now
		CF.position = p2 * .1f;
		return;
	}

	// Ici c'est super dooper easy
	if (cells)
	{
		int x = (int)CF.position[0];
		int y = (int)CF.position[1];
		// On check en Y first of all
		if (x < 1)
			x = 1;
		if (y < 1)
			y = 1;
		if (x >= size[0] - 1)
			x = size[0] - 2;
		if (y >= size[1] - 1)
			y = size[1] - 2;
		//prevents high velocity objects(minibots) from going into outer walls and causing a crash, they should still bounce correctly
		if (CF.vel[1] < 0)
		{
			if (!cells[(y - 1) * size[0] + (x)].passable)
			{
				// Est-ce qu'on entre en collision avec
				if (lastCF.position[0] - radius <= (float)(x) + 1 &&
					lastCF.position[0] + radius >= (float)(x) &&
					CF.position[1] - radius <= (float)(y - 1) + 1 &&
					CF.position[1] + radius >= (float)(y - 1))
				{
					// On le ramène en Y
					CF.position[1] = (float)(y - 1) + 1 + radius + COLLISION_EPSILON;
					CF.vel[1] = -CF.vel[1] * BOUNCE_FACTOR; // On le fait rebondir ! Bedong!
				}
			}
			if (!cells[(y - 1) * size[0] + (x - 1)].passable)
			{
				// Est-ce qu'on entre en collision avec
				if (lastCF.position[0] - radius <= (float)(x - 1) + 1 &&
					lastCF.position[0] + radius >= (float)(x - 1) &&
					CF.position[1] - radius <= (float)(y - 1) + 1 &&
					CF.position[1] + radius >= (float)(y - 1))
				{
					// On le ramène en Y
					CF.position[1] = (float)(y - 1) + 1 + radius + COLLISION_EPSILON;
					CF.vel[1] = -CF.vel[1] * BOUNCE_FACTOR; // On le fait rebondir ! Bedong!
				}
			}
			if (!cells[(y - 1) * size[0] + (x + 1)].passable)
			{
				// Est-ce qu'on entre en collision avec
				if (lastCF.position[0] - radius <= (float)(x + 1) + 1 &&
					lastCF.position[0] + radius >= (float)(x + 1) &&
					CF.position[1] - radius <= (float)(y - 1) + 1 &&
					CF.position[1] + radius >= (float)(y - 1))
				{
					// On le ramène en Y
					CF.position[1] = (float)(y - 1) + 1 + radius + COLLISION_EPSILON;
					CF.vel[1] = -CF.vel[1] * BOUNCE_FACTOR; // On le fait rebondir ! Bedong!
				}
			}
		}
		else if (CF.vel[1] > 0)
		{
			if (!cells[(y + 1) * size[0] + (x)].passable)
			{
				// Est-ce qu'on entre en collision avec
				if (lastCF.position[0] - radius <= (float)(x) + 1 &&
					lastCF.position[0] + radius >= (float)(x) &&
					CF.position[1] - radius <= (float)(y + 1) + 1 &&
					CF.position[1] + radius >= (float)(y + 1))
				{
					// On le ramène en Y
					CF.position[1] = (float)(y + 1) - radius - COLLISION_EPSILON;
					CF.vel[1] = -CF.vel[1] * BOUNCE_FACTOR; // On le fait rebondir ! Bedong!
				}
			}
			if (!cells[(y + 1) * size[0] + (x - 1)].passable)
			{
				// Est-ce qu'on entre en collision avec
				if (lastCF.position[0] - radius <= (float)(x - 1) + 1 &&
					lastCF.position[0] + radius >= (float)(x - 1) &&
					CF.position[1] - radius <= (float)(y + 1) + 1 &&
					CF.position[1] + radius >= (float)(y + 1))
				{
					// On le ramène en Y
					CF.position[1] = (float)(y + 1) - radius - COLLISION_EPSILON;
					CF.vel[1] = -CF.vel[1] * BOUNCE_FACTOR; // On le fait rebondir ! Bedong!
				}
			}
			if (!cells[(y + 1) * size[0] + (x + 1)].passable)
			{
				// Est-ce qu'on entre en collision avec
				if (lastCF.position[0] - radius <= (float)(x + 1) + 1 &&
					lastCF.position[0] + radius >= (float)(x + 1) &&
					CF.position[1] - radius <= (float)(y + 1) + 1 &&
					CF.position[1] + radius >= (float)(y + 1))
				{
					// On le ramène en Y
					CF.position[1] = (float)(y + 1) - radius - COLLISION_EPSILON;
					CF.vel[1] = -CF.vel[1] * BOUNCE_FACTOR; // On le fait rebondir ! Bedong!
				}
			}
		}

		// On check en X asteur (sti c sketch comme technique, mais bon, c juste babo là!)
		if (CF.vel[0] < 0)
		{
			if (!cells[(y)*size[0] + (x - 1)].passable)
			{
				// Est-ce qu'on entre en collision avec
				if (CF.position[0] - radius <= (float)(x - 1) + 1 &&
					CF.position[0] + radius >= (float)(x - 1) &&
					lastCF.position[1] - radius <= (float)(y) + 1 &&
					lastCF.position[1] + radius >= (float)(y))
				{
					// On le ramène en Y
					CF.position[0] = (float)(x - 1) + 1 + radius + COLLISION_EPSILON;
					CF.vel[0] = -CF.vel[0] * BOUNCE_FACTOR; // On le fait rebondir ! Bedong!
				}
			}
			if (!cells[(y - 1) * size[0] + (x - 1)].passable)
			{
				// Est-ce qu'on entre en collision avec
				if (CF.position[0] - radius <= (float)(x - 1) + 1 &&
					CF.position[0] + radius >= (float)(x - 1) &&
					lastCF.position[1] - radius <= (float)(y - 1) + 1 &&
					lastCF.position[1] + radius >= (float)(y - 1))
				{
					// On le ramène en Y
					CF.position[0] = (float)(x - 1) + 1 + radius + COLLISION_EPSILON;
					CF.vel[0] = -CF.vel[0] * BOUNCE_FACTOR; // On le fait rebondir ! Bedong!
				}
			}
			if (!cells[(y + 1) * size[0] + (x - 1)].passable)
			{
				// Est-ce qu'on entre en collision avec
				if (CF.position[0] - radius <= (float)(x - 1) + 1 &&
					CF.position[0] + radius >= (float)(x - 1) &&
					lastCF.position[1] - radius <= (float)(y + 1) + 1 &&
					lastCF.position[1] + radius >= (float)(y + 1))
				{
					// On le ramène en Y
					CF.position[0] = (float)(x - 1) + 1 + radius + COLLISION_EPSILON;
					CF.vel[0] = -CF.vel[0] * BOUNCE_FACTOR; // On le fait rebondir ! Bedong!
				}
			}
		}
		else if (CF.vel[0] > 0)
		{
			if (!cells[(y)*size[0] + (x + 1)].passable)
			{
				// Est-ce qu'on entre en collision avec
				if (CF.position[0] - radius <= (float)(x + 1) + 1 &&
					CF.position[0] + radius >= (float)(x + 1) &&
					lastCF.position[1] - radius <= (float)(y) + 1 &&
					lastCF.position[1] + radius >= (float)(y))
				{
					// On le ramène en Y
					CF.position[0] = (float)(x + 1) - radius - COLLISION_EPSILON;
					CF.vel[0] = -CF.vel[0] * BOUNCE_FACTOR; // On le fait rebondir ! Bedong!
				}
			}
			if (!cells[(y - 1) * size[0] + (x + 1)].passable)
			{
				// Est-ce qu'on entre en collision avec
				if (CF.position[0] - radius <= (float)(x + 1) + 1 &&
					CF.position[0] + radius >= (float)(x + 1) &&
					lastCF.position[1] - radius <= (float)(y - 1) + 1 &&
					lastCF.position[1] + radius >= (float)(y - 1))
				{
					// On le ramène en Y
					CF.position[0] = (float)(x + 1) - radius - COLLISION_EPSILON;
					CF.vel[0] = -CF.vel[0] * BOUNCE_FACTOR; // On le fait rebondir ! Bedong!
				}
			}
			if (!cells[(y + 1) * size[0] + (x + 1)].passable)
			{
				// Est-ce qu'on entre en collision avec
				if (CF.position[0] - radius <= (float)(x + 1) + 1 &&
					CF.position[0] + radius >= (float)(x + 1) &&
					lastCF.position[1] - radius <= (float)(y + 1) + 1 &&
					lastCF.position[1] + radius >= (float)(y + 1))
				{
					// On le ramène en Y
					CF.position[0] = (float)(x + 1) - radius - COLLISION_EPSILON;
					CF.vel[0] = -CF.vel[0] * BOUNCE_FACTOR; // On le fait rebondir ! Bedong!
				}
			}
		}
	}

	lastCF.position = CF.position;
}

void Map::collisionClip(CoordFrame& CF, float radius)
{
	if (dko_mapLM)
		return;

	int x = (int)CF.position[0];
	int y = (int)CF.position[1];

	// Là c simple, on check les 8 cases autour, pis on clip (pour éviter de se faire pousser dans le mur
	// R10: neighbours are read only from a cell that has all four; the universe clamp below handles the border
	const bool interior = cells && x >= 1 && x <= size[0] - 2 && y >= 1 && y <= size[1] - 2;
	if (interior)
	{
		if (CF.position[0] + radius + COLLISION_EPSILON > (float)x + 1 && !cells[(y)*size[0] + (x + 1)].passable)
		{
			// On clip
			CF.position[0] = (float)x + 1 - radius - COLLISION_EPSILON;
		}
		if (CF.position[0] - radius - COLLISION_EPSILON < (float)x && !cells[(y)*size[0] + (x - 1)].passable)
		{
			// On clip
			CF.position[0] = (float)x + radius + COLLISION_EPSILON;
		}
		if (CF.position[1] + radius + COLLISION_EPSILON > (float)y + 1 && !cells[(y + 1) * size[0] + (x)].passable)
		{
			// On clip
			CF.position[1] = (float)y + 1 - radius - COLLISION_EPSILON;
		}
		if (CF.position[1] - radius - COLLISION_EPSILON < (float)y && !cells[(y - 1) * size[0] + (x)].passable)
		{
			// On clip
			CF.position[1] = (float)y + radius + COLLISION_EPSILON;
		}
	}

	// Clamp with the universe
	if (x <= 0)
		CF.position[0] = 1 + radius + COLLISION_EPSILON;
	if (x >= size[0] - 1)
		CF.position[0] = size[0] - 1 - radius - COLLISION_EPSILON;
	if (y <= 0)
		CF.position[1] = 1 + radius + COLLISION_EPSILON;
	if (y >= size[1] - 1)
		CF.position[1] = size[1] - 1 - radius - COLLISION_EPSILON;

	// check if we are in a cell, move to the next allowed cells
	if (interior && !cells[y * size[0] + x].passable)
	{
		bool possible[4] = {false, false, false, false};

		if (cells[(y)*size[0] + (x - 1)].passable)
		{
			possible[0] = true;
		}
		if (cells[(y)*size[0] + (x + 1)].passable)
		{
			possible[1] = true;
		}
		if (cells[(y - 1) * size[0] + (x)].passable)
		{
			possible[2] = true;
		}
		if (cells[(y + 1) * size[0] + (x)].passable)
		{
			possible[3] = true;
		}

		//--- On essaye de pogner le best choice pareil là
		float dis[4];
		dis[0] = CF.position[0] - (float)x;
		dis[1] = 1 - (CF.position[0] - (float)x);
		dis[2] = CF.position[1] - (float)y;
		dis[3] = 1 - (CF.position[1] - (float)y);

		float currentMin = 2;
		if (possible[0] && dis[0] < currentMin)
		{
			CF.position[0] = (float)x - radius - COLLISION_EPSILON;
			currentMin = dis[0];
		}
		if (possible[1] && dis[1] < currentMin)
		{
			CF.position[0] = (float)x + 1 + radius + COLLISION_EPSILON;
			currentMin = dis[1];
		}
		if (possible[2] && dis[2] < currentMin)
		{
			CF.position[1] = (float)y - radius - COLLISION_EPSILON;
			currentMin = dis[2];
		}
		if (possible[3] && dis[3] < currentMin)
		{
			CF.position[1] = (float)y + 1 + radius + COLLISION_EPSILON;
			currentMin = dis[3];
		}
	}
}

#ifndef CONSOLE

void Map::renderBombMark()
{
	glBindTexture(GL_TEXTURE_2D, tex_bombMark);
	glPushMatrix();
	glTranslatef(objective[0][0], objective[0][1], objective[0][2]);
	glColor3f(1, .5f, .3f);
	glBegin(GL_QUADS);
	glTexCoord2i(0, 1);
	glVertex2f(-.5f, .5f);
	glTexCoord2i(0, 0);
	glVertex2f(-.5f, -.5f);
	glTexCoord2i(1, 0);
	glVertex2f(.5f, -.5f);
	glTexCoord2i(1, 1);
	glVertex2f(.5f, .5f);
	glEnd();
	glPopMatrix();
	glPushMatrix();
	glTranslatef(objective[1][0], objective[1][1], objective[1][2]);
	glColor3f(1, .5f, .3f);
	glBegin(GL_QUADS);
	glTexCoord2i(0, 1);
	glVertex2f(-.5f, .5f);
	glTexCoord2i(0, 0);
	glVertex2f(-.5f, -.5f);
	glTexCoord2i(1, 0);
	glVertex2f(.5f, -.5f);
	glTexCoord2i(1, 1);
	glVertex2f(.5f, .5f);
	glEnd();
	glPopMatrix();
}

void Map::renderFlag(int i)
{
	glPushMatrix();
	glTranslatef(flagPos[i][0], flagPos[i][1], flagPos[i][2]);

	//--- Voilà on render ça
	//		glLineWidth(5);
	/*		if (i==0)
			glColor3f(0,0,1);
		else
			glColor3f(1,0,0);*/
	/*		glDisable(GL_LIGHTING);
		glDisable(GL_TEXTURE_2D);
		glBegin(GL_LINES);
			glVertex3f(0,0,0);
			glVertex3f(flagBendOffset[i][0], flagBendOffset[i][1], 1.0f);
		glEnd();*/
	glRotatef(flagAngle[i], 0, 0, 1);
	glScalef(.005f, .005f, .005f);
	dkoRender(dko_flag[i], flagAnim);
	glPopMatrix();
}

void Map::renderMisc()
{
	int i;
	if (game && (game->gameType != GAME_TYPE_CTF))
		return;

	glPushMatrix();
	glTranslatef(flagPodPos[0][0], flagPodPos[0][1], flagPodPos[0][2]);
	glScalef(.005f, .005f, .005f);
	dkoRender(dko_flagPod[0]);
	glPopMatrix();
	glPushMatrix();
	glTranslatef(flagPodPos[1][0], flagPodPos[1][1], flagPodPos[1][2]);
	glScalef(.005f, .005f, .005f);
	dkoRender(dko_flagPod[1]);
	glPopMatrix();

	glDisable(GL_TEXTURE_2D);
	glEnable(GL_COLOR_MATERIAL);

	// Les spawn si on est en editor
	if (isEditor)
	{
		for (i = 0; i < (int)dm_spawns.size(); ++i)
		{
			glColor3f(1, 0, 1);
			glPushMatrix();
			glTranslatef(dm_spawns[i][0], dm_spawns[i][1], dm_spawns[i][2]);
			gluSphere(qObj, .25f, 8, 4);
			glPopMatrix();
		}
		for (i = 0; i < (int)blue_spawns.size(); ++i)
		{
			glColor3f(0, 0, 1);
			glPushMatrix();
			glTranslatef(blue_spawns[i][0], blue_spawns[i][1], blue_spawns[i][2]);
			gluSphere(qObj, .25f, 8, 4);
			glPopMatrix();
		}
		for (i = 0; i < (int)red_spawns.size(); ++i)
		{
			glColor3f(1, 0, 0);
			glPushMatrix();
			glTranslatef(red_spawns[i][0], red_spawns[i][1], red_spawns[i][2]);
			gluSphere(qObj, .25f, 8, 4);
			glPopMatrix();
		}
	}

	if (((game) && (game->gameType == GAME_TYPE_CTF)) || isEditor)
	{
		float redAnim = flagAnim + 5.0f;
		while (redAnim >= 10)
			redAnim -= 10;
		// Les flags
		renderFlag(0);
		renderFlag(1);
	}
}
#endif
