{
	meson2nix,
	overrideOptions,
}:

let
	defaultOptions = (meson2nix.readOptions ./../meson_options.txt);
	flagOptions =
		(meson2nix.makeBool "cobalt_cmake_no_download" true) // overrideOptions;
	fullOptions = defaultOptions // flagOptions;
in
{
	mesonFlags = meson2nix.optionsToFlags flagOptions;
	options = meson2nix.optionsToAttrs fullOptions;
}
