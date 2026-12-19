#pragma once
// Machine-readable studio command catalog (MG-684, R6-062). Built at run time from the one studio registration table
// (Registry rows and their CatalogInfo), so a command a later feature registers appears without a catalog edit.
// `studio --help --json` prints it inside the mg.studio.cli/1 envelope (command "help"); tests/resources/generated/reference/cli/command-catalog.md is
// generated from catalogMarkdown(). Qt-free, network-free.
#include <map>
#include <set>
#include <string>
#include <vector>

#include "studio_core.h"

namespace mg::studio {

inline constexpr const char* kCatalogSchema = "mg.studio.catalog/1";
inline constexpr const char* kInvalidParamsCode = "studio.usage.params";  // exit 2 through studio.usage.*

struct HostInfo {
    std::string program;
    bool persistentStore = false;
};

// The whole catalog of `registry` as seen by `host`.
Json catalogJson(const Registry& registry, const HostInfo& host);
// `studio <words> --help --json`: entries whose words start with `words`, else the one command `words` names (longest
// registered prefix), else studio.usage.unknown_command. Empty words: the whole catalog.
Result<Json> catalogForWords(const Registry& registry, const HostInfo& host, const std::vector<std::string>& words);
// Catalog minor number: the number of entries (deprecation entries included); it never decreases.
int catalogMinor(const Registry& registry);
// One line "<id>: <problem>" per incomplete or invalid entry; empty when every entry is complete.
std::vector<std::string> catalogDefects(const Registry& registry);
// Missing or invalid fields of one row (the `missing` list of its entry).
std::vector<std::string> entryProblems(const CommandRow& row);
// Host-independent page text of tests/resources/generated/reference/cli/command-catalog.md.
std::string catalogMarkdown(const Registry& registry);
// The studio CLI reference (MG-916) over a host's catalog and the sorted field names of its --help --json envelope.
// live: the current list, tests/resources/generated/reference/cli/cli-reference.md (cmake/regen_generated.cmake).
// Otherwise evidence.py render_cli_reference byte for byte, the text of evidence-release/cli.md (restored at
// 6486ee3b9), which regen_generated and goldens_update no longer write.
std::string cliReferenceMarkdown(const Json& catalog, const std::vector<std::string>& envelopeFields, bool live = false);
// Validates params against the row's parameter schema (no schema: ok). Failure: studio.usage.params naming the pointer.
Status validateParams(const CommandRow& row, const Json& params);
// MG-3548: no option is dropped. `options` holds every option of the command line with all of its values. A parameter of the
// row's schema that is not in `params` yet is added with the schema's type. Any option that neither the program nor the row
// knows is refused, so is an option whose parameter --params gives another value, and so is a command option beside a request file (`request`). Failure: studio.usage.params naming the
// option and the nearest known one. A row without a usable schema is not checked.
Status takeOptions(const CommandRow& row, const std::map<std::string, std::vector<std::string>>& options, bool request, Json& params);
// MG-1646: the options of the row documented as repeatable: every parameter of list type (as option names), and
// compile-seed where the row has compile_seeds. Any other option given twice is refused.
std::set<std::string> repeatableOptions(const CommandRow& row);
// The yes/no parameters of the row as option names.
std::vector<std::string> yesNoOptions(const CommandRow& row);

}  // namespace mg::studio
