{
	stdenv,
	pkgs,
	meson2nix,
	options,
}:

let
	nixWraps = (import ./wraps.nix { inherit pkgs meson2nix; });
	nixOptions = (import ./options.nix { inherit pkgs meson2nix; });

	opts = nixOptions.asAttrSet options;

	needsCobalt =
		opts.lak_enable_windowing &&
		(pkgs.lib.filter (rnd: rnd == "cobalt") opts.lak_renderer) != [];

	needsVulkan =
		needsCobalt &&
		(pkgs.lib.filter (rnd: rnd == "Vulkan") opts.cobalt_renderer) != [];

	wraps = pkgs.lib.optionals needsCobalt [
		(import ./cobalt.nix {
			inherit stdenv pkgs meson2nix;
			cobalt_use_vvl = false;
		})
	] ++ (pkgs.lib.forEach ([
		# "emsdk"
		# "libpng-1.6.38"
		# "zlib-1.2.13"
	] ++ pkgs.lib.optionals opts.lak_enable_windowing [
	] ++ pkgs.lib.optionals (opts.lak_enable_llvm && opts.llvm_from_source) [
		"llvm-15.0.1"
	] ++ pkgs.lib.optionals opts.lak_enable_lmdb [
		"lmdb-0.9.31"
	] ++ pkgs.lib.optionals opts.lak_enable_lua [
		"lua-5.4.4"
	] ++ pkgs.lib.optionals opts.lak_enable_glm [
		"glm-1.0.2"
	] ++ pkgs.lib.optionals opts.lak_enable_imgui [
		"imgui_club"
		"imgui-node-editor"
		"imgui"
		"ImGuiColorTextEdit"
		"implot"
		"implot3d"
		"ImFileDialog"
	] ++ pkgs.lib.optionals opts.lak_enable_libfive [
		"boost-1.80.0"
		"eigen-3.4.0"
		"libfive-6f844b1"
	] ++ pkgs.lib.optionals opts.lak_enable_libgphoto2 [
		"libgphoto2"
	] ++ pkgs.lib.optionals opts.lak_enable_openvr [
		"openvr-2.12.14"
	] ++ pkgs.lib.optionals (opts.lak_enable_stb || opts.lak_enable_imgui) [
		"stb-f1c79c0"
	] ++ pkgs.lib.optionals opts.lak_enable_godot_cpp [
		"godot-cpp-4.5.0"
	]) (w: nixWraps.wrap ./../. w));
in
{
	needsCobalt = needsCobalt;
	needsVulkan = needsVulkan;
	postPatch = pkgs.lib.optionalString (meson2nix != null)
		(pkgs.lib.concatMapStrings nixWraps.symlinkSubproject wraps);
}
