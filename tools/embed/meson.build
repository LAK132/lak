foreach type, comps : compilers
	_embed_name = 'embed'
	if type == 'build'
		_embed_name += '-bootstrap'
	endif
	_lak_embed = executable(
		_embed_name,
		[
			'main.cpp',
		],
		dependencies: lakcore_dep2[type],
		build_by_default: false,
		native: comps['native'],
		install: get_option('lak_install_targets').contains('embed') and not comps['native'],
		install_rpath: get_option('prefix')/get_option('libdir'),
	)
	if type == 'build'
		lak_embed = _lak_embed
	endif
endforeach
embed = generator(
	lak_embed,
	output: '@PLAINNAME@.cpp',
	arguments: ['@INPUT@', '@OUTPUT@', '@EXTRA_ARGS@'],
)
