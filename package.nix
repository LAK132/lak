{
	pkgs,
	stdenv,
	lib,
	applyPatches,
	fetchgit,
	fetchzip,
	fetchurl,
	fetchpatch,
	fetchFromGitHub,
	git,
	meson,
	ninja,
	gcc,
	cmake,
	pkg-config,
	python3,
	sdl3,
	libglvnd,
	libgbm,
	libxau,
	libxdmcp,
	libxcb,
	libx11,
	libxrandr,
	libffi,
	libxkbcommon,
	libdecor,
	wayland-scanner,
	wayland-protocols,
	egl-wayland,
	wayland,
	vulkan-loader,
	cairo,
	makeWrapper,

	wrap2nix ? null,

	lak_install_targets ? [],
	lak_enable_tests ? false,
	lak_enable_examples ? false,
	lak_bounds_checks ? "debug",
	lak_enable_windowing ? false,
	lak_use_native_file_dialog ? true,
	lak_run_windowing_tests ? false,
	lak_backend ? "sdl3",
	lak_renderer ? [],
	cobalt_renderer ? [ "OpenGL4" ],
	cobalt_use_vvl ? false,
	lak_enable_llvm ? false,
	llvm_from_source ? true,
	llvm_components ? [ "Native" ],
	llvm_install_components ? [ "Core" "ExecutionEngine" "OrcJIT" "Support" ],
	llvm_parallel_link_jobs ? "4",
	lak_enable_lmdb ? false,
	lak_enable_lua ? false,
	lak_enable_glm ? false,
	lak_enable_imgui ? false,
	lak_enable_libfive ? false,
	lak_enable_libgphoto2 ? false,
	lak_enable_openvr ? false,
	lak_enable_stb ? false,
	lak_enable_stb_image ? false,
	lak_enable_stb_image_write ? false,
	lak_enable_godot_cpp ? false,
}:

let
	subprojects = (import ./nix/subprojects.nix {
		inherit
			stdenv
			pkgs
			wrap2nix
			lak_install_targets
			lak_enable_windowing
			lak_renderer
			cobalt_renderer
			cobalt_use_vvl
			lak_enable_llvm
			llvm_from_source
			lak_enable_lmdb
			lak_enable_lua
			lak_enable_glm
			lak_enable_imgui
			lak_enable_libfive
			lak_enable_libgphoto2
			lak_enable_openvr
			lak_enable_stb
			lak_enable_godot_cpp
		;
	});
	nativeBuildInputs = [
		git
		meson
		ninja
		gcc
		cmake
		pkg-config
		python3
	] ++ lib.optionals lak_enable_windowing ([
		sdl3
	] ++ lib.optionals stdenv.hostPlatform.isLinux [
		libglvnd
		libgbm
		libxau
		libxdmcp
		libxcb
		libx11
		libxrandr
		libffi
		libxkbcommon
		libdecor
		wayland-scanner
		wayland-protocols
		egl-wayland
		wayland
		cairo
	]);
	installTargets = lak_install_targets ++ lib.optionals subprojects.needsCobalt [
		"cobalt"
	];
	mesonFlags = [
		(lib.mesonOption "lak_install_targets" (lib.strings.join "," installTargets))
		(lib.mesonBool "lak_enable_tests" lak_enable_tests)
		(lib.mesonBool "lak_enable_examples" lak_enable_examples)
		(lib.mesonOption "lak_bounds_checks" lak_bounds_checks)
		(lib.mesonBool "lak_enable_windowing" lak_enable_windowing)
		(lib.mesonBool "lak_use_native_file_dialog" lak_use_native_file_dialog)
		(lib.mesonBool "lak_run_windowing_tests" lak_run_windowing_tests)
		(lib.mesonBool "sdl2_from_source" false)
		(lib.mesonOption "lak_backend" lak_backend)
		(lib.mesonOption "lak_renderer" (lib.strings.join "," lak_renderer))
		(lib.mesonOption "cobalt_renderer" (lib.strings.join "," cobalt_renderer))
		(lib.mesonBool "lak_enable_llvm" lak_enable_llvm)
		(lib.mesonBool "llvm_from_source" llvm_from_source)
		(lib.mesonOption "llvm_components" (lib.strings.join "," llvm_components))
		(lib.mesonOption "llvm_install_components" (lib.strings.join "," llvm_install_components))
		(lib.mesonOption "llvm_parallel_link_jobs" llvm_parallel_link_jobs)
		(lib.mesonBool "lak_enable_lmdb" lak_enable_lmdb)
		(lib.mesonBool "lak_enable_lua" lak_enable_lua)
		(lib.mesonBool "lak_enable_glm" lak_enable_glm)
		(lib.mesonBool "lak_enable_imgui" lak_enable_imgui)
		(lib.mesonBool "lak_enable_libfive" lak_enable_libfive)
		(lib.mesonBool "lak_enable_libgphoto2" lak_enable_libgphoto2)
		(lib.mesonBool "lak_enable_openvr" lak_enable_openvr)
		(lib.mesonBool "lak_enable_stb" lak_enable_stb)
		(lib.mesonBool "lak_enable_stb_image" lak_enable_stb_image)
		(lib.mesonBool "lak_enable_stb_image_write" lak_enable_stb_image_write)
		(lib.mesonBool "lak_enable_godot_cpp" lak_enable_godot_cpp)
	];
in
stdenv.mkDerivation (finalAttrs: {
	pname = "lak";
	version = "v0.1.5";
	meta.maintainers = [{
		name = "LAK132";
		github = "LAK132";
		githubId = 1386467;
	}];

	src = ./.;

	# runs out of ram in release builds
	mesonBuildType = "debug";

	nativeBuildInputs = nativeBuildInputs ++ [
		makeWrapper
	];

	buildInputs = lib.optionals lak_enable_windowing ([
		sdl3
	] ++ lib.optionals stdenv.hostPlatform.isLinux [
		libxkbcommon
		wayland
	] ++ lib.optionals subprojects.needsVulkan [
		vulkan-loader
	]);

	mesonFlags = mesonFlags ++ [
		(lib.mesonBool "cobalt_cmake_no_download" true)
	];

	postPatch = subprojects.postPatch;

	postFixup = lib.optionalString subprojects.needsVulkan (lib.strings.join " " (lib.forEach lak_install_targets (b: ''
		wrapProgram $out/bin/${b} \
			--set LD_LIBRARY_PATH "${lib.makeLibraryPath [ vulkan-loader ]}"
	'')));
})
