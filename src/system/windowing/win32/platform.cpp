#include "lak/debug.hpp"
#include "lak/defer.hpp"
#include "lak/image.hpp"
#include "lak/memmanip.hpp"
#include "lak/strconv.hpp"
#include "lak/string_view.hpp"

#include "impl.hpp"

#ifdef LAK_ENABLE_OPENGL
#	include "lak/system/opengl/gl3w.hpp"
#endif

#include <thread>

lak::wstring win32_error_string(LPCWSTR lpszFunction);
void win32_error_popup(LPCWSTR lpszFunction);

EXTERN_C IMAGE_DOS_HEADER __ImageBase;
#define HINST_THISCOMPONENT ((HINSTANCE) & __ImageBase)

#ifdef LAK_ENABLE_OPENGL
PFNWGLGETEXTENSIONSSTRINGARB wglGetExtensionsStringARB       = nullptr;
bool has_pixel_format                                        = false;
PFNWGLCHOOSEPIXELFORMATARB wglChoosePixelFormatARB           = nullptr;
PFNWGLGETPIXELFORMATATTRIBIVARB wglGetPixelFormatAttribivARB = nullptr;
bool has_swap_control                                        = false;
bool has_swap_control_tear                                   = false;
PFNWGLGETPIXELFORMATATTRIBFVARB wglGetPixelFormatAttribfvARB = nullptr;
PFNWGLSWAPINTERVALEXT wglSwapIntervalEXT                     = nullptr;
PFNWGLGETSWAPINTERVALEXT wglGetSwapIntervalEXT               = nullptr;
#endif

template<typename TO, typename FROM>
bool set_bits(HBITMAP hBitmap, lak::image_view<FROM> image)
{
	lak::image<TO> bitmap_pixels(image.size());
	lak::blit(lak::image_subview(bitmap_pixels), lak::image_subview(image));
	return static_cast<size_t>(::SetBitmapBits(
	         hBitmap,
	         static_cast<DWORD>(bitmap_pixels.contig_size_bytes()),
	         bitmap_pixels.data())) == bitmap_pixels.contig_size_bytes();
}

template<typename COLOUR>
bool paint_image(HWND hWnd, lak::image_view<COLOUR> image)
{
	PAINTSTRUCT ps;
	HDC hDC = ::BeginPaint(hWnd, &ps);
	if (!hDC)
	{
		ERROR(win32_error_string(L"BeginPaint"));
		return false;
	}
	DEFER(::EndPaint(hWnd, &ps));

	PIXELFORMATDESCRIPTOR pfd = {
	  sizeof(PIXELFORMATDESCRIPTOR),
	  1 /* version */,
	  PFD_DRAW_TO_WINDOW | PFD_SUPPORT_GDI,
	  lak::colour::is_indexed_v<COLOUR> ? PFD_TYPE_COLORINDEX : PFD_TYPE_RGBA,
	  32 /* colour depth */,
	  0 /* ignored */,
	  0 /* ignored */,
	  0 /* ignored */,
	  0 /* ignored */,
	  0 /* ignored */,
	  0 /* ignored */,
	  0 /* no alpha buffer */,
	  0 /* ignored */,
	  0 /* no accumulation buffer */,
	  0 /* ignored */,
	  0 /* ignored */,
	  0 /* ignored */,
	  0 /* ignored */,
	  0 /* Z buffer depth */,
	  0 /* stencil buffer depth */,
	  0 /* auxiliary buffer depth */,
	  PFD_MAIN_PLANE,
	  0 /* reserved */,
	  0 /* ignored */,
	  0 /* ignored */,
	  0 /* ignored */};

	int pfi = ::ChoosePixelFormat(hDC, &pfd);
	if (pfi == 0)
	{
		ERROR(win32_error_string(L"ChoosePixelFormat"));
		return false;
	}

	if (::DescribePixelFormat(hDC, pfi, sizeof(pfd), &pfd) == 0)
	{
		ERROR(win32_error_string(L"DescribePixelFormat"));
		return false;
	}

	HDC memDC = ::CreateCompatibleDC(hDC);
	if (!memDC)
	{
		ERROR(win32_error_string(L"CreateCompatibleDC"));
		return false;
	}
	DEFER(::DeleteDC(memDC));

	// :NOTE: not using memDC here, that would create a monochrome bitmap
	HBITMAP hBitmap = ::CreateCompatibleBitmap(
	  hDC, static_cast<int>(image.size().x), static_cast<int>(image.size().y));
	if (!hBitmap)
	{
		ERROR(win32_error_string(L"CreateCompatibleBitmap"));
		return false;
	}
	DEFER(::DeleteObject(hBitmap));

	// work out what the colour type of hDC is and construct a buffer from
	// that, then blit image to it.

	HGDIOBJ oldBitmap = ::SelectObject(memDC, hBitmap);
	DEFER(::SelectObject(memDC, oldBitmap));

	if (pfd.iPixelType == PFD_TYPE_RGBA)
	{
		switch (pfd.cColorBits)
		{
			case 32:
				if (!set_bits<lak::colour::bgrx8888>(hBitmap, image))
				{
					ERROR("set_bits bgrx8888 failed");
					return false;
				}
				break;

			case 24:
				if (!set_bits<lak::colour::bgr888>(hBitmap, image))
				{
					ERROR("set_bits bgr888 failed");
					return false;
				}
				break;

			case 16:
				if (!set_bits<lak::colour::bgr555>(hBitmap, image))
				{
					ERROR("set_bits bgr555 failed");
					return false;
				}
				break;

			default: FATAL(pfd.cColorBits); return false;
		}
	}
	else if (pfd.iPixelType == PFD_TYPE_COLORINDEX)
	{
		switch (pfd.cColorBits)
		{
			case 256: // lak::colour::i8
			case 16:  // lak::colour::i4
			case 2:   // lak::colour::i1
			default:  FATAL(pfd.cColorBits); return false;
		}
	}
	else
	{
		FATAL(pfd.iPixelType);
		return false;
	}

	return BitBlt(hDC, /* destination device context handle */
	              0,   /* destination x */
	              0,   /* destination y */
	              static_cast<int>(image.size().x), /* destination width */
	              static_cast<int>(image.size().y), /* destination height */
	              memDC,  /* source device context handle */
	              0,      /* source x */
	              0,      /* source y */
	              SRCCOPY /* raster-operation */
	              ) != 0;
}

