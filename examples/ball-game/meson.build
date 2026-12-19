if not get_option('lak_enable_windowing')
	warning('ball-game requires windowing')
	subdir_done()
endif
if not get_option('lak_renderer').contains('opengl')
	warning('ball-game requires opengl')
	subdir_done()
endif
if not get_option('lak_enable_imgui')
	warning('ball-game requires imgui')
	subdir_done()
endif

# ball_game_assets = 'assets_embed.cpp'
ball_game_assets = [
	embed.process('assets'/'ball.ppm',  extra_args: ['raw', 'uint8_t', 'ball_ppm', 'bga']),
	embed.process('assets'/'coin.ppm',  extra_args: ['raw', 'uint8_t', 'coin_ppm', 'bga']),
	embed.process('assets'/'cube.ppm',  extra_args: ['raw', 'uint8_t', 'cube_ppm', 'bga']),
	embed.process('assets'/'map.ppm',   extra_args: ['raw', 'uint8_t', 'map_ppm',  'bga']),

	embed.process('assets'/'ball.obj',  extra_args: ['raw', 'char8_t', 'ball_obj', 'bga']),
	embed.process('assets'/'coin.obj',  extra_args: ['raw', 'char8_t', 'coin_obj', 'bga']),
	embed.process('assets'/'cube.obj',  extra_args: ['raw', 'char8_t', 'cube_obj', 'bga']),

	embed.process('assets'/'frag.glsl', extra_args: ['str', 'char',    'fshader',  'bga']),
	embed.process('assets'/'vert.glsl', extra_args: ['str', 'char',    'vshader',  'bga']),
]

executable(
	'ball-game',
	[
		'main.cpp',
		'space.cpp',
		ball_game_assets,
	],
	dependencies: [
		lak_dep,
	],
	build_by_default: false,
	install: get_option('lak_install_targets').contains('ball-game'),
	install_rpath: get_option('prefix')/get_option('libdir'),
)
