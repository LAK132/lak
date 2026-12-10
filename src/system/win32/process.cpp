#include "lak/system/process.hpp"
#include "lak/memmanip.hpp"
#include "lak/span_manip.hpp"
#include "lak/system/compiler.hpp"
#include "lak/system/win32/wrapper.hpp"

#include <io.h>
#include <istream>
#include <ostream>
#include <streambuf>

struct in_pipe_streambuf : public std::streambuf
{
private:
	HANDLE _handle = NULL;
	lak::array<char, 4096> _buf;

public:
	in_pipe_streambuf(HANDLE h) : _handle(h) {}
	in_pipe_streambuf(const in_pipe_streambuf &)            = delete;
	in_pipe_streambuf &operator=(const in_pipe_streambuf &) = delete;
	~in_pipe_streambuf() override { close(); }

	static lak::unique_ptr<in_pipe_streambuf> make(HANDLE &h)
	{
		if (!::SetHandleInformation(h, HANDLE_FLAG_INHERIT, 0)) return {};
		auto result = lak::unique_ptr<in_pipe_streambuf>::make(h);
		if (result) h = NULL;
		return result;
	}

	void close()
	{
		if (_handle != NULL)
		{
			::CloseHandle(_handle);
			_handle = NULL;
		}
		std::streambuf::setg(nullptr, nullptr, nullptr);
	}

protected:
	std::streambuf::int_type underflow() override
	{
		if (_handle == NULL) return std::streambuf::traits_type::eof();
		if (std::streambuf::gptr() < std::streambuf::egptr())
			return std::streambuf::traits_type::to_int_type(*std::streambuf::gptr());

		DWORD got = 0;
		if (!::ReadFile(_handle,
		                _buf.data(),
		                static_cast<DWORD>(_buf.size()),
		                &got,
		                nullptr) ||
		    got == 0)
			return std::streambuf::traits_type::eof();

		std::streambuf::setg(_buf.data(), _buf.data(), _buf.data() + got);
		return std::streambuf::traits_type::to_int_type(*std::streambuf::gptr());
	}
};

struct out_pipe_streambuf : public std::streambuf
{
private:
	HANDLE _handle = NULL;
	lak::array<char, 4096> _buf;

public:
	out_pipe_streambuf(HANDLE h) : _handle(h)
	{
		std::streambuf::setp(_buf.data(), _buf.data() + _buf.size());
	}
	out_pipe_streambuf(const out_pipe_streambuf &)            = delete;
	out_pipe_streambuf &operator=(const out_pipe_streambuf &) = delete;
	~out_pipe_streambuf() override { close(); }

	static lak::unique_ptr<out_pipe_streambuf> make(HANDLE &h)
	{
		if (!::SetHandleInformation(h, HANDLE_FLAG_INHERIT, 0)) return {};
		auto result = lak::unique_ptr<out_pipe_streambuf>::make(h);
		if (result) h = NULL;
		return result;
	}

	void close()
	{
		sync();
		if (_handle != NULL)
		{
			::CloseHandle(_handle);
			_handle = NULL;
		}
		std::streambuf::setp(nullptr, nullptr);
	}

protected:
	std::streambuf::int_type overflow(std::streambuf::int_type ch) override
	{
		if (_handle == NULL) return std::streambuf::traits_type::eof();
		if (sync() != 0) return std::streambuf::traits_type::eof();
		if (!std::streambuf::traits_type::eq_int_type(
		      ch, std::streambuf::traits_type::eof()))
		{
			*std::streambuf::pptr() = std::streambuf::traits_type::to_char_type(ch);
			std::streambuf::pbump(1);
		}
		return std::streambuf::traits_type::not_eof(ch);
	}

	int sync() override
	{
		if (_handle == NULL) return 0;
		const char *p = std::streambuf::pbase();
		for (auto remaining = static_cast<DWORD>(std::streambuf::pptr() -
		                                         std::streambuf::pbase());
		     remaining > 0;)
		{
			DWORD written = 0;
			if (!::WriteFile(_handle, p, remaining, &written, nullptr) ||
			    written == 0)
				return -1;
			p += written;
			remaining -= written;
		}
		std::streambuf::setp(_buf.data(), _buf.data() + _buf.size());
		return 0;
	}
};

struct lak::process_impl
{
	PROCESS_INFORMATION process_info;

	lak::unique_ptr<in_pipe_streambuf> std_in_buf;
	lak::unique_ptr<out_pipe_streambuf> std_out_buf;
	lak::unique_ptr<out_pipe_streambuf> std_err_buf;
	std::ostream std_in_strm{nullptr};
	std::istream std_out_strm{nullptr};
	std::istream std_err_strm{nullptr};

	~process_impl()
	{
		std_in_strm.flush().rdbuf(nullptr);
		std_out_strm.rdbuf(nullptr);
		std_err_strm.rdbuf(nullptr);
		std_in_buf.reset();
		std_out_buf.reset();
		std_err_buf.reset();
		if (process_info.hProcess != NULL) ::CloseHandle(process_info.hProcess);
		if (process_info.hThread != NULL) ::CloseHandle(process_info.hThread);
	}
};

template struct lak::unique_ptr<lak::process_impl>;

lak::process::process(lak::unique_ptr<lak::process_impl> &&impl)
: _impl(lak::move(impl))
{
}

