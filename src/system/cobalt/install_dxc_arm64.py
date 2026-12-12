import os
import shutil
import pathlib as Path

bindir = Path(os.environ['MESON_INSTALL_DESTDIR_PREFIX'])/'bin'
srcdir = Path(os.environ['MESON_SOURCE_ROOT'])

bindir.mkdir(parents=True, exit_ok=True)
shutil.copy2(srcdir/'subprojects'/'Cobalt'/'External'/'Cache'/'DirectXShsaderCompilerOfficial'/'bin'/'arm64'/'dxcompiler.dll', bindir)
