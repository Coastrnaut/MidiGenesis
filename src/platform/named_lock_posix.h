#pragma once
// MG-5233: where the named process lock lies off Windows. Inside the platform part; the header is for the class and its test.
#include <string>

namespace mg::platform::detail {

// The one lock folder of this user on this computer. No environment variable is read. "" when the system names none.
std::string lockFolder();

// Makes the folder when it is missing. True only when it is a real folder of this user that nobody else may use.
bool makeLockFolder(const std::string& folder);

// For the test only: every lock of this process then lies in `folder`; "" goes back to the user's own.
void useLockFolderForTest(const std::string& folder);
// For the test only: after `skip` more calls, one lock call (or one open of a lock file) of this process fails with `error`.
void failLockCallForTest(int error, int skip = 0);
void failOpenForTest(int error, int skip = 0);

}  // namespace mg::platform::detail
