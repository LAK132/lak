{
	stdenv,
	pkgs,
	wrap2nix,

	lak_install_targets,
	lak_enable_windowing,
	lak_renderer,
	cobalt_renderer,
	cobalt_use_vvl,
	lak_enable_llvm,
	llvm_from_source,
	lak_enable_lmdb,
	lak_enable_lua,
	lak_enable_glm,
	lak_enable_imgui,
	lak_enable_libfive,
	lak_enable_libgphoto2,
	lak_enable_openvr,
	lak_enable_stb,
	lak_enable_godot_cpp,
}:

let
	nixWraps = (import ./wraps.nix { inherit pkgs wrap2nix; });

	needsCobalt =
		lak_enable_windowing &&
		(pkgs.lib.filter (rnd: rnd == "cobalt") lak_renderer) != [];

	needsVulkan =
		needsCobalt &&
		(pkgs.lib.filter (rnd: rnd == "Vulkan") cobalt_renderer) != [];

	wraps = pkgs.lib.optionals needsCobalt [
		(import ./cobalt.nix {
			inherit stdenv pkgs wrap2nix cobalt_use_vvl;
		})
	] ++ (pkgs.lib.forEach ([
		# "emsdk"
		# "libpng-1.6.38"
		# "zlib-1.2.13"
	] ++ pkgs.lib.optionals lak_enable_windowing [
	] ++ pkgs.lib.optionals (lak_enable_llvm && llvm_from_source) [
		"llvm-15.0.1"
	] ++ pkgs.lib.optionals lak_enable_lmdb [
		"lmdb-0.9.31"
	] ++ pkgs.lib.optionals lak_enable_lua [
		"lua-5.4.4"
	] ++ pkgs.lib.optionals lak_enable_glm [
		"glm-1.0.2"
	] ++ pkgs.lib.optionals lak_enable_imgui [
		"imgui_club"
		"imgui-node-editor"
		"imgui"
		"ImGuiColorTextEdit"
		"implot"
		"implot3d"
		"ImFileDialog"
	] ++ pkgs.lib.optionals lak_enable_libfive [
		"boost-1.80.0"
		"eigen-3.4.0"
		"libfive-6f844b1"
	] ++ pkgs.lib.optionals lak_enable_libgphoto2 [
		"libgphoto2"
	] ++ pkgs.lib.optionals lak_enable_openvr [
		"openvr-2.12.14"
	] ++ pkgs.lib.optionals (lak_enable_stb || lak_enable_imgui) [
		"stb-f1c79c0"
	] ++ pkgs.lib.optionals lak_enable_godot_cpp [
		"godot-cpp-4.5.0"
	]) (w: nixWraps.wrap ./../. w));
in
{
	needsCobalt = needsCobalt;
	needsVulkan = needsVulkan;
	postPatch = pkgs.lib.optionalString (wrap2nix != null)
		(pkgs.lib.concatMapStrings nixWraps.symlinkSubproject wraps);
}
