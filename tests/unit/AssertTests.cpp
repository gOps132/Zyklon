#include <doctest/doctest.h>

#include <Zyklon/Core/Core.h>

TEST_CASE("asserts are compiled out outside Debug builds")
{
	int evaluated = 0;
	ZYKLON_ASSERT(++evaluated > 0, "side effect {}", evaluated);
	ZYKLON_CORE_ASSERT(++evaluated > 0, "side effect");
#ifdef zyklon_ENABLE_ASSERTS
	CHECK(evaluated == 2);
#else
	CHECK(evaluated == 0);
#endif
}