lak::result<lak::process> lak::process::make(
  const lak::fs::path &app, lak::string_view<char8_t> arguments)
{
	auto impl{lak::unique_ptr<lak::process_impl>::make()};
	if (!impl) return lak::err_t{};

	const auto app_name{app.lexically_normal().native()};
	auto command_line{L"\"" + app_name + L"\" " + lak::to_wstring(arguments)};

	struct proc_pipe
	{
		HANDLE read  = NULL;
		HANDLE write = NULL;

		~proc_pipe()
		{
			if (read != NULL && read != INVALID_HANDLE_VALUE) ::CloseHandle(read);
			if (write != NULL && write != INVALID_HANDLE_VALUE) ::CloseHandle(write);
		}
	};

	proc_pipe std_in;
	proc_pipe std_out;
	proc_pipe std_err;

	auto make_pipe = [](proc_pipe &pipe) -> lak::result<>
	{
		SECURITY_ATTRIBUTES security;
		security.nLength              = sizeof(security);
		security.bInheritHandle       = TRUE;
		security.lpSecurityDescriptor = nullptr;

		const DWORD pipe_size = 0;

		if (!::CreatePipe(&pipe.read, &pipe.write, &security, pipe_size))
		{
			ERROR(lak::winapi::error_code_to_wstring(::GetLastError()));
			return lak::err_t{};
		}
		if (pipe.read == NULL || pipe.read == INVALID_HANDLE_VALUE ||
		    pipe.write == NULL || pipe.write == INVALID_HANDLE_VALUE)
			return lak::err_t{};
		return lak::ok_t{};
	};

	RES_TRY(make_pipe(std_in));
	RES_TRY(make_pipe(std_out));
	RES_TRY(make_pipe(std_err));

	impl->std_in_buf = in_pipe_streambuf::make(std_in.write);
	if (!impl->std_in_buf) return lak::err_t{};
	impl->std_out_buf = out_pipe_streambuf::make(std_out.read);
	if (!impl->std_out_buf) return lak::err_t{};
	impl->std_err_buf = out_pipe_streambuf::make(std_err.read);
	if (!impl->std_err_buf) return lak::err_t{};

	impl->std_in_strm.rdbuf(impl->std_in_buf.get());
	impl->std_out_strm.rdbuf(impl->std_out_buf.get());
	impl->std_err_strm.rdbuf(impl->std_err_buf.get());

	STARTUPINFO startup_info;
	lak::bzero(&startup_info);
	startup_info.cb         = sizeof(startup_info);
	startup_info.hStdInput  = std_in.read;
	startup_info.hStdOutput = std_out.write;
	startup_info.hStdError  = std_err.write;
	startup_info.dwFlags |= STARTF_USESTDHANDLES;

	lak::bzero(&impl->process_info);

	if (!::CreateProcessW(nullptr,
	                      command_line.data(),
	                      nullptr,
	                      nullptr,
	                      true,
	                      0,
	                      nullptr,
	                      nullptr,
	                      &startup_info,
	                      &impl->process_info))
	{
		// ERROR(lak::winapi::error_code_to_u8string(::GetLastError()));
		return lak::err_t{};
	}

	return lak::ok_t{lak::process(lak::move(impl))};
}

lak::process::~process() { release(); }

lak::process::operator bool() const { return bool(_impl); }

lak::result<int> lak::process::join()
{
	if (_impl)
	{
		if (::WaitForSingleObject(_impl->process_info.hProcess, INFINITE) !=
		    WAIT_OBJECT_0)
			return lak::err_t{};

		DWORD result;
		if (!::GetExitCodeProcess(_impl->process_info.hProcess, &result))
		{
			// ERROR(lak::winapi::error_code_to_u8string(::GetLastError()));
			return lak::err_t{};
		}

		if (result == STILL_ACTIVE) return lak::err_t{};

		release();

		ASSERT_LESS_OR_EQUAL(result, DWORD(INT_MAX));

		return lak::ok_t{static_cast<int>(result)};
	}

	return lak::err_t{};
}

void lak::process::release() { _impl.reset(); }

std::ostream *lak::process::std_in() const
{
	if (!_impl) return nullptr;
	return &_impl->std_in_strm;
}

std::istream *lak::process::std_out() const
{
	if (!_impl) return nullptr;
	return &_impl->std_out_strm;
}

std::istream *lak::process::std_err() const
{
	if (!_impl) return nullptr;
	return &_impl->std_err_strm;
}

void lak::process::close_std_in()
{
	if (!_impl) return;
#ifdef LAK_COMPILER_GNUC
	_impl->std_in_strm.flush().rdbuf(nullptr);
	_impl->std_in_buf.reset();
#else
	_impl->std_in_strm.close();
#endif
}

void lak::process::close_std_out()
{
	if (!_impl) return;
#ifdef LAK_COMPILER_GNUC
	_impl->std_out_strm.rdbuf(nullptr);
	_impl->std_out_buf.reset();
#else
	_impl->std_out_strm.close();
#endif
}

void lak::process::close_std_err()
{
	if (!_impl) return;
#ifdef LAK_COMPILER_GNUC
	_impl->std_err_strm.rdbuf(nullptr);
	_impl->std_err_buf.reset();
#else
	_impl->std_err_strm.close();
#endif
}
