{
	inputs = {
		nixpkgs.url = "github:nixos/nixpkgs?ref=nixos-unstable";
		lak-meson2nix = {
			url = "github:LAK132/lak?ref=82da0d26b57733da662e5bafe39dfb20acb8f7da";
			inputs.nixpkgs.follows = "nixpkgs";
		};
	};

	outputs = { self, nixpkgs, lak-meson2nix }:
	let
		lib = nixpkgs.lib;
		forAllSystems = lib.genAttrs lib.platforms.linux;
	in
	{
		packages = forAllSystems (system:
		let
			meson2nix = lak-meson2nix.packages.${system}.meson2nix;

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
				(meson2nix.makeBool "lak_enable_stb_image_write" true);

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

			pkgs = nixpkgs.legacyPackages.${system};
			cross-pkgs = crossSystem: import nixpkgs {
				localSystem = system;
				crossSystem = crossSystem;
			};
			# use llvm specifically to work around an issue with std::regex blowing
			# up the stack with gcc
			pkgs-windows-x86_64  = cross-pkgs pkgs.lib.systems.examples.mingw-ucrt-x86_64-llvm;
			pkgs-windows-aarch64 = cross-pkgs pkgs.lib.systems.examples.mingw-ucrt-aarch64;
			pkgs-linux-x86_64    = cross-pkgs pkgs.lib.systems.examples.gnu64;
			pkgs-linux-aarch64   = cross-pkgs pkgs.lib.systems.examples.aarch64-multiplatform;

			overrideOptions =
				if pkgs.stdenv.hostPlatform.isWindows then options-windows else
				if pkgs.stdenv.hostPlatform.isLinux then options-linux else
				if pkgs.stdenv.hostPlatform.isDarwin then options-darwin else
				{};
		in
		{
			meson2nix = pkgs.callPackage ./nix/meson2nix.nix {};
			lak = pkgs.callPackage ./package.nix {
				inherit meson2nix overrideOptions;
			};
			lak-windows-x86_64 = pkgs-windows-x86_64.callPackage ./package.nix {
				inherit meson2nix;
				overrideOptions = options-windows //
					(static-windows-options pkgs-windows-x86_64);
				preferStatic = true;
			};
			lak-windows-aarch64 = pkgs-windows-aarch64.callPackage ./package.nix {
				inherit meson2nix;
				overrideOptions = options-windows //
					(static-windows-options pkgs-windows-aarch64);
				preferStatic = true;
			};
			lak-linux-x86_64 = pkgs-linux-x86_64.callPackage ./package.nix {
				inherit meson2nix;
				overrideOptions = options-linux;
			};
			lak-linux-aarch64 = pkgs-linux-aarch64.callPackage ./package.nix {
				inherit meson2nix;
				overrideOptions = options-linux;
			};
			default = self.packages.${system}.lak;
		});
	};
}
