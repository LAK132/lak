#include "lak/test.hpp"

#include "lak/string_view.hpp"

namespace embed_test
{
	extern lak::u8string_view meow;
}

BEGIN_TEST(embed)
{
	ASSERT_EQUAL(embed_test::meow, u8"meow"_view);
	return 0;
}
END_TEST()
