#include "lak/test.hpp"

#include "lak/file/meson/options.hpp"

#include "lak/string_literals/string.hpp"
#include "lak/string_literals/view.hpp"

BEGIN_TEST(file_meson_options)
{
	{
		auto file   = u8""_view;
		auto result = lak::dsl::meson_options.parse(file).UNWRAP().value;

		ASSERT_EQUAL(result.size(), 0U);
	}

	{
		auto file   = u8"#this is a comment"_view;
		auto result = lak::dsl::meson_options.parse(file).UNWRAP().value;

		ASSERT_EQUAL(result.size(), 0U);
	}

	{
		auto file =
		  u8R"(option(
	'this is a boolean option',
	type: 'boolean',
	value: true,
	yield: false,
))"_view;
		auto options = lak::dsl::meson_options.parse(file).UNWRAP().value;

		ASSERT_EQUAL(options.size(), 1U);
		ASSERT(options[0U].template holds<lak::meson::options::boolean_option>());
		auto &opt =
		  *options[0U].template get<lak::meson::options::boolean_option>();
		ASSERT_EQUAL(opt.name, u8"this is a boolean option"_view);
		ASSERT_EQUAL(opt.description, u8""_view);
		ASSERT(opt.value.has_value());
		ASSERT(*opt.value);
		ASSERT(opt.yield.has_value());
		ASSERT(!*opt.yield);
	}

	{
		auto file =
		  u8R"(option(
	'this is a boolean option',
	type: 'boolean',
	value: false,
	yield: true,
))"_view;
		auto options = lak::dsl::meson_options.parse(file).UNWRAP().value;

		ASSERT_EQUAL(options.size(), 1U);
		ASSERT(options[0U].template holds<lak::meson::options::boolean_option>());
		auto &opt =
		  *options[0U].template get<lak::meson::options::boolean_option>();
		ASSERT_EQUAL(opt.name, u8"this is a boolean option"_view);
		ASSERT_EQUAL(opt.description, u8""_view);
		ASSERT(opt.value.has_value());
		ASSERT(!*opt.value);
		ASSERT(opt.yield.has_value());
		ASSERT(*opt.yield);
	}

	{
		auto file =
		  u8R"(option(
	'this is an array option',
	type: 'array',
	choices: ['hello', 'world'],
	value: ['world'],
	yield: true,
))"_view;
		auto options = lak::dsl::meson_options.parse(file).UNWRAP().value;

		ASSERT_EQUAL(options.size(), 1U);
		ASSERT(options[0U].template holds<lak::meson::options::array_option>());
		auto &opt = *options[0U].template get<lak::meson::options::array_option>();
		ASSERT_EQUAL(opt.name, u8"this is an array option"_view);
		ASSERT_EQUAL(opt.description, u8""_view);
		ASSERT(opt.choices.has_value());
		ASSERT_EQUAL(opt.choices->size(), 2U);
		ASSERT_EQUAL((*opt.choices)[0U], u8"hello"_view);
		ASSERT_EQUAL((*opt.choices)[1U], u8"world"_view);
		ASSERT(opt.value.has_value());
		ASSERT_EQUAL(opt.value->size(), 1U);
		ASSERT_EQUAL((*opt.value)[0U], u8"world"_view);
		ASSERT(opt.yield.has_value());
		ASSERT(*opt.yield);
	}

	return EXIT_SUCCESS;
}
END_TEST()
