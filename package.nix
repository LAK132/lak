{
	pkgs,
	stdenv,
	lib,

	enableSDL3 ? stdenv.hostPlatform.isUnix,
	enableX11 ? stdenv.hostPlatform.isLinux,
	enableWayland ? stdenv.hostPlatform.isLinux,

	meson2nix,
	overrideOptions ? {},
	extraMesonFlags ? [],
	preferStatic ? false,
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
	meta = {
		maintainers = [{
			name = "LAK132";
			github = "LAK132";
			githubId = 1386467;
		}];
		platforms =
			lib.platforms.linux ++
			lib.platforms.darwin ++
			lib.platforms.windows;
	};

	src = ./.;

	# runs out of ram in release builds
	mesonBuildType = "debug";

	depsBuildBuild = [
		pkgs.buildPackages.stdenv.cc
	];

	nativeBuildInputs = (with pkgs.buildPackages; [
		git
		meson
		ninja
		cmake
		pkg-config
		python3
	] ++ lib.optionals stdenv.hostPlatform.isUnix [
		makeWrapper
	]) ++ (with pkgs; lib.optionals opts.lak_enable_windowing ([
	] ++ lib.optionals enableSDL3 [
		sdl3
	] ++ lib.optionals stdenv.hostPlatform.isLinux [
		libglvnd
		libgbm
		libffi
		cairo
	] ++ lib.optionals enableX11 [
		libxau
		libxdmcp
		libxcb
		libx11
		libxrandr
		libxkbcommon
	] ++ lib.optionals enableWayland [
		wayland-scanner
		wayland-protocols
		egl-wayland
		wayland
		libdecor
	]));

	buildInputs = with pkgs; lib.optionals opts.lak_enable_windowing ([
	] ++ lib.optionals enableSDL3 [
		sdl3
	] ++ lib.optionals enableX11 [
		libxkbcommon
	] ++ lib.optionals enableWayland [
		wayland
	] ++ lib.optionals subprojects.needsVulkan [
		vulkan-loader
	]);

	NIX_CFLAGS_LINK = lib.optionalString (stdenv.hostPlatform.isWindows && preferStatic) (
		if (stdenv.cc.isGNU or false) || ((stdenv.cc.isClang or false) && ((stdenv.cc.libcxx or null) == null)) then
			"-static -static-libgcc -static-libstdc++"
		else if (stdenv.cc.isClang or false) && ((stdenv.cc.libcxx or null) != null) then
			"-static"
		else
			""
	);

	mesonFlags =
		options.mesonFlags ++
		(lib.optionals preferStatic [(lib.mesonOption "prefer_static" "true")]) ++
		extraMesonFlags;

	postPatch = subprojects.postPatch;

	postFixup = lib.optionalString (stdenv.hostPlatform.isUnix && subprojects.needsVulkan) (lib.strings.join " " (lib.forEach vulkanInstallTargets (b: ''
		wrapProgram "$out/bin/${b}" \
			--set LD_LIBRARY_PATH "${lib.makeLibraryPath [ pkgs.vulkan-loader ]}"
	''))) + lib.optionalString stdenv.hostPlatform.isMinGW ''
		mkdir -p "$out/lib"
		mkdir -p "$out/bin"
		find "$out/lib" -name \*.dll -exec cp -f -t "$out/bin" {} \;
		find "$out/bin" -name \*.dll.a -exec rm -f {} \;
		rm -rf "$out/lib"
	'';
})
