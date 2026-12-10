#ifndef LAK_DEBUGGER_HPP
#define LAK_DEBUGGER_HPP

#include "lak/string.hpp"
#include "lak/system/os.hpp"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <mutex>
#include <sstream>

namespace lak
{
	// Use std::set_terminate(lak::terminate_handler); to enable
	void terminate_handler();

	struct debugger_t
	{
		std::stringstream stream;

		void std_out(const lak::u8string &line_info, const lak::astring &str);
		void std_out(const lak::u8string &line_info, const lak::wstring &str);
		void std_out(const lak::u8string &line_info, const lak::u8string &str);

		void std_err(const lak::u8string &line_info, const lak::astring &str);
		void std_err(const lak::u8string &line_info, const lak::wstring &str);
		void std_err(const lak::u8string &line_info, const lak::u8string &str);

		void std_out_cont(const lak::astring &str);
		void std_out_cont(const lak::wstring &str);
		void std_out_cont(const lak::u8string &str);

		void std_err_cont(const lak::astring &str);
		void std_err_cont(const lak::wstring &str);
		void std_err_cont(const lak::u8string &str);

		void clear();

		lak::astring str();
		lak::wstring wstr();
		lak::u8string u8str();

		[[noreturn]] void abort();

		std::filesystem::path save();

		std::filesystem::path save(const std::filesystem::path &path);

		std::filesystem::path crash_path;

		std::mutex mutex;
		bool live_output_enabled = true;
		bool live_errors_only    = false;
		bool line_info_enabled   = true;

		struct scoped_indenter
		{
			scoped_indenter(const lak::u8string &name);

			~scoped_indenter();

			static lak::astring str();
			static lak::wstring wstr();
			static lak::u8string u8str();
		};
	};

	extern debugger_t debugger;
}

#endif
