// UX inventory Markdown renderer (MG-840, R6-264): byte-exact port of render_md() in scripts/ux_inventory.py with the
// short(), _c() and _yn() helpers it uses. generated-files check compares the committed inventory.md with this
// rendering of the committed inventory.json. Qt-free, standard C++20.
#pragma once

#include "json.h"

#include <string>

namespace mgledger {

// ux_inventory.render_md(inv) as UTF-8 (WTF-8 for lone surrogates). Throws PythonError where Python raises
// (KeyError, TypeError, AttributeError on a malformed inventory).
std::string renderUxInventoryMd(const Value& inv);

}  // namespace mgledger
