{
	stdenv,
	pkgs,
	meson2nix,
	cobalt_use_vvl,
}:

let
	cobaltCacheDir = "External/Cache";

	cobaltWrapBase = meson2nix.fetchWrap ./../subprojects "Cobalt";
	cobaltWrap = if stdenv.hostPlatform.isMinGW
		then meson2nix.wrapApplyPatches cobaltWrapBase [
			./../subprojects/packagefiles/cobalt/0001-Don-t-cross-compile-Direct3D12-renderer.patch
			./../subprojects/packagefiles/cobalt/0002-Don-t-cross-compile-PDBs.patch
		]
		else cobaltWrapBase;

	cobaltDep = name: src: { name = name; src = src; };
	symlinkCobaltDep = w: meson2nix.symlinkWrap "$out/${cobaltCacheDir}" w;

	cobaltDepFromGit = out: repo:
		cobaltDep out (pkgs.fetchgit repo);
	cobaltDepFromGitPatched = name: repo: patches:
		cobaltDep name (pkgs.applyPatches {
			name = "patched-${name}";
			src = pkgs.fetchgit repo;
			patches = patches;
		});
	cobaltDepFromGitHub = out: repo:
		cobaltDep out (pkgs.fetchFromGitHub repo);
	cobaltDepFromGitHubPatched = name: repo: patches:
		cobaltDep name (pkgs.applyPatches {
			name = "patched-${name}";
			src = pkgs.fetchFromGitHub repo;
			patches = patches;
		});
	cobaltDepZip = name: zip: cobaltDep name (pkgs.fetchzip zip);
	cobaltDepUrl = name: url: cobaltDep name (pkgs.fetchurl url);

	cobaltDeps = [
		# General Utility Libraries
		(cobaltDepFromGitHubPatched "zlib" {
			owner = "madler";
			repo = "zlib";
			rev = "v1.3.1";
			hash = "sha256-TkPLWSN5QcPlL9D0kc/yhH0/puE9bFND24aj5NVDKYs=";
		} [ (pkgs.fetchpatch {
			url = "https://github.com/savushkin-r-d/zlib/commit/feee7dd9d6559571e9821493f890df73422f9f8e.patch";
			hash = "sha256-4g1esOXzwi8uKaZqbgWRvCioE53AKU4XeCvYa26qklA=";
		}) ])
		(cobaltDepFromGitHub "libpng" {
			owner = "pnggroup";
			repo = "libpng";
			rev = "v1.6.51";
			hash = "sha256-4txg9W8LqdCtvVZ2hZGyWRVTDxTIn7Mtl9joBrUtFZI=";
		})
		(cobaltDepFromGitHubPatched "gli" {
			owner = "g-truc";
			repo = "gli";
			rev = "3542f8830178061e0661f5df1e89d36ba7d7b0ab";
			hash = "sha256-EbDwbIsf4qu60FCMJUv4KNu/UoyM7grpEwd0+9A4O6I=";
		} [ (pkgs.fetchpatch {
			url = "https://github.com/g-truc/gli/pull/164.patch";
			hash = "sha256-PX3wXLSjtvhKK6Or9rRTgb3OPFbOxUyr30sIaPp3+VY=";
		}) ])

		# Math Libraries
		(cobaltDepFromGitHub "glm" {
			owner = "g-truc";
			repo = "glm";
			rev = "1.0.2";
			hash = "sha256-2xKv1nO+OdwA0r+I9OZ+OCL9dJFg/LJsQfIvIF76vc0=";
		})
		(cobaltDepZip "half" {
			url = "mirror://sourceforge/half/2.2.0/half-2.2.0.zip";
			hash = "sha256-ZdGgBMZylFgkvs/XVBnvgBY2EYSHRLY3S4YwXjshpOY=";
			stripRoot = false;
		})

		# OpenGL Libraries
		(cobaltDepFromGitHub "OpenGLRegistry" {
			owner = "KhronosGroup";
			repo = "OpenGL-Registry";
			rev = "8f9b0ca1a8eafa2cebde3ff982629e7913d2817f";
			hash = "sha256-1iNsFYyQGiptEGJMi9XtF0zETZLtCiM9uN06/Pnno5I=";
		})

		# Shader Utilities
		(cobaltDepFromGitHub "SPIRV-Cross" {
			owner = "KhronosGroup";
			repo = "SPIRV-Cross";
			rev = "9daa7fe0a36dbe5c5b810d74d2cc43b202407d57";
			hash = "sha256-VPTwAfxu2bY22D+HdzmvmSUwTMaBApmY76N7vHBfzVY=";
		})
		(cobaltDepFromGitHub "SPIRV-Headers" {
			owner = "KhronosGroup";
			repo = "SPIRV-Headers";
			rev = "sdk-1.3.216.0";
			hash = "sha256-qYhFoRrQOlvYvVXhIFsa3dZuORDpZyVC5peeYmGNimw=";
		})
		(cobaltDepFromGitHubPatched "SPIRV-Tools" {
			owner = "KhronosGroup";
			repo = "SPIRV-Tools";
			rev = "sdk-1.3.216.0";
			hash = "sha256-NWpFSRoxtYWi+hLUt9gpw0YScM3shcUwv9yUmbivRb0=";
		} [
			"${cobaltWrap.src}/External/ShaderUtilities/SPIRV-Tools.patch"
		])
		(cobaltDepFromGitHub "glslang" {
			owner = "KhronosGroup";
			repo = "glslang";
			rev = "11.10.0";
			hash = "sha256-sjidkiPtRADhyOEKDb2cHCBXnFjLwk2F5Lppv5/fwNQ=";
		})

		# Vulkan Libraries
		(cobaltDepFromGitHub "Vulkan-Headers" {
			owner = "KhronosGroup";
			repo = "Vulkan-Headers";
			rev = "v1.3.261";
			hash = "sha256-zKHew7SGUq1C3XGp/HrCle6KyqB4cziPcTYVqAr814s=";
		})
		(cobaltDepFromGitHubPatched "Vulkan-Loader" {
			owner = "KhronosGroup";
			repo = "Vulkan-Loader";
			rev = "v1.3.261";
			hash = "sha256-5QCVHfvjE98EnL2Dr7g9fdrJAg+np1Q6hgqcuZCWReQ=";
		} [
			"${cobaltWrap.src}/External/VulkanLibraries/Vulkan-Loader.patch"
		])
		(cobaltDepFromGitHub "VulkanMemoryAllocator" {
			owner = "GPUOpen-LibrariesAndSDKs";
			repo = "VulkanMemoryAllocator";
			rev = "v3.4.0";
			hash = "sha256-LBZJcom7G7maF9wpUVeVEJQAJwGy6365INk3VD0/0PM=";
		})
	] ++ pkgs.lib.optionals cobalt_use_vvl [
		# Vulkan Libraries
		(cobaltDepFromGitHubPatched "Vulkan-ValidationLayers" {
			owner = "KhronosGroup";
			repo = "Vulkan-ValidationLayers";
			rev = "v1.4.336";
			hash = "sha256-EuXKMGZ9gaTySwX1/6iON5owLaBo1vodDWcOz69mP/4=";
		} [
			"${cobaltWrap.src}/External/VulkanLibraries/Vulkan-ValidationLayers.patch"
		])
	# ] ++ pkgs.lib.optionals (sdl3 == null) [
	] ++ pkgs.lib.optionals true [
		(cobaltDepFromGitHub "sdl3" {
			owner = "libsdl-org";
			repo = "SDL";
			rev = "release-3.4.0";
			hash = "sha256-/A1y/NaZVebzI58F4TlwtDwuzlcA33Y1YuZqd5lz/Sk=";
		})
	] ++ pkgs.lib.optionals stdenv.hostPlatform.isLinux [
	] ++ pkgs.lib.optionals stdenv.hostPlatform.isDarwin [
		# Vulkan Libraries
		(cobaltDepUrl "VulkanSDK" {
			url = "https://sdk.lunarg.com/sdk/download/1.4.341.0/mac/vulkan_sdk.zip";
			hash = "sha256-O4r399t0tL2gLckVA87CiKtwrr/ic/+Yu4zrq/BLGW4=";
		})
	] ++ pkgs.lib.optionals (stdenv.hostPlatform.isWindows && !stdenv.hostPlatform.isMinGW) [
		# Direct3D12 Libraries
		(cobaltDepFromGitHubPatched "PixEvents" {
			owner = "Microsoft";
			repo = "PixEvents";
			rev = "3a7e70dde7bf54f02f9d2e9dd6d3350c6cfb962f";
			hash = "sha256-KvJjdAwtCb+vibu3F+kiivtelsYMSZgg/mysa4K/2CE=";
		} [
			"${cobaltWrap.src}/External/Direct3D12Libraries/PixEvents/PixEvents.patch"
		])
		(cobaltDepFromGitHubPatched "DXSamples" {
			owner = "Microsoft";
			repo = "DirectX-Graphics-Samples";
			rev = "1704d8883ea74a73d332516bb6d990a134abaebd";
			hash = "sha256-BTBjkBgaop3uExN0YlythyU95v1Uic7IJEk/aYszAVI=";
			nativeBuildInputs = [ pkgs.dos2unix ];
			postFetch = ''
				dos2unix "$out/Libraries/D3DX12Residency/d3dx12Residency.h"
			'';
		} [
			"${cobaltWrap.src}/External/Direct3D12Libraries/D3DX12Residency.patch"
		])
		(cobaltDepFromGitHub "DirectX-Headers" {
			owner = "Microsoft";
			repo = "DirectX-Headers";
			rev = "v1.606.3-r1";
			hash = "sha256-Mcr7idQQ1/WFMK7jQpJmJAWSqNhsV+i3uuoBuPfZtGM=";
		})
		(cobaltDepFromGitHub "D3D12MemoryAllocator" {
			owner = "GPUOpen-LibrariesAndSDKs";
			repo = "D3D12MemoryAllocator";
			rev = "eace86c42911c8812841043d8f34c7574acee7da";
			hash = "sha256-jQBzUyIz5S+MK5C9rN9jusnJ7MwxBVtf/oUon3PvbEw=";
		})
		(cobaltDepZip "DirectXShaderCompilerOfficial" {
			url = "https://github.com/microsoft/DirectXShaderCompiler/releases/download/v1.9.2602/dxc_2026_02_20.zip";
			hash = "sha256-lc3yr3BQs7qiFClJJNM4PBkYfwvQenHko0jzCy/8ZS8=";
			stripRoot = false;
		})
	];

	symlinkCobaltDeps = pkgs.lib.concatMapStrings symlinkCobaltDep cobaltDeps;

	cobalt = {
		name = "Cobalt";
		src = pkgs.runCommand "modified-cobalt" { } ''
			mkdir -p "$out"
			mkdir -p "$out/${cobaltCacheDir}"
			cp -r "${cobaltWrap.src}/." "$out/"
			${symlinkCobaltDeps}
		'';
	};
in
cobalt
