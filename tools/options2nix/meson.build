lak_options2nix = executable(
	'options2nix',
	[
		'main.cpp',
	],
	dependencies: [
		lakcore_dep,
		lakfile_dep,
	],
	build_by_default: false,
	install: get_option('lak_install_targets').contains('options2nix'),
	install_rpath: get_option('prefix')/get_option('libdir'),
)
