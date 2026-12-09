{
	pkgs,
	meson2nix,
}:

let
	readWrap = w: import (pkgs.runCommand "wrap2nix" {} ''${meson2nix}/bin/wrap2nix ${w} $out'');

	wrapDiff = parent: name: wrap: src: if wrap?diff_files then (pkgs.applyPatches {
		name = "patched-${name}";
		src = src;
		patches = pkgs.lib.forEach (pkgs.lib.flatten [wrap.diff_files]) (diff: "${parent}/subprojects/packagefiles/${diff}");
	}) else src;

	wrapPatch = parent: wrap: if wrap?patch_directory then ''
		cp -r "${parent}/subprojects/packagefiles/${wrap.patch_directory}/." "$out/"
	'' else "";

	wrapGit = parent: name: wrap-git:
		wrapDiff parent name wrap-git (pkgs.fetchgit {
			url = wrap-git.url;
			rev = wrap-git.revision;
			hash = wrap-git.nix-hash;
			deepClone = if wrap-git?depth then wrap-git.depth != "1" else false;
			postFetch = wrapPatch parent wrap-git;
		});

	wrapFile = parent: name: wrap-file:
		wrapDiff parent name wrap-file (pkgs.fetchzip {
			name = name;
			url = wrap-file.source_url;
			hash = wrap-file.nix-hash;
			postFetch = wrapPatch parent wrap-file;
			stripRoot = true; # :TODO:
		});

	wrap = parent: name:
		let
			wrap-nix1 = readWrap "${parent}/subprojects/${name}.wrap";
			wrap-nix = if wrap-nix1?wrap-redirect
				then readWrap "${parent}/subprojects/${wrap-nix1.wrap-redirect.filename}"
				else wrap-nix1;
			src =
				if wrap-nix?wrap-git  then (wrapGit  parent name wrap-nix.wrap-git) else
				if wrap-nix?wrap-file then (wrapFile parent name wrap-nix.wrap-file) else
				null;
		in
		{
			name = name;
			src = src;
		};

	symlinkWrap = d: w: ''
		ln -s "${w.src}" "${d}/${w.name}"
	'';

	symlinkSubproject = w: symlinkWrap "subprojects" w;
in
{
	readWrap = readWrap;
	wrap = wrap;
	symlinkWrap = symlinkWrap;
	symlinkSubproject = symlinkSubproject;
}