void set_window_hovered(const lak::window_handle &window,
                        HWND hWnd,
                        WPARAM wParam,
                        LPARAM lParam)
{
	window._hovered = true;
	lak::_platform_instance->platform_events.push_back(
	  MSG{hWnd, WM_MOUSEHOVER, wParam, lParam});

	TRACKMOUSEEVENT tme;
	tme.cbSize      = sizeof(tme);
	tme.dwFlags     = TME_LEAVE;
	tme.hwndTrack   = window._platform_handle;
	tme.dwHoverTime = 0;
	if (::TrackMouseEvent(&tme) == 0)
	{
		ERROR(lak::winapi::last_win32_error());
	}
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	const lak::window_handle *window =
	  reinterpret_cast<const lak::window_handle *>(
	    GetWindowLongPtrW(hWnd, GWLP_USERDATA));

	if (Msg == WM_CREATE)
	{
		// Get the lak::window this ptr.
		const CREATESTRUCTW *create =
		  reinterpret_cast<const CREATESTRUCTW *>(lParam);

		window =
		  reinterpret_cast<const lak::window_handle *>(create->lpCreateParams);

		SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window));

		// This must be called after SetWindowLongPtrW in order for the change to
		// take effect.
		SetWindowPos(hWnd,
		             NULL,
		             0,
		             0,
		             0,
		             0,
		             SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
	}

	if (Msg == WM_UNICHAR) return wParam == UNICODE_NOCHAR;

	if (window)
	{
		switch (Msg)
		{
			case WM_CLOSE:
			case WM_CREATE:
			case WM_DESTROY:
			case WM_WINDOWPOSCHANGED:
				lak::_platform_instance->platform_events.push_back(
				  MSG{hWnd, Msg, wParam, lParam});
				return false;

			case WM_MOUSELEAVE: window->_hovered = false; break;

			case WM_MOUSEHOVER:
				set_window_hovered(*window, hWnd, wParam, lParam);
				return false;

			// Handle generating our own WM_MOUSEHOVER events because
			// ::TrackMouseEvent is extremely inconsistent about generating them.
			case WM_MOUSEMOVE:
			{
				if (window->_hovered) break;

				RECT rc;
				if (!::GetClientRect(window->_platform_handle, &rc)) break;
				if (::PtInRect(&rc,
				               POINT{.x = GET_X_LPARAM(lParam),
				                     .y = GET_Y_LPARAM(lParam)}) != 0U)
					set_window_hovered(*window, hWnd, wParam, lParam);
			}
			break;

			case WM_SYSCOMMAND:
				if (WPARAM w = wParam & 0xFFF0; w == SC_MOVE || w == SC_SIZE)
				{
					if (lak::_platform_instance->wine) break;
					lak::_platform_instance->platform_events.push_back(
					  MSG{hWnd, Msg, wParam, lParam});
					return false;
				}
				break;

			case WM_PAINT:
#ifdef LAK_ENABLE_SOFTRENDER
				if (window->graphics_mode() == lak::graphics_mode::Software)
				{
					if (window->software_context().platform_handle.contig_size() > 0)
					{
						ASSERT(paint_image(
						  window->_platform_handle,
						  lak::image_view(window->software_context().platform_handle)));
					}
					return false;
				}
#endif
				break;
		}
	}
	return DefWindowProcW(hWnd, Msg, wParam, lParam);
}

