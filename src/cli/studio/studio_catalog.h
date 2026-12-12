#pragma once
// Machine-readable studio command catalog (MG-684, R6-062). Built at run time from the one studio registration table
// (Registry rows and their CatalogInfo), so a command a later feature registers appears without a catalog edit.
// `studio --help --json` prints it inside the mg.studio.cli/1 envelope (command "help"); tests/resources/generated/reference/cli/command-catalog.md is
// generated from catalogMarkdown(). Qt-free, network-free.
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
// The evidence pack's studio CLI reference (tests/resources/generated/engineering/rounds/round6/evidence-release/cli.md, MG-916):
// evidence.py render_cli_reference over a host's catalog and the sorted field names of its --help --json envelope.
std::string cliReferenceMarkdown(const Json& catalog, const std::vector<std::string>& envelopeFields);
// Validates params against the row's parameter schema (no schema: ok). Failure: studio.usage.params naming the pointer.
Status validateParams(const CommandRow& row, const Json& params);

}  // namespace mg::studio
