{
	pkgs,
	stdenv,
	lib,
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

		nativeBuildInputs = with pkgs.buildPackages; [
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

	applyWrapDiffs = subprojects: name: wrap: src: if wrap?diff_files then (pkgs.applyPatches {
		name = "patched-${name}";
		src = src;
		patches = pkgs.lib.forEach (pkgs.lib.flatten [wrap.diff_files]) (diff: "${subprojects}/packagefiles/${diff}");
	}) else src;
	applyWrapPatches = subprojects: wrap: if wrap?patch_directory then ''
		cp -r "${subprojects}/packagefiles/${wrap.patch_directory}/." "$out/"
	'' else "";
	fetchGitWrap = subprojects: name: wrap-git:
		assert lib.assertMsg (wrap-git?url) "${name}.wrap is missing url";
		assert lib.assertMsg (wrap-git?revision) "${name}.wrap is missing revision";
		assert lib.assertMsg (wrap-git?nix-hash) "${name}.wrap is missing nix-hash";
		applyWrapDiffs subprojects name wrap-git (pkgs.fetchgit {
			url = wrap-git.url;
			rev = wrap-git.revision;
			hash = wrap-git.nix-hash;
			deepClone = if wrap-git?depth then wrap-git.depth != "1" else false;
			postFetch = applyWrapPatches subprojects wrap-git;
		});
	fetchFileWrap = subprojects: name: wrap-file:
		assert lib.assertMsg (wrap-file?source_url) "${name}.wrap is missing source_url";
		assert lib.assertMsg (wrap-file?nix-hash) "${name}.wrap is missing nix-hash";
		applyWrapDiffs subprojects name wrap-file (pkgs.fetchzip {
			name = name;
			url = wrap-file.source_url;
			hash = wrap-file.nix-hash;
			postFetch = applyWrapPatches subprojects wrap-file;
			stripRoot = true; # :TODO:
		});
	fetchWrap = subprojects: name:
		let
			wrap-nix1 = readWrap "${subprojects}/${name}.wrap";
			wrap-nix = if wrap-nix1?wrap-redirect
				then readWrap "${subprojects}/${wrap-nix1.wrap-redirect.filename}"
				else wrap-nix1;
			src =
				if wrap-nix?wrap-git  then (fetchGitWrap  subprojects name wrap-nix.wrap-git) else
				if wrap-nix?wrap-file then (fetchFileWrap subprojects name wrap-nix.wrap-file) else
				null;
		in
		{
			name = name;
			src = src;
		};
	wrapApplyPatches = wrap: patches: {
		name = wrap.name;
		src = pkgs.applyPatches {
			name = "patched-${wrap.name}";
			src = wrap.src;
			patches = patches;
		};
	};
	symlinkWrap = d: w: ''
		ln -s "${w.src}" "${d}/${w.name}"
	'';
	symlinkSubproject = w: symlinkWrap "subprojects" w;

	options2nix = "${pkg}/bin/options2nix";
	readOptions = o: import (pkgs.runCommand "options2nix" {} ''${options2nix} "${o}" "$out"'');
	makeString = (name: v:
		assert lib.assertMsg (builtins.isString v) "expected string, got ${builtins.typeOf v}";
		{ ${name} = { type = "string"; value = v; }; });
	makeBool = (name: v:
		assert lib.assertMsg (builtins.isBool v) "expected bool, got ${builtins.typeOf v}";
		{ ${name} = { type = "boolean"; value = v; }; });
	makeCombo = (name: v:
		assert lib.assertMsg (builtins.isString v) "expected string, got ${builtins.typeOf v}";
		{ ${name} = { type = "combo"; value = v; }; });
	makeInt = (name: v:
		assert lib.assertMsg (builtins.isInt v) "expected int, got ${builtins.typeOf v}";
		{ ${name} = { type = "integer"; value = v; }; });
	makeArray = (name: v:
		assert lib.assertMsg (builtins.isList v) "expected list, got ${builtins.typeOf v}";
		assert lib.assertMsg (builtins.all builtins.isString v) "expected list of string";
		{ ${name} = { type = "array"; value = v; }; });
	makeFeature = (name: v:
		assert lib.assertMsg (builtins.isString v) "expected string, got ${builtins.typeOf v}";
		assert lib.assertMsg (v == "enabled" || v == "disabled" || v == "auto") "expected \"enabled\", \"disabled\", or \"auto\", got ${v}";
		{ ${name} = { type = "feature"; value = v; }; });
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
	inherit
		readWrap
		fetchWrap
		wrapApplyPatches
		symlinkWrap
		symlinkSubproject

		readOptions
		makeString
		makeBool
		makeCombo
		makeInt
		makeArray
		makeFeature;

	optionsToFlags = opts: builtins.attrValues (builtins.mapAttrs optionsToFlags opts);
	optionsToAttrs = opts: builtins.mapAttrs optionsToAttrs opts;
}
