#include "main.hpp"

int main()
{
	using namespace std::literals::string_literals;

	std::vector<matrix_entry_t> entries = {
	  {
	    .host = wine_x64_host,
	    .targets =
	      {
	        {
	          .setups = {{.name          = "release"s,
	                      .setup_options = {},
	                      .build_type    = build_type_t::release}},
	          .target = "lak-windows-x86_64"s,
	          .run    = "wine install/bin/lak_test.exe --help ; "
	                    "wine install/bin/lak_test.exe --testall"s,
	        },
	      },
	  },
	};

	print_matrix(entries);

	return EXIT_SUCCESS;
}
