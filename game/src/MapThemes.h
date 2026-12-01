// Map theme ids, the four map looks they alias, and the textures each look folder holds (ROBO-243, ROBO-259). Map.cpp builds a theme texture's asset id from them,
// and tests/test_asset_registry.cpp checks every such id is in the base pack manifest.
#ifndef BV2_MAP_THEMES_H
#define BV2_MAP_THEMES_H

#include <string>

namespace bv2
{
	// Theme ids as map files store them (THEME_GRASS = 0 ... THEME_WOODEN = 22 in Map.h). Since ROBO-259 they are aliases:
	// each one picks one of the four map looks below, and map files are never rewritten.
	const char* const THEME_NAMES[] = {"grass", "snow", "sand", "city", "modern", "lava", "animal", "orange", "core",
									   "frozen", "grain", "medieval", "metal", "rainy", "real", "road", "rock", "savana", "soft", "street", "tropical",
									   "winter", "wooden"};
	const int THEME_NAME_COUNT = (int)(sizeof(THEME_NAMES) / sizeof(THEME_NAMES[0]));

	// The four map looks (ROBO-259, owner 2026-11-24): folder under textures/themes/ and the name the game and editor show
	enum MapLook
	{
		LOOK_WASTELAND = 0,
		LOOK_FOUNDRY,
		LOOK_WINTER_COMING,
		LOOK_SCRAP_DECK,
		LOOK_COUNT
	};
	const char* const LOOK_FOLDERS[LOOK_COUNT] = {"wasteland", "foundry", "winter-coming", "scrap-deck"};
	const char* const LOOK_LABELS[LOOK_COUNT] = {"Wasteland", "Foundry", "Winter Coming", "Scrap Deck"};
	// A theme id the table does not know (a newer or broken map) gets this look
	const MapLook LOOK_FALLBACK = LOOK_WASTELAND;

	// Look for each theme id, in THEME_NAMES order
	const MapLook THEME_LOOKS[] = {
		LOOK_SCRAP_DECK, // grass
		LOOK_WINTER_COMING, // snow
		LOOK_WASTELAND, // sand
		LOOK_SCRAP_DECK, // city
		LOOK_SCRAP_DECK, // modern
		LOOK_FOUNDRY, // lava
		LOOK_SCRAP_DECK, // animal
		LOOK_SCRAP_DECK, // orange
		LOOK_SCRAP_DECK, // core
		LOOK_WINTER_COMING, // frozen
		LOOK_WASTELAND, // grain
		LOOK_FOUNDRY, // medieval
		LOOK_SCRAP_DECK, // metal
		LOOK_SCRAP_DECK, // rainy
		LOOK_SCRAP_DECK, // real
		LOOK_SCRAP_DECK, // road
		LOOK_WASTELAND, // rock
		LOOK_WASTELAND, // savana
		LOOK_WASTELAND, // soft
		LOOK_SCRAP_DECK, // street
		LOOK_SCRAP_DECK, // tropical
		LOOK_WINTER_COMING, // winter
		LOOK_FOUNDRY, // wooden
	};
	static_assert(sizeof(THEME_LOOKS) / sizeof(THEME_LOOKS[0]) == sizeof(THEME_NAMES) / sizeof(THEME_NAMES[0]),
				  "every theme id has a look");

	// Theme id the map editor writes for a look: an old id, so map files keep their format and older builds still load them
	const int LOOK_THEME_IDS[LOOK_COUNT] = {2 /* sand */, 5 /* lava */, 21 /* winter */, 0 /* grass */};

	// The look a map's theme id shows; unknown ids fall back to LOOK_FALLBACK
	inline MapLook themeLook(int themeId)
	{
		return themeId >= 0 && themeId < THEME_NAME_COUNT ? THEME_LOOKS[themeId] : LOOK_FALLBACK;
	}

	// Weather of a look, as Map.h's WEATHER_* number (Map.cpp checks they match): Wasteland wind (WEATHER_SANDSTORM),
	// Foundry lava sound, Winter Coming snow, Scrap Deck none
	constexpr int LOOK_WEATHER_SANDSTORM = 4, LOOK_WEATHER_LAVA = 5, LOOK_WEATHER_SNOW = 2, LOOK_WEATHER_NONE = 0;
	constexpr int lookWeather(MapLook look)
	{
		return look == LOOK_WASTELAND		? LOOK_WEATHER_SANDSTORM
			   : look == LOOK_FOUNDRY		? LOOK_WEATHER_LAVA
			   : look == LOOK_WINTER_COMING ? LOOK_WEATHER_SNOW
											: LOOK_WEATHER_NONE;
	}

	// The look after this one, for the editor's Theme button
	inline MapLook nextLook(MapLook look)
	{
		return (MapLook)((look + 1) % LOOK_COUNT);
	}

	// The textures Map loads from a theme folder, in this order: floor, floor dirt, wall
	const char* const THEME_TEXTURES[] = {"tex_floor", "tex_floor_dirt", "tex_wall_center"};

	// Map pieces of a look (ROBO-291 art, ROBO-292 floor, ROBO-293 walls), in textures/themes/<look folder>/. Only
	// the look folders have them; a look without floor_plate_0 or the wall pieces it needs draws the old textures.
	enum MapPiece
	{
		PIECE_FLOOR_PLATE_0 = 0, // to PIECE_FLOOR_PLATE_0 + FLOOR_PLATE_COUNT - 1
		PIECE_FLOOR_DECALS = 6,
		PIECE_TOP_FILL_A,
		PIECE_TOP_FILL_B,
		PIECE_TOP_PILLAR,
		PIECE_TOP_EDGE,
		PIECE_TOP_CORNER_OUT,
		PIECE_TOP_CORNER_IN,
		PIECE_SIDE_PLAIN, // then in decor::SidePiece order
		PIECE_SIDE_PANEL_A,
		PIECE_SIDE_PANEL_B,
		PIECE_SIDE_PILLAR,
		PIECE_SIDE_CORNER,
		PIECE_SIDE_END,
		PIECE_TRIM_LIP,
		PIECE_TRIM_LIP_WORN,
		PIECE_TRIM_BASE,
		PIECE_TRIM_BASE_BURIED,
		PIECE_WALL_DECALS,
		PIECE_COUNT
	};
	const int FLOOR_PLATE_COUNT = 6;
	const char* const MAP_PIECES[PIECE_COUNT] = {"floor_plate_0", "floor_plate_1", "floor_plate_2", "floor_plate_3",
												 "floor_plate_4", "floor_plate_5", "floor_decals", "wall_top_fill_a",
												 "wall_top_fill_b", "wall_top_pillar", "wall_top_edge", "wall_top_corner_out",
												 "wall_top_corner_in", "wall_side_plain", "wall_side_panel_a",
												 "wall_side_panel_b", "wall_side_pillar", "wall_side_corner", "wall_side_end",
												 "wall_trim_lip", "wall_trim_lip_worn", "wall_trim_base",
												 "wall_trim_base_buried", "wall_decals"};

	// Asset id of a theme texture: textures/themes/<look folder>/<texture>
	inline std::string themeTextureId(const char* theme, const char* texture)
	{
		return std::string("textures/themes/") + theme + "/" + texture;
	}
}

#endif
