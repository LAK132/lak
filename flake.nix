{
	inputs = {
		nixpkgs.url = "github:nixos/nixpkgs?ref=nixos-unstable";
	};

	outputs = { self, nixpkgs }:
	let
		lib = nixpkgs.lib;
		forAllSystems = lib.genAttrs lib.platforms.linux;
	in
	{
		packages = forAllSystems (system:
		let
			pkgs = nixpkgs.legacyPackages.${system};
			meson2nix = pkgs.callPackage ./nix/package.nix {};
			options2nix = pkgs.callPackage ./nix/options.nix { meson2nix = meson2nix; };
			options = (options2nix.readOptions ./meson_options.txt) // {
				cobalt_cmake_no_download = {
					type = "boolean";
					value = true;
				};
			};
		in
		{
			meson2nix = meson2nix;
			lak = pkgs.callPackage ./package.nix {
				meson2nix = meson2nix;
				options = options;
			};
			default = self.packages.${system}.lak;
		});
	};
}
