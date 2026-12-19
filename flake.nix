{
	inputs = {
		nixpkgs.url = "github:nixos/nixpkgs?ref=nixos-unstable";
		# lak-meson2nix = {
		# 	url = "github:LAK132/lak?ref=82da0d26b57733da662e5bafe39dfb20acb8f7da";
		# 	inputs.nixpkgs.follows = "nixpkgs";
		# };
	};

	# outputs = { self, nixpkgs, lak-meson2nix }:
	outputs = { self, nixpkgs }:
	let
		lib = nixpkgs.lib;

		nativeSystems = lib.platforms.linux ++ lib.platforms.darwin ++ lib.platforms.windows;
		forAllNativeSystems = lib.genAttrs nativeSystems;
		crossSystems = {
			"cross-x86_64-linux" = lib.systems.examples.gnu64;
			"cross-aarch64-linux" = lib.systems.examples.aarch64-multiplatform;
			# use llvm specifically to work around an issue with std::regex blowing
			# up the stack with gcc
			"cross-x86_64-windows" = lib.systems.examples.mingw-ucrt-x86_64-llvm;
			"cross-aarch64-windows" = lib.systems.examples.mingw-ucrt-aarch64;
		};
		forAllCrossSystems = x: builtins.mapAttrs x crossSystems;

		forAllPackages = packages:
			forAllNativeSystems (buildSystem:
				(packages buildSystem buildSystem) //
				(forAllCrossSystems (hostShort: hostSystem:
					packages buildSystem hostSystem)));
		forAllApps = packages: apps:
			(forAllNativeSystems (buildSystem:
				(apps packages.${buildSystem}) //
				(forAllCrossSystems (hostShort: hostSystem:
					apps packages.${buildSystem}.${hostShort}))));

		programs = {
			ball-game     = "roll the ball around to collect all the coins";
			lisk-repl     = "lisk repl";

			# demo programs
			basic_program = "basic program (demo)";
			colour-demo   = "colour demo (demo)";
			hello-cobalt  = "hello cobalt (demo)";

			# file viewers
			mdc-view      = "MDC raw image viewer";
			nbt-view      = "NBT file viewer";
			tiff-view     = "TIFF image viewer";
			x3f-view      = "X3F raw image viewer";

			# conversion utilities
			asc2csv       = "ASC to CSV converter";
			ebnf2cpp      = "eBNF to C++ converter";
			mdc2png       = "MDC to PNG converter";
			options2nix   = "meson options to nix attr converter";
			wrap2nix      = "meson wrap to nix attr converter";

			lak_test      = "lak:: test suite";
		};

		packages = forAllPackages (buildSystem: hostSystem:
		let
			buildPackages = nixpkgs.legacyPackages.${buildSystem};
			hostPackages =
				if buildSystem == hostSystem
				then buildPackages
				else import nixpkgs {
					localSystem = buildSystem;
					crossSystem = hostSystem;
					overlays = [
						(final: prev: {
							ibus = if (final.stdenv.hostPlatform.isLinux && final.stdenv.buildPlatform != final.stdenv.hostPlatform)
								then prev.ibus.overrideAttrs (old: {
									makeFlags = (old.makeFlags or []) ++ [
										"VALAFLAGS=--vapidir=${buildPackages.ibus.dev}/share/vala/vapi"
									];
									postConfigure = (old.postConfigure or "") + ''
										substituteInPlace Makefile --replace-fail "tools " ""
									'';
								})
								else prev.ibus;
						})
					];
				};

			# meson2nix = lak-meson2nix.packages.${buildSystem}.meson2nix;
			meson2nix = hostPackages.buildPackages.callPackage ./nix/meson2nix.nix {};

			default-options =
				(meson2nix.makeBool "lak_enable_tests" true) //
				(meson2nix.makeBool "lak_enable_examples" true) //
				(meson2nix.makeBool "lak_enable_windowing" true) //
				(meson2nix.makeCombo "lak_backend" "sdl3") //
				(meson2nix.makeArray "lak_renderer" ["softrender" "opengl" "cobalt"]) //
				(meson2nix.makeBool "lak_enable_glm" true) //
				(meson2nix.makeBool "lak_enable_imgui" true) //
				(meson2nix.makeBool "lak_enable_stb" true) //
				(meson2nix.makeBool "lak_enable_stb_image" true) //
				(meson2nix.makeBool "lak_enable_stb_image_write" true) //
				(if programs != null
					then (meson2nix.makeArray "lak_install_targets" ((lib.attrNames programs) ++ ["cobalt"])) else {});

			options-windows = default-options //
				(meson2nix.makeCombo "lak_backend" "win32") //
				(meson2nix.makeArray "cobalt_support" ["Win32"]) //
				(meson2nix.makeArray "cobalt_renderer" [
					# "Direct3D11" # missing enums under mingw
					# "Direct3D12" # requires mc.exe
					"OpenGL3"
					"OpenGL4"
					"Vulkan"
				]);
			static-windows-options = pkgs:
			let
				stdenv = pkgs.stdenv;
				toolchain = pkgs.callPackage ./nix/toolchain.nix {};
			in
			(meson2nix.makeArray "toolchain_license_files"
				(if stdenv.hostPlatform.isMinGW then [
					"mingw:${toolchain.mingwLicenses}/COPYING"
					"mingw:${toolchain.mingwLicenses}/COPYING.MinGW-w64/COPYING.MinGW-w64.txt"
					"mingw:${toolchain.mingwLicenses}/COPYING.MinGW-w64-runtime/COPYING.MinGW-w64-runtime.txt"
					"mcfgthreads:${toolchain.mcfgthreadsLicenses}/LICENSE.md"
					"mcfgthreads:licenses:${toolchain.mcfgthreadsLicenses}/licenses/gcc-exception-3.1.txt"
					"mcfgthreads:licenses:${toolchain.mcfgthreadsLicenses}/licenses/gpl-3.0.txt"
					"mcfgthreads:licenses:${toolchain.mcfgthreadsLicenses}/licenses/lgpl-3.0.txt"
				] ++ (if stdenv.cc.isGNU then [
						"gcc:${toolchain.gccLicenses}/COPYING3"
						"gcc:${toolchain.gccLicenses}/COPYING.RUNTIME"
					] else if stdenv.cc.isClang then [
					] ++ (if (stdenv.cc.libcxx or null) != null then [
							"llvm-libcxx:${toolchain.llvmLicenses}/libcxx/LICENSE.TXT"
						] else [
							"gcc:${toolchain.gccLicenses}/COPYING3"
							"gcc:${toolchain.gccLicenses}/COPYING.RUNTIME"
						]) else [
					]) else [
				]));
			options-linux = default-options //
				(meson2nix.makeArray "cobalt_support" ["Xlib" "XCB" "Wayland"]) //
				(meson2nix.makeArray "cobalt_renderer" ["OpenGL3" "OpenGL4" "Vulkan"]);
			options-darwin = default-options //
				(meson2nix.makeArray "cobalt_support" ["AppKit"]) //
				(meson2nix.makeArray "cobalt_renderer" ["OpenGL3" "Vulkan"]);

			staticStdlib = hostPackages.stdenv.hostPlatform.isMinGW && hostPackages.stdenv.hostPlatform.libc == "ucrt";
			overrideOptions =
				if hostPackages.stdenv.hostPlatform.isWindows
					then (if staticStdlib
						then options-windows // (static-windows-options hostPackages)
						else options-windows)
				else if hostPackages.stdenv.hostPlatform.isLinux
					then options-linux
				else if hostPackages.stdenv.hostPlatform.isDarwin
					then options-darwin
				else
					{};

			lak = hostPackages.callPackage ./package.nix {
				inherit meson2nix overrideOptions staticStdlib;
			};
		in
		{
			inherit buildSystem buildPackages hostSystem hostPackages;

			meson2nix = hostPackages.callPackage ./nix/meson2nix.nix {};

			inherit lak;
			default = lak;
		});

		apps =
			(forAllApps packages (pkgs:
				builtins.mapAttrs (name: desc:
				let
					hostPlatform = pkgs.hostPackages.stdenv.hostPlatform;
					exe = hostPlatform.extensions.executable;
					emu = hostPlatform.emulator (pkgs.buildPackages // {
						winePackagesFor = _: {
							minimal = pkgs.buildPackages.wineWow64Packages.stable;
						};
					});
					wrapped = pkgs.buildPackages.writeShellScriptBin "${name}" ''
						export WINEPREFIX=$(mktemp -d "''${XDG_RUNTIME_DIR:-/tmp}/lak-${name}.XXXXXX")
						cleanup() {
							rm -rf "$WINEPREFIX"
						}
						trap cleanup EXIT
						export WINEDLLOVERRIDES="mscoree,mshtml="
						if [ -n "''${WAYLAND_DISPLAY:-}" ]; then
							unset DISPLAY
						fi
						${emu} "${pkgs.lak}/bin/${name}${exe}" "$@"
					'';
				in
				{
					type = "app";
					program = if pkgs.buildSystem == pkgs.hostSystem
						then "${pkgs.lak}/bin/${name}${exe}"
						else "${wrapped}/bin/${name}";
					meta.description = desc;
				}) programs));
	in
	{
		inherit packages apps;
	};
}
