// Python print() on this process's stdout (MG-838, moved from main.cpp of MG-837): each argument, separator and the
// line end is one TextIOWrapper.write(), encoded with the platform's stdout encoding (cp1252 on Windows, UTF-8
// elsewhere). A piece that cannot be encoded is not written and PythonError (UnicodeEncodeError) is thrown, as Python
// stops there with the earlier pieces already written.
#pragma once

#include <string>
#include <vector>

namespace mgledger {

bool writePiece(const std::string& utf8);
// print(*args)
void printArgs(const std::vector<std::string>& args);
inline void printLine(const std::string& s) { printArgs({s}); }

}  // namespace mgledger
