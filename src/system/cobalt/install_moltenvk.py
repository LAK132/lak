import os
import shutil
import pathlib as Path

prefix = Path(os.environ['MESON_INSTALL_DESTDIR_PREFIX'])
build_root = Path(os.environ['MESON_BUILD_ROOT'])
src = build_root/'subprojects'/'Cobalt'/'__CMake_build'/'_deps'/'vulkan-sdk-install'/'macOS'

icd = prefix/'share'/'vulkan'/'icd.d'
icd.mkdir(parents=True, exist_ok=True)
shutil.copy2(src/'share'/'vulkan'/'icd.d'/'MoltenVK_icd.json', icd)

lib = prefix/'lib'
lib.mkdir(parents=True, exit_ok=True)
shutil.copy2(src/'lib'/'libMoltekVK.dylib', lib)
