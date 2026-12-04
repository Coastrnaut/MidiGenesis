// See output.h.
#include "output.h"

#include "pyfmt.h"
#include "text.h"

#include <cstdio>

namespace mgledger {

bool writePiece(const std::string& utf8) {
    auto enc = encodeStdout(wtf8ToU32(utf8));
    if (!enc) return false;
    std::fwrite(enc->data(), 1, enc->size(), stdout);
    return true;
}

void printArgs(const std::vector<std::string>& args) {
    for (size_t i = 0; i < args.size(); ++i) {
        if (i) writePiece(" ");
        if (!writePiece(args[i])) {
            std::fflush(stdout);
            throw PythonError("UnicodeEncodeError: message cannot be encoded for stdout");
        }
    }
    writePiece("\n");
    std::fflush(stdout);
}

}  // namespace mgledger
