#include "lak/file/meson/options.hpp"

#include "options.ebnf.hpp"

lak::dsl::result<typename lak::dsl::meson_options_t::value_type>
lak::dsl::meson_options_t::parse(lak::u8string_view str) const
{
	return lak::options_parse::options.parse(str);
}
