// workspace-access (CTest governance.workspace_access, governance.workspace_access_negative,
// governance.workspace_access_negative_sql): MG-322 architecture check, only the workspace storage adapter touches the
// database. Port of scripts/workspace_access_check.py (MG-848) with the same rules and messages.
//   mg_repo_check workspace-access [--root DIR] [--self-test] [--plant DIR]
// Front ends (studio GUI, CLI, MCP, visual host) and the Qt-free core reach the workspace only through the shared
// command contract / WorkspaceService (include/midigenesis/workspace/commands.h). Any direct database access there
// (QSqlDatabase, QSqlQuery, QSQLITE, the SQLite C API, or the workspace database file name) is a violation. Allowed:
// the storage adapter (src/workspace_qt/, include/midigenesis/workspace_qt/) and the rebuildable library index
// (src/qt/library.cpp, MG-105). MG-323: in the adapter, SQL runs only through runSql()/runPlain()/prepare()/exec()
// with constant text. Also checks that every command named in the MG-322 contract is implemented.
// Exit 0 ("workspace_access_check: OK ..."), 1 violations (one 'ERROR ...' line each).
#include <iostream>
#include <regex>
#include <set>

#include "checks/gov_text.h"

namespace mg::repo_check {
namespace {

const char* const kScanned[] = {"src/gui", "src/cli", "src/cli_ws", "src/mcp", "src/visualhost", "src/workspace",
                                "src/core", "src/orchestration", "include/midigenesis/gui", "include/midigenesis/mcp",
                                "include/midigenesis/workspace"};
// The one line of the core that may hold the database file name (MG-4218): the consent store needs it to tell one song folder
// from another by the file's identity, and never opens the file. Any other line or file is a violation.
constexpr const char* kNameFile = "include/midigenesis/workspace/consent_store.h";
constexpr const char* kNameLine = "inline constexpr const char* kSongDatabaseFileName = \"workspace.sqlite\";";
const std::set<std::string> kExtensions = {".cpp", ".h", ".hpp", ".cc", ".txt"};
const char* const kCommands[] = {"workspace.info", "branch.list", "branch.create", "snapshot.read", "change.stage",
                                 "change.commit", "revision.restore", "history.list", "checkpoint.create",
                                 "checkpoint.latest"};

// re.sub(r'"(?:[^"\\]|\\.)*"', '""', s)
std::string blankStrings(const std::string& s) {
    std::string out;
    std::size_t i = 0;
    const std::size_t n = s.size();
    while (i < n) {
        if (s[i] == '"') {
            std::size_t k = i + 1;
            bool closed = false;
            while (k < n) {
                if (s[k] == '"') {
                    closed = true;
                    break;
                }
                if (s[k] == '\\') {
                    if (k + 1 < n && s[k + 1] != '\n') {
                        k += 2;
                        continue;
                    }
                    break;
                }
                ++k;
            }
            if (closed) {
                out += "\"\"";
                i = k + 1;
                continue;
            }
        }
        out += s[i++];
    }
    return out;
}

// Text of argument `index` of a call whose '(' ends at start (balanced parentheses, quotes skipped).
std::string callArgs(const std::string& text, std::size_t start, int index) {
    int depth = 1, arg = 0;
    std::size_t i = start;
    bool inStr = false;
    std::string out;
    while (i < text.size() && depth) {
        const char c = text[i];
        if (inStr) {
            if (c == '\\') {
                out += text.substr(i, 2);
                i += 2;
                continue;
            }
            if (c == '"') inStr = false;
            out += c;
        } else if (c == '"') {
            inStr = true;
            out += c;
        } else if (c == '(') {
            ++depth;
            out += c;
        } else if (c == ')') {
            --depth;
            if (depth) out += c;
        } else if (c == ',' && depth == 1) {
            if (arg == index) break;
            ++arg;
            out.clear();
        } else {
            out += c;
        }
        ++i;
    }
    return blankStrings(out);
}

int run(const Context& ctx);

std::vector<gov::Plant> plants() {
    const auto commandsCpp = [](const fs::path& d, const std::vector<std::string>& skip) {
        std::string t = "// planted command table\n";
        for (const char* c : kCommands)
            if (std::find(skip.begin(), skip.end(), c) == skip.end()) t += std::string("    {\"") + c + "\", &run},\n";
        gov::writeFile(d, "src/workspace/commands.cpp", t);
    };
    std::vector<gov::Plant> p;
    p.push_back({"clean", [=](const fs::path& d, const fs::path&) {
                     commandsCpp(d, {});
                     gov::writeFile(d, "src/gui/ok.cpp", "auto r = executeCommand(service, request, actor);\n");
                     gov::writeFile(d, "src/workspace_qt/store.cpp",
                                    "void f(){ runSql(impl, \"UPDATE a SET b = 1 + 2\"); q.prepare(QStringLiteral(\"SELECT 1\")); }\n");
                     gov::writeFile(d, "src/qt/library.cpp", "QSqlDatabase db; // library index, allowed\n");
                 },
                 0, {"workspace_access_check: OK (3 files scanned, 10 commands)"}});
    p.push_back({"direct_db_fixture", [](const fs::path& d, const fs::path& repo) {
                     py::copyTree(repo / "tests" / "fixtures" / "workspace" / "access_negative", d);
                 },
                 1, {"ERROR direct database access", "src/gui/direct_db.cpp.txt"}});
    p.push_back({"spliced_sql_fixture", [](const fs::path& d, const fs::path& repo) {
                     py::copyTree(repo / "tests" / "fixtures" / "workspace" / "access_negative_sql", d);
                 },
                 1, {"spliced.cpp:4 ", "spliced.cpp:6 "}});
    p.push_back({"core_sqlite_call", [=](const fs::path& d, const fs::path&) {
                     commandsCpp(d, {});
                     gov::writeFile(d, "src/core/x.h", "int f(){ return sqlite3_open(path, &db); }\n");
                 },
                 1, {"'sqlite3_open'", "src/core/x.h:1"}});
    p.push_back({"database_file_name_in_mcp", [=](const fs::path& d, const fs::path&) {
                     commandsCpp(d, {});
                     gov::writeFile(d, "src/mcp/m.cpp", "auto p = dir / \"workspace.sqlite\";\n");
                 },
                 1, {"'workspace.sqlite'"}});
    p.push_back({"database_file_name_in_consent_store", [=](const fs::path& d, const fs::path&) {
                     commandsCpp(d, {});
                     gov::writeFile(d, kNameFile, std::string(kNameLine) + "  // the name only\n");
                 },
                 0, {}});
    p.push_back({"database_file_opened_in_consent_store", [=](const fs::path& d, const fs::path&) {
                     commandsCpp(d, {});
                     gov::writeFile(d, kNameFile, std::string(kNameLine) + "\nauto p = dir / \"workspace.sqlite\";\n");
                 },
                 1, {"consent_store.h:2 "}});
    p.push_back({"arg_spliced_prepare", [=](const fs::path& d, const fs::path&) {
                     commandsCpp(d, {});
                     gov::writeFile(d, "src/workspace_qt/a.cpp",
                                    "void f(){\n  q.prepare(QString(\"SELECT %1\").arg(id));\n  runPlain(db, std::to_string(n));\n}\n");
                 },
                 1, {"a.cpp:2 ", "a.cpp:3 "}});
    p.push_back({"missing_command", [=](const fs::path& d, const fs::path&) { commandsCpp(d, {"history.list"}); }, 1,
                 {"command 'history.list'"}});
    p.push_back({"missing_commands_file", [](const fs::path& d, const fs::path&) {
                     gov::writeFile(d, "src/gui/ok.cpp", "int x;\n");
                 },
                 1, {"src/workspace/commands.cpp missing"}});
    return p;
}

int run(const Context& ctx) {
    if (const auto dir = gov::plantDir(ctx)) return gov::writePlants(plants(), *dir, ctx.root, "workspace-access");
    const fs::path& root = ctx.root;
    static const std::regex pattern(R"(QSqlDatabase|QSqlQuery|QSQLITE|\bsqlite3_\w+|workspace\.sqlite)");
    static const std::regex sqlCall(R"(\b(runSql|runPlain|prepare|exec)\()");
    static const std::regex splice(R"(\+|\.arg\(|QString::number|std::to_string)");
    std::vector<std::string> errors;
    std::size_t scanned = 0;
    for (const char* base : kScanned) {
        for (const auto& path : gov::rglobFiles(root / pathFromUtf8(base))) {
            if (!kExtensions.count(gov::suffix(path))) continue;
            ++scanned;
            const auto lines = splitLines(gov::readUniversal(path));
            for (std::size_t n = 0; n < lines.size(); ++n) {
                std::smatch m;
                if (lines[n].rfind(kNameLine, 0) == 0 && relPosix(root, path) == kNameFile) continue;
                if (std::regex_search(lines[n], m, pattern))
                    errors.push_back("ERROR direct database access '" + m[0].str() + "' in " + relPosix(root, path) + ":" +
                                     std::to_string(n + 1) + " (use the workspace service command contract)");
            }
        }
    }
    for (const auto& path : gov::globExt(root / "src" / "workspace_qt", ".cpp")) {
        std::error_code ec;
        if (!fs::is_regular_file(path, ec)) continue;
        ++scanned;
        const std::string text = gov::readUniversal(path);
        for (std::sregex_iterator it(text.begin(), text.end(), sqlCall), end; it != end; ++it) {
            const auto& m = *it;
            const std::string fn = m[1].str();
            const std::string args = callArgs(text, static_cast<std::size_t>(m.position(0) + m.length(0)),
                                              fn == "runSql" || fn == "runPlain" ? 1 : 0);
            if (std::regex_search(args, splice)) {
                const auto pos = static_cast<std::size_t>(m.position(0));
                const auto line = std::count(text.begin(), text.begin() + static_cast<std::ptrdiff_t>(pos), '\n') + 1;
                errors.push_back("ERROR SQL text built from values in " + relPosix(root, path) + ":" + std::to_string(line) +
                                 " (bind values as parameters)");
            }
        }
    }
    const fs::path commands = root / "src" / "workspace" / "commands.cpp";
    std::error_code ec;
    if (fs::is_regular_file(commands, ec)) {
        const std::string text = gov::readUniversal(commands);
        for (const char* c : kCommands)
            if (text.find(std::string("\"") + c + "\"") == std::string::npos)
                errors.push_back(std::string("ERROR command '") + c +
                                 "' of the MG-322 contract is not implemented in src/workspace/commands.cpp");
    } else {
        errors.push_back("ERROR src/workspace/commands.cpp missing (shared command contract)");
    }
    for (const auto& e : errors) std::cout << e << "\n";
    if (!errors.empty()) return kExitDefects;
    std::cout << "workspace_access_check: OK (" << scanned << " files scanned, " << std::size(kCommands) << " commands)\n";
    return kExitOk;
}

void selfTest(Cases& c, const Context& ctx) { gov::runPlants(c, plants(), ctx.root, &run); }

}  // namespace

MG_REPO_CHECK(workspace_access, "workspace-access", "MG-322/323: only the storage adapter touches the database", run,
              selfTest);

}  // namespace mg::repo_check
