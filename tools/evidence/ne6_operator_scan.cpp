// MG-1151: `mg_evidence ne6-operator-scan --run <run dir> --console <captured console file> --fields <list file>`
// (contracts/ne6-restart.md of MG-1151, FR-007). Scans every regular file under <run dir>/operator/ and the console
// file for a whole field name of the list used as a JSON object key ("Q3": ...) or followed by optional spaces and '='
// or ':' (Q3=0.75, Q3: 0.75). Plain string search, case-sensitive, no regex. Exit codes (MG-1023 table): 0 with
// "ne6-operator-scan: 0 hits in <n> files", 5 with one "<file>:<line>: <field>" line per hit, 2 on a missing option,
// 7 when an input is missing or unreadable.
#include "cli.h"
#include "commands.h"
#include "files.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <sstream>

namespace fs = std::filesystem;

namespace mgevidence {

namespace {

bool nameChar(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
}

// True when `field` occurs in `line` as a whole name that is a JSON key or is followed by '=' or ':'.
bool hit(const std::string& line, const std::string& field) {
    for (std::size_t at = line.find(field); at != std::string::npos; at = line.find(field, at + 1)) {
        if (at > 0 && nameChar(line[at - 1])) continue;
        std::size_t k = at + field.size();
        if (k < line.size() && nameChar(line[k])) continue;
        if (k < line.size() && line[k] == '"') ++k;  // JSON key: "Q3" : ...
        while (k < line.size() && (line[k] == ' ' || line[k] == '\t')) ++k;
        if (k < line.size() && (line[k] == '=' || line[k] == ':')) return true;
    }
    return false;
}

std::optional<std::string> readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return std::nullopt;
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

int scan(const std::vector<std::string>& words, std::string& out, std::string& err) {
    std::string run, console, fieldsFile;
    for (std::size_t i = 0; i < words.size(); ++i) {
        if (i + 1 >= words.size()) {
            err = "error evidence.usage: option " + words[i] + " needs a value\n";
            return kExitUsage;
        }
        if (words[i] == "--run") run = words[++i];
        else if (words[i] == "--console") console = words[++i];
        else if (words[i] == "--fields") fieldsFile = words[++i];
        else {
            err = "error evidence.usage: unknown option " + words[i] + "\n";
            return kExitUsage;
        }
    }
    if (run.empty() || console.empty() || fieldsFile.empty()) {
        err = "error evidence.usage: ne6-operator-scan needs --run, --console and --fields\n";
        return kExitUsage;
    }
    const auto fieldsText = readFile(fieldsFile);
    if (!fieldsText) {
        err = "error evidence.input.unreadable: cannot read the field list " + fieldsFile + "\n";
        return kExitRefused;
    }
    std::vector<std::string> fields;
    {
        std::istringstream ls(*fieldsText);
        std::string f;
        while (std::getline(ls, f)) {
            if (!f.empty() && f.back() == '\r') f.pop_back();
            if (!f.empty()) fields.push_back(f);
        }
    }
    const fs::path operatorDir = fs::path(run) / "operator";
    std::error_code ec;
    if (!fs::is_directory(operatorDir, ec)) {
        err = "error evidence.input.unreadable: no operator folder " + operatorDir.generic_string() + "\n";
        return kExitRefused;
    }
    std::vector<fs::path> files;
    try {
        for (const auto& f : listAll(operatorDir))  // MG-5003
            if (f.regular) files.push_back(f.path);
    } catch (const EvidenceError& e) {
        err = std::string("error evidence.input.unreadable: ") + e.what() + "\n";
        return kExitRefused;
    }
    std::sort(files.begin(), files.end());
    files.push_back(console);
    std::string hits;
    for (const auto& f : files) {
        const auto text = readFile(f);
        if (!text) {
            err = "error evidence.input.unreadable: cannot read " + f.generic_string() + "\n";
            return kExitRefused;
        }
        std::istringstream ls(*text);
        std::string line;
        for (int n = 1; std::getline(ls, line); ++n)
            for (const auto& field : fields)
                if (hit(line, field)) hits += f.generic_string() + ":" + std::to_string(n) + ": " + field + "\n";
    }
    if (!hits.empty()) {
        out = hits;
        return kExitValidation;
    }
    out = "ne6-operator-scan: 0 hits in " + std::to_string(files.size()) + " files\n";
    return kExitOk;
}

}  // namespace

Command ne6OperatorScanCommand() {
    Command c;
    c.name = "ne6-operator-scan";
    c.summary = "scan a NE6' run's operator folder and captured console for Q field names (MG-1151); exit 0 none, 5 hits, "
                "2 usage, 7 unreadable input";
    c.schema = "mg.ne6.operator_scan/1";
    c.usage = "--run DIR --console FILE --fields FILE";
    c.maxPositional = 16;
    c.run = [](const Args&) -> Outcome {
        throw EvidenceError(kExitInternal, "evidence.internal", "ne6-operator-scan is a raw command");
    };
    c.raw = scan;
    return c;
}

}  // namespace mgevidence
