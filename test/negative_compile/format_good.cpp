// Positive control for the negative-compile check in test/CMakeLists.txt: a
// valid literal format string MUST compile.
#include <mh/text/format.hpp>

std::string format_good()
{
	return mh::format("{} {}", 1, "x");
}