lak::wstring win32_error_string(LPCWSTR lpszFunction)
{
	// Retrieve the system error message for the last-error code

	DWORD dw = ::GetLastError();

	return lak::wstring(lpszFunction) + L" failed with error " +
	       lak::to_wstring(std::to_string(dw)) + L": " +
	       lak::winapi::error_code_to_wstring(dw);
}

void win32_error_popup(LPCWSTR lpszFunction)
{
	auto str = win32_error_string(lpszFunction);
	MessageBoxW(NULL, str.c_str(), L"Error", MB_OK);
}

#ifdef LAK_ENABLE_OPENGL
bool init_opengl()
{
	auto hwnd =
	  CreateWindowW(lak::_platform_instance->window_class.lpszClassName,
	                L" ",
	                (WS_POPUP | WS_DISABLED),
	                0,
	                0,
	                10,
	                10,
	                NULL,
	                NULL,
	                lak::_platform_instance->handle,
	                NULL);
	if (!hwnd)
	{
		ERROR("Failed to create dummy window for initialising OpenGL: ",
		      win32_error_string(L"CreateWindowW"));
		return false;
	}
	DEFER(DestroyWindow(hwnd));

	/* pump events */

	auto hdc = GetDC(hwnd);
	DEFER(ReleaseDC(hwnd, hdc));

	PIXELFORMATDESCRIPTOR format = {};
	format.nSize                 = sizeof(format);
	format.nVersion              = 1;
	format.dwFlags               = (PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL);
	// if (config.double_buffer)
	// {
	//   format.dwFlags |= PFD_DOUBLEBUFFER;
	// }
	// if (config.stereo)
	// {
	//   format.dwFlags |= PFD_STEREO;
	// }
	format.iLayerType = PFD_MAIN_PLANE;
	format.iPixelType = PFD_TYPE_RGBA;
	// format.cRedBits   = config.red_size;
	// format.cGreenBits = config.green_size;
	// format.cBlueBits  = config.blue_size;
	// format.cAlphaBits = config.alpha_size;
	// if (config.buffer_size)
	// {
	//   format.cColorBits = config.buffer_size - config.alpha_size;
	// }
	// else
	{
		format.cColorBits =
		  (format.cRedBits + format.cGreenBits + format.cBlueBits);
	}
	// format.cAccumRedBits   = config.accum_red_size;
	// format.cAccumGreenBits = config.accum_green_size;
	// format.cAccumBlueBits  = config.accum_blue_size;
	// format.cAccumAlphaBits = config.accum_alpha_size;
	format.cAccumBits = (format.cAccumRedBits + format.cAccumGreenBits +
	                     format.cAccumBlueBits + format.cAccumAlphaBits);
	// format.cDepthBits      = config.depth_size;
	// format.cStencilBits    = config.stencil_size;

	int format_index = ChoosePixelFormat(hdc, &format);
	if (!format_index)
	{
		ERROR("Failed to get a pixel format: ",
		      win32_error_string(L"ChoosePixelFormat"));
		return false;
	}

	if (!SetPixelFormat(hdc, format_index, &format))
	{
		ERROR("Failed to set pixel format: ",
		      win32_error_string(L"SetPixelFormat"));
		return false;
	}

	auto hglrc = wglCreateContext(hdc);
	if (!hglrc)
	{
		ERROR("Failed to create OpenGL context: ",
		      win32_error_string(L"wglCreateContext"));
		return false;
	}
	DEFER(wglDeleteContext(hglrc));

	wglMakeCurrent(hdc, hglrc);
	DEFER(wglMakeCurrent(hdc, NULL));

	if (gl3wInit() != GL3W_OK)
	{
		ERROR("Failed to init gl3w");
		return false;
	}

	wglGetExtensionsStringARB = (PFNWGLGETEXTENSIONSSTRINGARB)gl3wGetProcAddress(
	  "wglGetExtensionsStringARB");

	auto extensions = lak::astring_view(
	  wglGetExtensionsStringARB ? wglGetExtensionsStringARB(hdc) : nullptr);

	auto has_extension = [&extensions](const char *extension) -> bool
	{
		return lak::find_subspan(extensions.to_span(),
		                         lak::astring_view(extension).to_span())
		         .size() > 0;
	};

	if (has_extension("WGL_ARB_pixel_format"))
	{
		wglChoosePixelFormatARB = (PFNWGLCHOOSEPIXELFORMATARB)gl3wGetProcAddress(
		  "wglChoosePixelFormatARB");
		wglGetPixelFormatAttribivARB =
		  (PFNWGLGETPIXELFORMATATTRIBIVARB)gl3wGetProcAddress(
		    "wglGetPixelFormatAttribivARB");
		wglGetPixelFormatAttribfvARB =
		  (PFNWGLGETPIXELFORMATATTRIBFVARB)gl3wGetProcAddress(
		    "wglGetPixelFormatAttribfvARB");
	}
	else
	{
		wglChoosePixelFormatARB      = NULL;
		wglGetPixelFormatAttribivARB = NULL;
	}
	has_pixel_format = wglChoosePixelFormatARB && wglGetPixelFormatAttribivARB;

	if (has_extension("WGL_EXT_swap_control"))
	{
		wglSwapIntervalEXT =
		  (PFNWGLSWAPINTERVALEXT)gl3wGetProcAddress("wglSwapIntervalEXT");
		wglGetSwapIntervalEXT =
		  (PFNWGLGETSWAPINTERVALEXT)gl3wGetProcAddress("wglGetSwapIntervalEXT");
		has_swap_control_tear = has_extension("WGL_EXT_swap_control_tear");
	}
	else
	{
		wglSwapIntervalEXT    = NULL;
		wglGetSwapIntervalEXT = NULL;
	}
	has_swap_control = wglSwapIntervalEXT && wglGetSwapIntervalEXT;

	return true;
}
#endif

