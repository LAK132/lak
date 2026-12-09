{
	pkgs,
	meson2nix,
}:

let
	readOptions = o: import (pkgs.runCommand "options2nix" {} ''${meson2nix}/bin/options2nix ${o} $out'');
	asMesonFlags = name: o:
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
	asAttrSet = name: o:
		if (o.type == "string") then (if o?value then o.value else "") else
		if (o.type == "boolean") then (if o?value then o.value else true) else
		if (o.type == "combo") then (if o?value then o.value else o.choices[0]) else
		if (o.type == "integer") then o.value else
		if (o.type == "array") then (if o?value then o.value else (if o?choices then o.choices else [])) else
		if (o.type == "feature") then ("${o.value}") else
		null;
in
{
	readOptions = readOptions;
	asMesonFlags = opts: builtins.attrValues (builtins.mapAttrs asMesonFlags opts);
	asAttrSet = opts: builtins.mapAttrs asAttrSet opts;
}
