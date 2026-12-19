#include <doctest/doctest.h>

#include <Zyklon/Core/FixedTimestep.h>

using Zyklon::FixedTimestep;

namespace {
int simulate(double p_fps, double p_seconds)
{
	FixedTimestep ft;
	int ticks = 0;
	const int frames = static_cast<int>(p_fps * p_seconds);
	for (int i = 0; i < frames; ++i) {
		ft.advance(1.0 / p_fps);
		while (ft.step())
			++ticks;
	}
	return ticks;
}
} // namespace

TEST_CASE("FixedTimestep ticks at 60 Hz regardless of frame rate")
{
	for (double fps : {30.0, 60.0, 144.0, 240.0})
		CHECK(simulate(fps, 10.0) == doctest::Approx(600).epsilon(0.01));
}

TEST_CASE("FixedTimestep clamps long frames")
{
	FixedTimestep ft;
	ft.advance(10.0);
	int ticks = 0;
	while (ft.step())
		++ticks;
	CHECK(ticks <= 15); // 0.25 s / (1/60 s)
	CHECK(ticks >= 14);
}

TEST_CASE("FixedTimestep alpha is leftover fraction")
{
	FixedTimestep ft;
	ft.advance(FixedTimestep::DEFAULT_STEP * 1.5);
	CHECK(ft.step());
	CHECK(!ft.step());
	CHECK(ft.alpha() == doctest::Approx(0.5f));
	ft.advance(-1.0); // negative deltas are ignored
	CHECK(ft.alpha() == doctest::Approx(0.5f));
}
