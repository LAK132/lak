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
	makeWrapper,

	sdl3,
	libglvnd,
	libgbm,
	libffi,
	cairo,
	vulkan-loader,

	libxau,
	libxdmcp,
	libxcb,
	libx11,
	libxrandr,
	libxkbcommon,

	wayland-scanner,
	wayland-protocols,
	egl-wayland,
	wayland,
	libdecor,

	meson2nix,
	overrideOptions ? {},
}:

let
	options =
		(meson2nix.readOptions ./meson_options.txt) // {
			cobalt_cmake_no_download = {
				type = "boolean";
				value = true;
			};
		} //
		overrideOptions;

	subprojects = (import ./nix/subprojects.nix { inherit stdenv pkgs meson2nix options; });

	opts = meson2nix.optionsToAttrs options;

	vulkanTargets = [
		"basic_program"
		"colour-demo"
		"hello-cobalt"
		"mdc-view"
		"nbt-view"
		"tiff-view"
		"x3f-view"
	];
	vulkanInstallTargets = builtins.filter (t: builtins.any (ts: t == ts) vulkanTargets) opts.lak_install_targets;

	nativeBuildInputs = [
		git
		meson
		ninja
		gcc
		cmake
		pkg-config
		python3
	] ++ lib.optionals opts.lak_enable_windowing ([
		sdl3
	] ++ lib.optionals stdenv.hostPlatform.isLinux [
		libglvnd
		libgbm
		libffi
		cairo

		libxau
		libxdmcp
		libxcb
		libx11
		libxrandr
		libxkbcommon

		wayland-scanner
		wayland-protocols
		egl-wayland
		wayland
		libdecor
	]);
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

	buildInputs = lib.optionals opts.lak_enable_windowing ([
		sdl3
	] ++ lib.optionals stdenv.hostPlatform.isLinux [
		libxkbcommon
		wayland
	] ++ lib.optionals subprojects.needsVulkan [
		vulkan-loader
	]);

	mesonFlags = meson2nix.optionsToFlags options;

	postPatch = subprojects.postPatch;

	postFixup = lib.optionalString subprojects.needsVulkan (lib.strings.join " " (lib.forEach vulkanInstallTargets (b: ''
		wrapProgram $out/bin/${b} \
			--set LD_LIBRARY_PATH "${lib.makeLibraryPath [ vulkan-loader ]}"
	'')));
})
