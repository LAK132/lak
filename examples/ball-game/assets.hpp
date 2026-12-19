#ifndef BALL_GAME_ASSETS_HPP
#define BALL_GAME_ASSETS_HPP

#include <lak/span.hpp>
#include <lak/string_view.hpp>

namespace bga
{
	extern lak::span<const uint8_t> ball_ppm;
	extern lak::span<const uint8_t> coin_ppm;
	extern lak::span<const uint8_t> cube_ppm;
	extern lak::span<const uint8_t> map_ppm;

	extern lak::u8string_view ball_obj;
	extern lak::u8string_view coin_obj;
	extern lak::u8string_view cube_obj;

	extern lak::astring_view vshader;
	extern lak::astring_view fshader;
}

#endif