bool lak::platform_init()
{
	lak::_platform_instance = new lak::platform_instance();
	lak::bzero(lak::_platform_instance);
	lak::_platform_instance->handle = HINST_THISCOMPONENT;

	lak::_platform_instance->window_class             = WNDCLASSW{};
	lak::_platform_instance->window_class.style       = CS_OWNDC;
	lak::_platform_instance->window_class.lpfnWndProc = &WndProc;
	lak::_platform_instance->window_class.hInstance =
	  lak::_platform_instance->handle;
	lak::_platform_instance->window_class.hIcon =
	  LoadIconW(lak::_platform_instance->handle, IDI_APPLICATION);
	lak::_platform_instance->window_class.hCursor = LoadCursorW(NULL, IDC_ARROW);
	lak::_platform_instance->window_class.lpszClassName = L"lak's window class";

	lak::_platform_instance->window_class_atom =
	  RegisterClassW(&lak::_platform_instance->window_class);
	if (!lak::_platform_instance->window_class_atom)
	{
		delete lak::_platform_instance;
		win32_error_popup(L"RegiserClassW");
		// :TODO: get a proper error message from windows?
		return false;
	}

	{
		HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
		if (ntdll)
			lak::_platform_instance->wine =
			  GetProcAddress(ntdll, "wine_get_version") != nullptr;
		if (lak::_platform_instance->wine)
			lak::_platform_instance->wayland =
			  GetModuleHandleW(L"winewayland.drv") != nullptr;
	}

#ifdef LAK_ENABLE_OPENGL
	if (lak::_platform_instance->opengl_initialised = init_opengl();
	    !lak::_platform_instance->opengl_initialised)
#	if defined(LAK_ENABLE_SOFTRENDER) || defined(LAK_ENABLE_COBALT)
		WARNING("Failed to init OpenGL");
#	else
		return false;
#	endif
#endif

	return true;
}

