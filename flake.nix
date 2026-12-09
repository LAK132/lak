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
			meson2nix = pkgs.callPackage ./nix/meson2nix.nix {};
		in
		{
			meson2nix = meson2nix;
			lak = pkgs.callPackage ./package.nix { inherit meson2nix; };
			default = self.packages.${system}.lak;
		});
	};
}
