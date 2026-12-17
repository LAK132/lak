{
	pkgs ? import <nixpkgs> {}
}:
pkgs.callPackage ./package.nix {
	meson2nix = pkgs.callPackage ./nix/meson2nix.nix {};
}