bool lak::platform_quit()
{
	if (!UnregisterClassW(lak::_platform_instance->window_class.lpszClassName,
	                      lak::_platform_instance->handle))
	{
		win32_error_popup(L"UnregisterClassW");
		return false;
	}
	delete lak::_platform_instance;
	return true;
}

bool lak::get_clipboard(lak::u8string *s)
{
	if (!OpenClipboard(NULL))
	{
		WARNING("Failed to open clipboard");
		return false;
	}

	HANDLE clipboard_data = GetClipboardData(CF_UNICODETEXT);
	if (!clipboard_data)
	{
		WARNING("Failed to get clipboard data");
		return false;
	}

	wchar_t *data = (wchar_t *)GlobalLock(clipboard_data);
	if (!data)
	{
		WARNING("Failed to lock clipboard data");
		return false;
	}

	*s = lak::to_u8string(data);

	ASSERT(GlobalUnlock(clipboard_data));
	ASSERT(CloseClipboard());

	return true;
}

bool lak::set_clipboard(lak::u8string_view s)
{
	auto do_copy = [&]() -> lak::error_code_result<lak::monostate>
	{
		std::wstring str = lak::to_wstring(s);

		if (BOOL result = ::OpenClipboard(NULL); result == 0)
			return lak::err_t{lak::winapi::last_win32_error()};

		DEFER(::CloseClipboard());

		if (BOOL result = ::EmptyClipboard(); result == 0)
			return lak::err_t{lak::winapi::last_win32_error()};

		size_t size = (str.size() + 1) * sizeof(wchar_t);

		RES_TRY_ASSIGN(HGLOBAL clipboard_data =,
		               lak::winapi::invoke_null_err(::GlobalAlloc, NULL, size));

		{
			RES_TRY_ASSIGN(
			  wchar_t *data = (wchar_t *),
			  lak::winapi::invoke_null_err(::GlobalLock, clipboard_data));

			lak::memcpy(lak::span<byte_t>(lak::span(data, size)),
			            lak::span<const byte_t>(lak::span(str.c_str(), size)));

			if (BOOL result = ::GlobalUnlock(clipboard_data);
			    result == 0 && ::GetLastError() != NO_ERROR)
				return lak::err_t{lak::winapi::last_win32_error()};
		}

		return lak::winapi::invoke_null_err(
		         ::SetClipboardData, CF_UNICODETEXT, clipboard_data)
		  .map([](auto &&) -> lak::monostate { return lak::monostate{}; })
		  .if_err(
		    [&](auto &&)
		    {
			    if (HGLOBAL result = ::GlobalFree(clipboard_data); result != NULL)
				    lak::error_code_result<>::make_err(lak::winapi::last_win32_error())
				      .EXPECT("GlobalFree failed");
		    });
	};
	do_copy().EXPECT("set_clipboard failed");
	return true;
}

bool lak::cursor_visible()
{
	CURSORINFO info;
	GetCursorInfo(&info);
	return info.flags != 0;
}

void lak::show_cursor()
{
	if (!lak::cursor_visible()) ShowCursor(true);
}

void lak::hide_cursor()
{
	if (lak::cursor_visible()) ShowCursor(false);
}

void lak::set_cursor_pos(lak::vec2l_t p)
{
	ASSERT(p.x < INT_MAX && p.x > INT_MIN);
	ASSERT(p.y < INT_MAX && p.y > INT_MIN);
	// :TODO: clamp instead of cast
	ASSERT(SetCursorPos((int)p.x, (int)p.y));
}

lak::vec2l_t lak::get_cursor_pos()
{
	POINT p;
	ASSERT(GetCursorPos(&p));
	return {(long)p.x, (long)p.y};
}

void lak::set_cursor(lak::cursor *c)
{
	ASSERT(c);
	SetCursor(c->platform_handle);
}

#include "../common/platform.inl"
