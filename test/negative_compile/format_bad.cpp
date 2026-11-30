// Negative-compile check (see test/CMakeLists.txt): referencing a format
// argument that was not passed must be rejected at compile time by the typed
// mh::format API.
#include <mh/text/format.hpp>

std::string format_bad()
{
	return mh::format("{} {}", 1);
}
