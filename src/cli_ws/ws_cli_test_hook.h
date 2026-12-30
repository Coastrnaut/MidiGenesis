#pragma once
// MG-4909 test only: called with the options of every read-only open of midigenesis_ws before it runs, so that a test can
// upgrade the song between two opens or give an open a fault. Empty in the program.
#include <functional>

namespace mg::ws {
struct SqliteOptions;
}

namespace mg::wscli {
std::function<void(ws::SqliteOptions&)>& readOnlyOpenHookForTest();
}
