// Python json.dumps variants the report and baseline commands need (MG-839, R6-263): sort_keys, ensure_ascii=False
// and compact separators, beside the MG-837 writer (dumpIndent2, key order as read, ASCII escapes).
#pragma once

#include "json.h"

#include <string>

namespace mgledger {

struct DumpOptions {
    int indent = -1;          // -1: no newlines (Python indent=None)
    bool sortKeys = false;
    bool ensureAscii = true;
    std::string itemSep = ", ";  // Python default without indent; "," with indent
    std::string keySep = ": ";
};

// json.dumps(v, **options). With ensureAscii false, a lone surrogate throws PythonError (the text could not be
// encoded as UTF-8 afterwards, which is what every caller does).
std::string pyDumps(const Value& v, const DumpOptions& o);

// canon(): json.dumps(rec, sort_keys=True, ensure_ascii=False, separators=(",", ":")) (UTF-8 bytes).
std::string pyCanon(const Value& v);

// json.dumps(v, indent=2, sort_keys=True, ensure_ascii=ascii)
std::string pyDumpsIndent2Sorted(const Value& v, bool ensureAscii);

}  // namespace mgledger
