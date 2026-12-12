#include "main.hpp"

int main()
{
	using namespace std::literals::string_literals;

	std::vector<target_t> common_targets = {
	  {
	    .setups = {{
	      .name          = "build examples"s,
	      .setup_options = meson_option("lak_enable_examples", {"true"}) +
	                       meson_option("lak_enable_windowing", {"true"}) +
	                       meson_option("lak_enable_glm", {"true"}) +
	                       meson_option("lak_enable_imgui", {"true"}),
	      .build_type = build_type_t::debug_optimised,
	    }},
	    .target = "basic_program "
	              "nbt-view "
	              "template"s,
	    .run    = {},
	  },
	  {
	    .setups = {{
	      .name          = "core tests"s,
	      .setup_options = meson_option("lak_enable_tests", {"true"}),
	      .build_type    = build_type_t::debug_optimised,
	    }},
	    .target = "lak_test"s,
	    .run    = "./lak_test --help ; "
	              "./lak_test --testall"s,
	  },
	};

	std::vector<target_t> native_targets =
	  std::vector<target_t>{
	    {
	      .setups = {{
	                   .name = "commandline tests"s,
	                   .setup_options =
	                     meson_option("lak_enable_tests", {"true"}) +
	                     meson_option("lak_enable_godot_cpp", {"true"}) +
	                     meson_option("lak_enable_lua", {"true"}) +
	                     meson_option("lak_enable_stb", {"true"}) +
	                     meson_option("lak_enable_stb_image", {"true"}) +
	                     meson_option("lak_enable_stb_image_write", {"true"}),
	                   .build_type = build_type_t::debug_optimised,
	                 },
	                 {
	                   .name = "windowing tests"s,
	                   .setup_options =
	                     meson_option("lak_enable_tests", {"true"}) +
	                     meson_option("lak_enable_windowing", {"true"}) +
	                     meson_option("lak_use_native_file_dialog", {"false"}) +
	                     meson_option("sdl2_from_source", {"true"}) +
	                     meson_option("lak_backend", {"sdl2"}) +
	                     meson_option("lak_enable_glm", {"true"}) +
	                     meson_option("lak_enable_imgui", {"true"}),
	                   .build_type = build_type_t::debug_optimised,
	                 }},
	      .target = "lak_test"s,
	      .run    = "./lak_test --help ; "
	                "./lak_test --testall"s,
	    },
	    {
	      .setups = {{
	        .name          = "build cobalt"s,
	        .setup_options = meson_option("lak_enable_tests", {"false"}) +
	                         meson_option("lak_enable_examples", {"true"}) +
	                         meson_option("lak_enable_windowing", {"true"}) +
	                         meson_option("sdl2_from_source", {"true"}) +
	                         meson_option("lak_backend", {"sdl2"}) +
	                         meson_option("lak_renderer", {"cobalt"}) +
	                         meson_option("lak_enable_glm", {"true"}) +
	                         meson_option("lak_enable_imgui", {"true"}),
	        .build_type = build_type_t::debug_optimised,
	      }},
	      .target = "hello-cobalt"s,
	      .run    = {},
	    },
	  } +
	  common_targets;

	std::vector<target_t> windows_targets =
	  std::vector<target_t>{
	    {
	      .setups =
	        {{
	           .name = "commandline tests"s,
	           .setup_options =
	             meson_option("lak_enable_tests", {"true"}) +
	             // "Compatibility with CMake < 3.5 has been removed from CMake."
	             // meson_option("lak_enable_libfive", {"true"}) +
	             meson_option("lak_enable_lmdb", {"true"}),
	           .build_type = build_type_t::debug_optimised,
	         },
	         {
	           .name = "windowing tests"s,
	           .setup_options =
	             meson_option("lak_enable_tests", {"true"}) +
	             meson_option("lak_enable_windowing", {"true"}) +
	             meson_option("lak_use_native_file_dialog", {"true"}) +
	             meson_option("lak_backend", {"win32"}) +
	             meson_option("lak_enable_glm", {"true"}) +
	             meson_option("lak_enable_imgui", {"true"}),
	           .build_type = build_type_t::debug_optimised,
	         }},
	      .target = "lak_test"s,
	      .run    = "./lak_test --help ; "
	                "./lak_test --testall"s,
	    },
	    {
	      .setups = {{
	        .name          = "build cobalt"s,
	        .setup_options = meson_option("lak_enable_tests", {"false"}) +
	                         meson_option("lak_enable_examples", {"true"}) +
	                         meson_option("lak_enable_windowing", {"true"}) +
	                         meson_option("lak_backend", {"win32"}) +
	                         meson_option("lak_renderer", {"cobalt"}) +
	                         meson_option("lak_enable_glm", {"true"}) +
	                         meson_option("lak_enable_imgui", {"true"}),
	        .build_type = build_type_t::debug_optimised,
	      }},
	      .target = "hello-cobalt"s,
	      .run    = {},
	    },
	  } +
	  common_targets;
	for (auto &t : windows_targets)
	{
		for (auto &s : t.setups) s.setup_options += " --vsenv"s;
		if (!t.run.empty()) t.run = "cd build ; "s + t.run;
	}

	std::vector<target_t> windows_x86_targets = common_targets;
	for (auto &t : windows_x86_targets) t.run = "cd build ; "s + t.run;

	std::vector<target_t> ubuntu_targets = native_targets;
	for (auto &t : ubuntu_targets)
	{
		for (auto &s : t.setups) s.build_type = build_type_t::debug;
		if (!t.run.empty()) t.run = "cd build ; "s + t.run;
	}

	std::vector<target_t> ubuntu_x86_targets = common_targets;
	for (auto &t : ubuntu_x86_targets)
	{
		for (auto &s : t.setups) s.build_type = build_type_t::debug;
		if (!t.run.empty()) t.run = "cd build ; "s + t.run;
	}

	std::vector<target_t> macos_targets = native_targets;
	for (auto &t : macos_targets)
		if (!t.run.empty()) t.run = "cd build ; "s + t.run;

	std::vector<matrix_entry_t> entries = {
	  // --- x64 ---
	  {
	    .host    = windows_x64_host,
	    .targets = windows_targets,
	  },
	  {
	    .host    = ubuntu_x64_host,
	    .targets = ubuntu_targets,
	  },
	  {
	    .host    = macos_x64_host,
	    .targets = macos_targets,
	  },
	  {
	    .host    = wine_x64_host,
	    .targets = {{
	      .setups = {{
	        .name          = "core tests"s,
	        .setup_options = {},
	        .build_type    = build_type_t::plain,
	      }},
	      .target = "lak"s,
	      .run    = "cd result/bin ; "
	                "wine lak_test.exe --help ; "
	                "wine lak_test.exe --testall"s,
	    }},
	  },
	  {
	    .host    = nixos_x64_host,
	    .targets = {{
	      .setups = {{
	        .name          = "core tests"s,
	        .setup_options = {},
	        .build_type    = build_type_t::plain,
	      }},
	      .target = "lak"s,
	      .run    = "cd result/bin ; "
	                "./lak_test --help ; "
	                "./lak_test --testall"s,
	    }},
	  },

	  // --- arm64 ---
	  // {
	  //   .host    = windows_arm64_host,
	  //   .targets = windows_targets,
	  // },
	  // {
	  //   .host    = ubuntu_arm64_host,
	  //   .targets = native_targets,
	  // },
	  {
	    .host    = macos_arm64_host,
	    .targets = macos_targets,
	  },

	  // --- x86 ---
	  {
	    .host    = windows_x86_host,
	    .targets = windows_x86_targets,
	  },
	  {
	    .host    = ubuntu_x86_host,
	    .targets = ubuntu_x86_targets,
	  },

	  // --- wasm32 ---
	  {
	    .host    = wasm32_host,
	    .targets = {{
	      .setups = {{.setup_options =
	                    "--cross-file=cross/emscripten.txt "
	                    "--cross-file=cross/wasm32.txt "
	                    "--buildtype=debugoptimized "s +
	                    meson_option("lak_enable_tests", {"true"})}},
	      .target = "lak_test"s,
	      .run    = "node build/lak_test.js --help ;"
	                "node build/lak_test.js --testall"s,
	    }},
	  },

	  // --- wasm64 ---
	  {
	    .host    = wasm64_host,
	    .targets = {{
	      .setups = {{.setup_options =
	                    "--cross-file=cross/emscripten.txt "
	                    "--cross-file=cross/wasm64.txt "
	                    "--buildtype=debugoptimized "s +
	                    meson_option("lak_enable_tests", {"true"})}},
	      .target = "lak_test"s,
	      .run    = "node build/lak_test.js --help ;"
	                "node build/lak_test.js --testall"s,
	    }},
	  },
	};

	print_matrix(entries);

	return EXIT_SUCCESS;
}
