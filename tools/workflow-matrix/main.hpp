#include <iostream>
#include <optional>
#include <string>
#include <vector>

static const std::string windows_intel_runner = "windows-2025-vs2026";
static const std::string windows_arm_runner   = "windows-11-vs2026-arm";
static const std::string ubuntu_intel_runner  = "ubuntu-26.04";
static const std::string ubuntu_arm_runner    = "ubuntu-26.04-arm";
static const std::string macos_intel_runner   = "macos-26-intel";
static const std::string macos_arm_runner     = "macos-26";
static const std::string nixos_runner         = "nixos-26.11";

struct host_t
{
	std::string name;
	std::string runner;
	std::string target;
	std::string arch;
	std::string nixpkgs = {};

	inline friend std::ostream &operator<<(std::ostream &strm,
	                                       const host_t &host)
	{
		strm << "host:{";
		strm << "runner:\"" << host.runner << "\",";
		strm << "target:\"" << host.target << "\",";
		strm << "arch:\"" << host.arch << "\",";
		strm << "nixpkgs:\"" << host.nixpkgs << "\"";
		strm << "},";
		return strm;
	}
};

static const host_t windows_x64_host = {.name   = "win-x64",
                                        .runner = windows_intel_runner,
                                        .target = "windows",
                                        .arch   = "x64"};
static const host_t wine_x64_host    = {.name    = "wine-x64",
                                        .runner  = ubuntu_intel_runner,
                                        .target  = "windows",
                                        .arch    = "x64",
                                        .nixpkgs = nixos_runner};
static const host_t ubuntu_x64_host  = {.name   = "ubuntu-x64",
                                        .runner = ubuntu_intel_runner,
                                        .target = "ubuntu",
                                        .arch   = "x64"};
static const host_t macos_x64_host   = {.name   = "macos-x64",
                                        .runner = macos_intel_runner,
                                        .target = "macos",
                                        .arch   = "x64"};
static const host_t nixos_x64_host   = {.name    = "nixos-x64",
                                        .runner  = ubuntu_intel_runner,
                                        .target  = "nixos",
                                        .arch    = "x64",
                                        .nixpkgs = nixos_runner};

static const host_t windows_arm64_host = {.name   = "win-arm64",
                                          .runner = windows_intel_runner,
                                          .target = "windows",
                                          .arch   = "arm64"};
static const host_t ubuntu_arm64_host  = {.name   = "ubuntu-arm64",
                                          .runner = ubuntu_intel_runner,
                                          .target = "ubuntu",
                                          .arch   = "arm64"};
static const host_t macos_arm64_host   = {.name   = "macos-arm64",
                                          .runner = macos_intel_runner,
                                          .target = "macos",
                                          .arch   = "arm64"};

static const host_t windows_x86_host = {.name   = "win-x86",
                                        .runner = windows_intel_runner,
                                        .target = "windows",
                                        .arch   = "x86"};
static const host_t ubuntu_x86_host  = {.name   = "ubuntu-x86",
                                        .runner = ubuntu_intel_runner,
                                        .target = "ubuntu",
                                        .arch   = "x86"};

static const host_t wasm32_host = {.name   = "wasm32",
                                   .runner = ubuntu_intel_runner,
                                   .target = "ubuntu",
                                   .arch   = "wasm32"};
static const host_t wasm64_host = {.name   = "wasm64",
                                   .runner = ubuntu_intel_runner,
                                   .target = "ubuntu",
                                   .arch   = "wasm64"};

enum struct build_type_t
{
	plain,
	debug,
	debug_optimised,
	release,
	minsize,
};

inline std::string build_type_string(build_type_t bt)
{
	using namespace std::literals::string_literals;

	switch (bt)
	{
		case build_type_t::plain:           return "plain"s;
		case build_type_t::debug:           return "debug"s;
		case build_type_t::debug_optimised: return "debugoptimized"s;
		case build_type_t::release:         return "release"s;
		case build_type_t::minsize:         return "minsize"s;

		default: std::cerr << "invalid build type\n"; std::abort();
	}
}

struct setup_t
{
	std::string name;
	std::string setup_options;
	build_type_t build_type = build_type_t::debug;
	std::string compile_options;
};

struct target_t
{
	std::string name;
	std::vector<setup_t> setups;
	std::string target;
	std::string run;
};

inline std::vector<target_t> operator+(std::vector<target_t> a,
                                       std::vector<target_t> b)
{
	std::vector<target_t> result;
	result.reserve(a.size() + b.size());
	for (auto &t : a) result.push_back(std::move(t));
	for (auto &t : b) result.push_back(std::move(t));
	return result;
}

struct matrix_entry_t
{
	host_t host;
	std::vector<target_t> targets;

	inline friend std::ostream &operator<<(std::ostream &strm,
	                                       const matrix_entry_t &e)
	{
		size_t i = e.targets.size();
		for (const auto &t : e.targets)
		{
			--i;
			i += t.setups.size();
			for (const auto &s : t.setups)
			{
				strm << "{";
				strm << e.host;
				strm << "name:\"" << e.host.name << "-" << t.name << "-" << s.name
				     << "\",";
				strm << "setup_options:\"" << s.setup_options << "\",";
				strm << "compile_options:\"" << s.compile_options << "\",";
				strm << "build_type:\"" << build_type_string(s.build_type) << "\",";
				strm << "target:\"" << t.target << "\",";
				strm << "run:\"" << t.run << "\"";
				strm << "}";
				if (--i != 0) strm << ",";
			}
		}
		return strm;
	}
};

inline std::string quote(const std::string &str)
{
	using namespace std::literals::string_literals;
	return "\\\""s + str + "\\\""s;
}

inline std::string meson_option(const std::string &option,
                                const std::vector<std::string> &args)
{
	using namespace std::literals::string_literals;

	std::string result = "-D"s + option + "="s;
	if (!args.empty())
	{
		result += args[0];
		for (size_t i = 1U; i < args.size(); ++i) result += ","s + args[i];
	}
	if (args.size() > 1U) result = quote(result);
	result += " "s;
	return result;
}

inline void print_matrix(const std::vector<matrix_entry_t> &matrix)
{
	std::cout << "matrix=[";
	size_t i = matrix.size();
	for (const auto &e : matrix)
	{
		std::cout << e;
		if (--i != 0) std::cout << ",";
		std::cout << "";
	}
	std::cout << "]\n";
}
