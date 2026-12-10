{
	pkgs,
	stdenv,
	lib,
}:

let
	fetchLicenses = commandName: src: files: pkgs.buildPackages.runCommand commandName {} ''
		mkdir -p $out
		tar -tf ${src}
		tar -xf ${src} --wildcards -C $out \
			${lib.strings.join " " (builtins.map (f: "'${f}'") files)}
	'';
	fetchLicensesStrip = commandName: src: stripc: files: pkgs.buildPackages.runCommand commandName {} ''
		mkdir -p $out
		tar -xf ${src} --wildcards --strip-components=${stripc} -C $out \
			${lib.strings.join " " (builtins.map (f: "'${f}'") files)}
	'';
in
{
	gccLicenses = fetchLicensesStrip
		"gcc-licenses"
		stdenv.cc.cc.src "1"
		[ "*/COPYING3" "*/COPYING.RUNTIME" ];

	llvmLicenses =
		pkgs.buildPackages.llvmPackages.libcxx.src;

	mingwLicenses = fetchLicensesStrip
		"mingw-licenses"
		pkgs.buildPackages.windows.mingw_w64.src "1" [
			"*/COPYING"
			"*/COPYING.*"
		];

	mcfgthreadsLicenses =
		pkgs.buildPackages.windows.mcfgthreads.src;
}
