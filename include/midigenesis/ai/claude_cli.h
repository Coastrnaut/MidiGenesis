#pragma once
// Claude Code CLI experiment backend, Qt-free part (MG-1205..1209, group A). The CLI backend runs experiment cells
// through Claude Code in print mode (`claude -p --output-format stream-json`) instead of the Claude Messages API. Owner
// rulings 2026-12-11 ~17:40 EST via the PM ("yea approved as recommended"): the CLI is used only by experiment lanes
// started explicitly with --backend cli, never by the in-app path (Q2); CLI cells are a separate arm and record the CLI
// version (Q5); Claude Code's stored credentials are never read, copied or logged (Q6); research v2's isolation flags
// are used and recorded on every cell (Q8). Nothing here starts a program or contacts anything; the Qt service layer
// (include/midigenesis/qt/claude_cli.h) starts the child process. Tests use a fake claude executable and are mocks.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg::ai {

// ---------------- MG-1205: flag table and help-text flag check ----------------

enum class CliFlagClass { Required, Optional, Forbidden };
std::string cliFlagClassName(CliFlagClass c);  // required | optional | forbidden

struct CliFlag {
    std::string name;  // long form, e.g. "--model"; "--print" also matches the short form "-p,"
    CliFlagClass cls = CliFlagClass::Required;
    std::string purpose;
};

// The flags the backend uses: 16 required (print mode, stream-json, isolation per research amendment v2), optional
// --max-turns and --effort (passed only when the installed help lists them) and the forbidden --bare (never passed: it
// forces API-key authentication). Table order is stable.
const std::vector<CliFlag>& cliBackendFlags();

struct CliFlagRow {
    std::string flag;
    CliFlagClass cls = CliFlagClass::Required;
    bool present = false;
    std::string purpose;
};

struct CliFlagReport {
    std::vector<CliFlagRow> rows;              // table order
    std::vector<std::string> missingRequired;  // names of absent required flags
    bool ok = false;                           // true exactly when missingRequired is empty
    bool mock = false;                         // the help text came from the fake claude executable
    std::string versionText;                   // the `--version` text the report was made with (may be empty)
    // True when the flag is in the table, present and not forbidden.
    bool mayPass(std::string_view flag) const;
};

// True when `flag` appears in `helpText` as a whole option token: preceded by the start of a line, a space or a comma
// and followed by the end of the line, a space, a comma, '=', '<' or '['. CRLF and LF line endings read the same.
bool cliHelpListsFlag(std::string_view helpText, std::string_view flag);
// Checks every flag of cliBackendFlags() against a help text. Starts nothing, contacts nothing.
CliFlagReport checkCliHelp(std::string_view helpText, bool mock, std::string versionText = {});
// Schema mg.claude_cli.flag_report/1 (specs/1205-mg-1205-cli-fake-and-flags/contracts/flag-report.md).
Json flagReportJson(const CliFlagReport& report);

}  // namespace mg::ai
