#pragma once
// MG-3679: `midigenesis envelope write|check|pool`. Contract: specs/3679-mg-3679-arm-evidence-envelope/contracts/envelope.md.
#include <ostream>
#include <string>
#include <vector>

namespace mg::cli {
// args: everything after `envelope`. Exit 0 ok, 3 flagged, 2 refused.
int runEnvelopeCommand(const std::vector<std::string>& args, std::ostream& out, std::ostream& err);
}  // namespace mg::cli
