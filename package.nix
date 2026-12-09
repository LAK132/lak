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
	subprojects = (import ./nix/subprojects.nix {
		inherit stdenv pkgs meson2nix overrideOptions;
	});
	options = (import ./nix/options.nix { inherit meson2nix overrideOptions; });
	opts = options.options;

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

	nativeBuildInputs = [
		git
		meson
		ninja
		gcc
		cmake
		pkg-config
		python3
		makeWrapper
	] ++ lib.optionals opts.lak_enable_windowing ([
		sdl3
	] ++ lib.optionals stdenv.hostPlatform.isLinux [
		libglvnd
		libgbm
		libffi
		cairo
		# X11
		libxau
		libxdmcp
		libxcb
		libx11
		libxrandr
		libxkbcommon
		# Wayland
		wayland-scanner
		wayland-protocols
		egl-wayland
		wayland
		libdecor
	]);

	buildInputs = lib.optionals opts.lak_enable_windowing ([
		sdl3
	] ++ lib.optionals stdenv.hostPlatform.isLinux [
		# X11
		libxkbcommon
		# Wayland
		wayland
	] ++ lib.optionals subprojects.needsVulkan [
		vulkan-loader
	]);

	mesonFlags = options.mesonFlags;

	postPatch = subprojects.postPatch;

	postFixup = lib.optionalString subprojects.needsVulkan (lib.strings.join " " (lib.forEach vulkanInstallTargets (b: ''
		wrapProgram $out/bin/${b} \
			--set LD_LIBRARY_PATH "${lib.makeLibraryPath [ vulkan-loader ]}"
	'')));
})
