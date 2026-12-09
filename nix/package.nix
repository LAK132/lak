{
	pkgs,
	stdenv,
	lib,
	git,
	meson,
	ninja,
	gcc,
	cmake,
	pkg-config,
	python3,
}:

stdenv.mkDerivation (finalAttrs: {
	pname = "meson2nix";
	version = "v0.1.5";
	meta.maintainers = [{
		name = "LAK132";
		github = "LAK132";
		githubId = 1386467;
	}];

	src = ./../.;

	nativeBuildInputs = [
		git
		meson
		ninja
		gcc
		cmake
		pkg-config
		python3
	];

	mesonFlags = [
		(lib.mesonOption "lak_install_targets" "wrap2nix,options2nix")
		(lib.mesonBool "lak_enable_tests" false)
		(lib.mesonBool "lak_enable_examples" false)
		(lib.mesonOption "lak_bounds_checks" "always")
		(lib.mesonBool "lak_enable_windowing" false)
		(lib.mesonBool "lak_enable_llvm" false)
		(lib.mesonBool "lak_enable_lmdb" false)
		(lib.mesonBool "lak_enable_lua" false)
		(lib.mesonBool "lak_enable_glm" false)
		(lib.mesonBool "lak_enable_imgui" false)
		(lib.mesonBool "lak_enable_libfive" false)
		(lib.mesonBool "lak_enable_libgphoto2" false)
		(lib.mesonBool "lak_enable_openvr" false)
		(lib.mesonBool "lak_enable_stb" false)
		(lib.mesonBool "lak_enable_godot_cpp" false)
	];
})
