#ifndef LAK_SYSTEM_WIN32_WINDOWS_HPP
#define LAK_SYSTEM_WIN32_WINDOWS_HPP

#ifndef WIN32_LEAN_AND_MEAN
#	define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#	define NOMINMAX
#endif

#ifndef UNICODE
#	define UNICODE
#endif

#undef ERROR

#include <windows.h>

#include <comdef.h>
#include <commctrl.h>
#include <commdlg.h>
#ifdef __MINGW32__
#	include <shobjidl.h>
#else
#	include <shobjidl_core.h>
#endif
#include <windef.h>
#include <windowsx.h>
#include <wingdi.h>
#include <winnt.h>

#ifdef LAK_DEBUG_HPP
// restore ERROR
#	include "lak/debug.hpp"
#endif

#endif
