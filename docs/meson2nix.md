# `meson2nix`

The killer feature of `meson2nix` is the ability to treat meson wraps as if they were FODs.
To achieve this, you will need to add an addition
`nix-hash = sha256-...` parameter
to your wraps.
Leave it empty (`nix hash =`) to calculate the expected hash.

Wraps:
- [`readWrap`](/docs/meson2nix.md#readWrap)
- [`fetchWrap`](/docs/meson2nix.md#fetchWrap)
- [`wrapApplyPatches`](/docs/meson2nix.md#wrapApplyPatches)

Options:
- [`readOptions`](/docs/meson2nix.md#readOptions)
- [`optionsToFlags`](/docs/meson2nix.md#optionsToFlags)
- [`optionsToAttrs`](/docs/meson2nix.md#optionsToAttrs)
- [`makeString`](/docs/meson2nix.md#makeString)
- [`makeBool`](/docs/meson2nix.md#makeBool)
- [`makeCombo`](/docs/meson2nix.md#makeCombo)
- [`makeInt`](/docs/meson2nix.md#makeInt)
- [`makeArray`](/docs/meson2nix.md#makeArray)
- [`makeFeature`](/docs/meson2nix.md#makeFeature)

## Wraps

### `readWrap`

`readWrap :: String -> AttrSet`

```nix
wrap = meson2nix.readWrap ./subprojects/my_subprj.wrap;
# wrap.wrap-git:      [wrap-git] section
# wrap.wrap-file:     [wrap-file] section
# wrap.wrap-redirect: [wrap-redirect] section
# wrap.provide:       [provide] section
```

### `fetchWrap`

`fetchWrap :: String -> String -> wrap`

```nix
wrap = meson2nix.fetchWrap ./subprojects "my_subprj";
# wrap.name: "my_subprj"
# wrap.src:  directory containing the source of my_subprj
```

### `wrapApplyPatches`

`wrapApplyPatches :: wrap -> [String] -> wrap`

```nix
meson2nix.wrapApplyPatches (meson2nix.fetchWrap ./subprojects "my_subprj") [
	./some.patch
]
```

### `symlinkWrap`

`symlinkWrap :: String -> wrap -> String`

```nix
stdenv.mkDerivation (finalAttrs: {
	postPatch = lib.concatMapStrings (w: meson2nix.symlinkWrap ./subprojects w) [
		(meson2nix.fetchWrap ./subprojects "my_subprj")
	];
})
```

### `symlinkSubproject`

`symlinkSubproject :: String -> String`

Alias for `symlinkWrap "subprojects"`

```nix
stdenv.mkDerivation (finalAttrs: {
	postPatch = lib.concatMapStrings meson2nix.symlinkSubproject [
		(meson2nix.fetchWrap ./subprojects "my_subprj")
	];
})
```

## Options

### `readOptions`

`readOptions :: String -> AttrSet`

```nix
opts = meson2nix.readOptions ./meson_options.txt;

# opts.lak_enable_tests.type:  "boolean"
# opts.lak_enable_tests.value: false

# opts.lak_install_targets.type:    "combo"
# opts.lak_install_targets.choices: ["always" "never" "debug"]
# opts.lak_install_targets.value:   "debug"
```

### `optionsToFlags`

`optionsToFlags :: AttrSet -> [String]`

```nix
stdenv.mkDerivation (finalAttrs: {
	mesonFlags = meson2nix.optionsToFlags (
		(meson2nix.makeBool  "lak_enable_tests" true) //
		(meson2nix.makeCombo "lak_bounds_checks" "always") //
		(meson2nix.makeArray "lak_renderer" ["softrender" "opengl"]));
})
```

### `optionsToAttrs`

`optionsToAttrs :: { a :: { type :: String, value :: b } } -> { a :: b }`

```nix
str = meson2nix.optionsToAttrs (meson2nix.makeString "hello" "world");
# str.hello: "world"
```

### `makeString`

`makeString :: String -> String -> AttrSet`

```nix
opt = meson2nix.makeString "my_opt" "hello world!";
# opt.my_opt.type:  "string"
# opt.my_opt.value: "hello world!"
```

### `makeBool`

`makeBool :: String -> Bool -> AttrSet`

```nix
opt = meson2nix.makeBool "my_opt" true;
# opt.my_opt.type:  "boolean"
# opt.my_opt.value: true
```

### `makeCombo`

`makeCombo :: String -> String -> AttrSet`

```nix
opt = meson2nix.makeCombo "my_opt" "hello world!";
# opt.my_opt.type:  "combo"
# opt.my_opt.value: "hello world!"
```

### `makeInt`

`makeInt :: String -> Int -> AttrSet`

```nix
opt = meson2nix.makeInt "my_opt" 132;
# opt.my_opt.type:  "integer"
# opt.my_opt.value: 132
```

### `makeArray`

`makeArray :: String -> [String] -> AttrSet`

```nix
opt = meson2nix.makeString "my_opt" ["nya" "meow"];
# opt.my_opt.type:  "array"
# opt.my_opt.value: ["nya" "meow"]
```

### `makeFeature`

`makeFeature :: String -> String -> AttrSet`

```nix
opt = meson2nix.makeFeature "my_opt" "enabled";
# opt.my_opt.type:  "feature"
# opt.my_opt.value: "enabled"

opt = meson2nix.makeFeature "my_opt" "disabled";
# opt.my_opt.type:  "feature"
# opt.my_opt.value: "disabled"

opt = meson2nix.makeFeature "my_opt" "auto";
# opt.my_opt.type:  "feature"
# opt.my_opt.value: "auto"
```
