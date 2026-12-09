{
	pkgs,
	stdenv,
	lib,
	git,
	meson,
	ninja,
	gcc,
	cmake,
	pkg-config,
	python3,
}:

let
	pkg = stdenv.mkDerivation (finalAttrs: {
		pname = "meson2nix";
		version = "v0.1.5";
		meta.maintainers = [{
			name = "LAK132";
			github = "LAK132";
			githubId = 1386467;
		}];

		src = ./../.;

		nativeBuildInputs = [
			git
			meson
			ninja
			gcc
			cmake
			pkg-config
			python3
		];

		mesonFlags = [
			(lib.mesonOption "lak_install_targets" "wrap2nix,options2nix")
			(lib.mesonBool "lak_enable_tests" false)
			(lib.mesonBool "lak_enable_examples" false)
			(lib.mesonOption "lak_bounds_checks" "always")
			(lib.mesonBool "lak_enable_windowing" false)
			(lib.mesonBool "lak_enable_llvm" false)
			(lib.mesonBool "lak_enable_lmdb" false)
			(lib.mesonBool "lak_enable_lua" false)
			(lib.mesonBool "lak_enable_glm" false)
			(lib.mesonBool "lak_enable_imgui" false)
			(lib.mesonBool "lak_enable_libfive" false)
			(lib.mesonBool "lak_enable_libgphoto2" false)
			(lib.mesonBool "lak_enable_openvr" false)
			(lib.mesonBool "lak_enable_stb" false)
			(lib.mesonBool "lak_enable_godot_cpp" false)
		];
	});

	wrap2nix = "${pkg}/bin/wrap2nix";
	readWrap = w: import (pkgs.runCommand "wrap2nix" {} ''${wrap2nix} "${w}" "$out"'');

	applyWrapDiffs = parent: name: wrap: src: if wrap?diff_files then (pkgs.applyPatches {
		name = "patched-${name}";
		src = src;
		patches = pkgs.lib.forEach (pkgs.lib.flatten [wrap.diff_files]) (diff: "${parent}/subprojects/packagefiles/${diff}");
	}) else src;
	applyWrapPatches = parent: wrap: if wrap?patch_directory then ''
		cp -r "${parent}/subprojects/packagefiles/${wrap.patch_directory}/." "$out/"
	'' else "";
	fetchGitWrap = parent: name: wrap-git:
		applyWrapDiffs parent name wrap-git (pkgs.fetchgit {
			url = wrap-git.url;
			rev = wrap-git.revision;
			hash = wrap-git.nix-hash;
			deepClone = if wrap-git?depth then wrap-git.depth != "1" else false;
			postFetch = applyWrapPatches parent wrap-git;
		});
	fetchFileWrap = parent: name: wrap-file:
		applyWrapDiffs parent name wrap-file (pkgs.fetchzip {
			name = name;
			url = wrap-file.source_url;
			hash = wrap-file.nix-hash;
			postFetch = applyWrapPatches parent wrap-file;
			stripRoot = true; # :TODO:
		});
	fetchWrap = parent: name:
		let
			wrap-nix1 = readWrap "${parent}/subprojects/${name}.wrap";
			wrap-nix = if wrap-nix1?wrap-redirect
				then readWrap "${parent}/subprojects/${wrap-nix1.wrap-redirect.filename}"
				else wrap-nix1;
			src =
				if wrap-nix?wrap-git  then (fetchGitWrap  parent name wrap-nix.wrap-git) else
				if wrap-nix?wrap-file then (fetchFileWrap parent name wrap-nix.wrap-file) else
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

	options2nix = "${pkg}/bin/options2nix";
	readOptions = o: import (pkgs.runCommand "options2nix" {} ''${options2nix} "${o}" "$out"'');
	optionsToFlags = name: o:
		if (o.type == "string") then (pkgs.lib.mesonOption name
			(if o?value then o.value else ""))
		else
		if (o.type == "boolean") then (pkgs.lib.mesonBool name
			(if o?value then o.value else true))
		else
		if (o.type == "combo") then (pkgs.lib.mesonOption name
			(if o?value then o.value else o.choices[0]))
		else
		if (o.type == "integer") then (pkgs.lib.mesonOption name
			"${o.value}")
		else
		if (o.type == "array") then (pkgs.lib.mesonOption name
			(pkgs.lib.strings.join "," (if o?value then o.value else (if o?choices then o.choices else []))))
		else
		if (o.type == "feature") then (pkgs.lib.mesonOption name
			"${o.value}")
		else
			null;
	optionsToAttrs = name: o:
		if (o.type == "string") then (if o?value then o.value else "") else
		if (o.type == "boolean") then (if o?value then o.value else true) else
		if (o.type == "combo") then (if o?value then o.value else o.choices[0]) else
		if (o.type == "integer") then o.value else
		if (o.type == "array") then (if o?value then o.value else (if o?choices then o.choices else [])) else
		if (o.type == "feature") then ("${o.value}") else
		null;
in
{
	readWrap = readWrap;
	fetchWrap = fetchWrap;
	symlinkWrap = symlinkWrap;
	symlinkSubproject = symlinkSubproject;

	readOptions = readOptions;
	optionsToFlags = opts: builtins.attrValues (builtins.mapAttrs optionsToFlags opts);
	optionsToAttrs = opts: builtins.mapAttrs optionsToAttrs opts;
}
