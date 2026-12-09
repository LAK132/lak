#ifndef LAK_FILE_MESON_OPTIONS_HPP
#define LAK_FILE_MESON_OPTIONS_HPP

#include "lak/array.hpp"
#include "lak/dsl/concepts.hpp"
#include "lak/dsl/dsl.hpp"
#include "lak/optional.hpp"
#include "lak/string.hpp"
#include "lak/variant.hpp"

namespace lak
{
	namespace meson
	{
		namespace options
		{
			enum struct feature
			{
				enabled,
				disabled,
				automatic,
			};

			struct deprecation
			{
				lak::variant<bool,
				             lak::array<lak::u8string>,
				             lak::array<lak::pair<lak::u8string, lak::u8string>>>
				  value;

				deprecation() : value(false) {}
				deprecation(bool v) : value(v) {}
				deprecation(lak::u8string v) : value(lak::array<lak::u8string>{})
				{
					value.template get<lak::array<lak::u8string>>()->push_back(
					  lak::move(v));
				}
				deprecation(lak::array<lak::u8string> v) : value(lak::move(v)) {}
				deprecation(lak::array<lak::pair<lak::u8string, lak::u8string>> v)
				: value(lak::move(v))
				{
				}

				deprecation(const deprecation &)            = default;
				deprecation(deprecation &&)                 = default;
				deprecation &operator=(const deprecation &) = default;
				deprecation &operator=(deprecation &&)      = default;
			};

			struct base_option
			{
				lak::u8string name;
				lak::u8string description;
				lak::optional<bool> yield;
				lak::meson::options::deprecation deprecated;
			};

			struct array_option : public lak::meson::options::base_option
			{
				lak::optional<lak::array<lak::u8string>> choices;
				lak::optional<lak::array<lak::u8string>> value;
			};

			struct boolean_option : public lak::meson::options::base_option
			{
				lak::optional<bool> value;
			};

			struct combo_option : public lak::meson::options::base_option
			{
				lak::array<lak::u8string> choices;
				lak::optional<lak::u8string> value;
			};

			struct string_option : public lak::meson::options::base_option
			{
				lak::optional<lak::u8string> value;
			};

			struct integer_option : public lak::meson::options::base_option
			{
				intmax_t value;
				lak::optional<intmax_t> min;
				lak::optional<intmax_t> max;
			};

			struct feature_option : public lak::meson::options::base_option
			{
				lak::optional<lak::meson::options::feature> value;
			};

			using option = lak::variant<lak::meson::options::array_option,
			                            lak::meson::options::boolean_option,
			                            lak::meson::options::combo_option,
			                            lak::meson::options::string_option,
			                            lak::meson::options::integer_option,
			                            lak::meson::options::feature_option>;
		}
	}

	namespace dsl
	{
		struct meson_options_t
		{
			static constexpr auto is_pure_match = false;

			using value_type = lak::array<lak::meson::options::option>;

			lak::dsl::result<value_type> parse(lak::u8string_view str) const;
		};

		constexpr meson_options_t meson_options;

		static_assert(lak::dsl::concepts::parser<lak::dsl::meson_options_t>);
	}
}

#endif
