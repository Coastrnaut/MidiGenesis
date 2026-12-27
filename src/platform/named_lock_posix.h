#pragma once
// MG-5233: where the named process lock lies off Windows. Inside the platform part; the header is for the class and its test.
#include <string>

namespace mg::platform::detail {

// The one lock folder of this user on this computer. No environment variable is read. "" when the system names none.
std::string lockFolder();

// Makes the folder when it is missing. True only when it is a real folder of this user that nobody else may use.
bool makeLockFolder(const std::string& folder);

}  // namespace mg::platform::detail
