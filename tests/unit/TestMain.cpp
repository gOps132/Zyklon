#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>

#include <Zyklon/Core/Log.h>

int main(int argc, char **argv)
{
	Zyklon::Log::init("UnitTests");
	return doctest::Context(argc, argv).run();
}
