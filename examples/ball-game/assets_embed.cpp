#include "assets.hpp"

namespace
{
	constexpr uint8_t _ball_ppm[] = {
#embed "assets/ball.ppm"
	};
	constexpr uint8_t _coin_ppm[] = {
#embed "assets/coin.ppm"
	};
	constexpr uint8_t _cube_ppm[] = {
#embed "assets/cube.ppm"
	};
	constexpr uint8_t _map_ppm[] = {
#embed "assets/map.ppm"
	};

	constexpr char8_t _ball_obj[] = {
#embed "assets/ball.obj" suffix(, )
	  0};
	constexpr char8_t _coin_obj[] = {
#embed "assets/coin.obj" suffix(, )
	  0};
	constexpr char8_t _cube_obj[] = {
#embed "assets/cube.obj" suffix(, )
	  0};

	constexpr char _vshader[] = {
#embed "assets/vert.glsl" suffix(, )
	  0};
	constexpr char _fshader[] = {
#embed "assets/frag.glsl" suffix(, )
	  0};
}

lak::span<const uint8_t> bga::ball_ppm = lak::span<const uint8_t>(_ball_ppm);
lak::span<const uint8_t> bga::coin_ppm = lak::span<const uint8_t>(_coin_ppm);
lak::span<const uint8_t> bga::cube_ppm = lak::span<const uint8_t>(_cube_ppm);
lak::span<const uint8_t> bga::map_ppm  = lak::span<const uint8_t>(_map_ppm);

lak::u8string_view bga::ball_obj = lak::u8string_view::from_c_arr(_ball_obj);
lak::u8string_view bga::coin_obj = lak::u8string_view::from_c_arr(_coin_obj);
lak::u8string_view bga::cube_obj = lak::u8string_view::from_c_arr(_cube_obj);

lak::astring_view bga::vshader = lak::astring_view::from_c_arr(_vshader);
lak::astring_view bga::fshader = lak::astring_view::from_c_arr(_fshader);
