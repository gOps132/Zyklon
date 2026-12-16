// Run the production main with a windowless application. CTest checks its exit code.
namespace Zyklon {
struct Log {
	static void init(const char *) {}
};
struct Application {
	static Application *createApplication() { return new Application; }
	void run() {}
};
} // namespace Zyklon

#define ZYKLON_EXPORT
#define ZYKLON_CORE_WARN(...)
#define ZYKLON_CORE_INFO(...)
#include <Zyklon/Core/EntryPoint.h>
