#include <lak/array.hpp>
#include <lak/dsl/reader.hpp>
#include <lak/file/meson/options.hpp>
#include <lak/format.hpp>
#include <lak/main.inl>
#include <lak/string_literals/string.hpp>
#include <lak/string_literals/view.hpp>
#include <lak/string_utils.hpp>
#include <lak/system/file.hpp>

lak::error_code<int> lak_main(lak::span<char *> argv)
{
	argv = argv.subspan(1U);

	if (argv.size() != 2U)
	{
		std::cerr << "Usage: options2nix <input> <output>\n";
		return lak::err_t{EXIT_FAILURE};
	}

	lak::debugger.live_output_enabled = true;
	lak::debugger.live_errors_only    = true;

	lak::fs::path src = argv[0U];
	lak::fs::path dst = argv[1U];

	std::cerr << "Loading " << src << "\n";

	auto file = lak::ro_mmap_file(src).UNWRAP();

	auto str = lak::u8string_view(lak::span<const char8_t>(lak::span(*file)));

	auto options = lak::dsl::meson_options.parse(str).UNWRAP().value;

	std::cerr << "Converting to nix\n";

	lak::u8string out = u8"{\n"_str;

	for (auto &option : options)
	{
		if (option.visit(
		      [&](const auto &opt)
		      {
			      if (opt.deprecated.value.visit(
			            []<typename T>(const T &v)
			            {
				            if constexpr (lak::is_same_v<lak::remove_cvref_t<T>, bool>)
					            return v;
				            else
					            return true;
			            }))
				      return true;
			      out += lak::fmt<u8"\t{} = {{\n">(opt.name);
			      return false;
		      }))
			continue;

		option.visit(lak::overloaded{
		  [&](const lak::meson::options::array_option &opt)
		  {
			  out += u8"\t\ttype = \"array\";\n"_str;

			  if_let_some (const auto &choices, opt.choices)
			  {
				  out += u8"\t\tchoices = [\n"_str;
				  for (const auto &val : choices)
					  out += lak::fmt<u8"\t\t\t\"{}\"\n">(val);
				  out += u8"\t\t];\n"_str;
			  }

			  if_let_some (const auto &value, opt.value)
			  {
				  out += u8"\t\tvalue = [\n"_str;
				  for (const auto &val : value)
					  out += lak::fmt<u8"\t\t\t\"{}\"\n">(val);
				  out += u8"\t\t];\n"_str;
			  }
		  },
		  [&](const lak::meson::options::boolean_option &opt)
		  {
			  out += u8"\t\ttype = \"boolean\";\n"_str;

			  if_let_some (const auto &value, opt.value)
			  {
				  if (value)
					  out += u8"\t\tvalue = true;\n"_str;
				  else
					  out += u8"\t\tvalue = false;\n"_str;
			  }
		  },
		  [&](const lak::meson::options::combo_option &opt)
		  {
			  out += u8"\t\ttype = \"combo\";\n"_str;

			  out += u8"\t\tchoices = [\n"_str;
			  for (const auto &val : opt.choices)
				  out += lak::fmt<u8"\t\t\t\"{}\"\n">(val);
			  out += u8"\t\t];\n"_str;

			  if_let_some (const auto &value, opt.value)
			  {
				  out += lak::fmt<u8"\t\tvalue = \"{}\";\n">(value);
			  }
		  },
		  [&](const lak::meson::options::string_option &opt)
		  {
			  out += u8"\t\ttype = \"string\";\n"_str;

			  if_let_some (const auto &value, opt.value)
			  {
				  out += lak::fmt<u8"\t\tvalue = \"{}\";\n">(value);
			  }
		  },
		  [&](const lak::meson::options::integer_option &opt)
		  {
			  out += u8"\t\ttype = \"integer\";\n"_str;

			  out += lak::fmt<u8"\t\tvalue = {};\n">(opt.value);

			  if_let_some (const auto &min, opt.min)
			  {
				  out += lak::fmt<u8"\t\tmin = {};\n">(min);
			  }

			  if_let_some (const auto &max, opt.max)
			  {
				  out += lak::fmt<u8"\t\tmax = {};\n">(max);
			  }
		  },
		  [&](const lak::meson::options::feature_option &opt)
		  {
			  out += u8"\t\ttype = \"feature\";\n"_str;

			  if_let_some (const auto &value, opt.value)
			  {
				  switch (value)
				  {
					  case lak::meson::options::feature::enabled:
						  out += u8"\t\tvalue = \"enabled\";\n"_str;
						  break;
					  case lak::meson::options::feature::disabled:
						  out += u8"\t\tvalue = \"disabled\";\n"_str;
						  break;
					  case lak::meson::options::feature::automatic:
						  out += u8"\t\tvalue = \"auto\";\n"_str;
						  break;
					  default: ASSERT_UNREACHABLE();
				  }
			  }
		  },
		});

		out += u8"\t};\n";
	}

	out += u8"}\n"_str;

	std::cerr << "Saving to " << dst << "\n";

	if (!lak::save_file(dst, out))
	{
		std::cerr << "Failed to save file " << dst << "\n";
		return lak::err_t{EXIT_FAILURE};
	}

	return lak::ok_t{};
}
