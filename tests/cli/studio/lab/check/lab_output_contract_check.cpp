// MG-2137 (CAP-0511 AC-5): a renamed field in a lab output fails the contract of the analysis that reads it.
//   lab_output_contract_check <repository folder> <work folder>
// Makes the arm, label, detection and ranking outputs with the current product (in process, offline, development
// fixtures only) and checks every row of tests/cli/studio/lab/contracts/lab-outputs.tsv against them. Then it renames
// every listed field in turn in a copy and requires the check to refuse that copy and to name the field and the reader.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "studio_core.h"

namespace fs = std::filesystem;
using mg::Json;

namespace {

struct Row {
    std::string output, field, kind, reader;
};
using Outputs = std::map<std::string, Json>;

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::vector<std::string> split(const std::string& text, char at) {
    std::vector<std::string> parts;
    std::istringstream in(text);
    for (std::string part; std::getline(in, part, at);) parts.push_back(part);
    return parts;
}

bool hasKind(const Json& v, const std::string& kind) {
    if (kind == "string") return v.isString();
    if (kind == "integer") return v.isInt();
    if (kind == "number") return v.isNumber();
    if (kind == "boolean") return v.isBool();
    if (kind == "array") return v.isArray();
    return kind == "object" && v.isObject();
}

// What is wrong with the field at `path` below `v`; empty when it is there with the right kind in every list element.
std::string defectAt(const Json& v, const std::vector<std::string>& path, std::size_t step, const std::string& kind) {
    if (step == path.size()) return hasKind(v, kind) ? "" : "is not a " + kind;
    std::string name = path[step];
    const bool eachElement = name.size() > 2 && name.compare(name.size() - 2, 2, "[]") == 0;
    if (eachElement) name.resize(name.size() - 2);
    if (!v.isObject() || !v.contains(name)) return "missing or renamed";
    if (!eachElement) return defectAt(v[name], path, step + 1, kind);
    if (!v[name].isArray() || v[name].size() == 0) return "the list has no element";
    for (const auto& element : v[name].asArray())
        if (const std::string d = defectAt(element, path, step + 1, kind); !d.empty()) return d;
    return "";
}

// The message for a row that does not hold; empty when it holds.
std::string check(const Row& row, const Outputs& outputs, const std::string& readerText) {
    const auto parts = split(row.field, '.');
    std::string last = parts.back();
    std::string what;
    if (readerText.find("\"" + last + "\"") == std::string::npos) what = "the reader does not name it";
    else what = defectAt(outputs.at(row.output), parts, 0, row.kind);
    if (what.empty()) return "";
    return "FAIL " + row.output + " " + row.field + ": " + what + " (read by " + row.reader + ")";
}

// A copy of `v` in which `edit` was applied to every object that holds the last name of `path`.
Json edited(const Json& v, const std::vector<std::string>& path, std::size_t step,
            const std::function<void(mg::JsonObject&, const std::string&)>& edit) {
    mg::JsonObject copy = v.asObject();
    std::string name = path[step];
    if (step + 1 == path.size()) {
        edit(copy, name);
        return Json(copy);
    }
    if (name.size() > 2 && name.compare(name.size() - 2, 2, "[]") == 0) {
        name.resize(name.size() - 2);
        mg::JsonArray list;
        for (const auto& element : copy[name].asArray()) list.push_back(edited(element, path, step + 1, edit));
        copy[name] = Json(list);
    } else {
        copy[name] = edited(copy[name], path, step + 1, edit);
    }
    return Json(copy);
}

int g_failures = 0;
void fail(const std::string& message) {
    ++g_failures;
    std::printf("%s\n", message.c_str());
}

// Runs one lab command in process and returns its `result`; null after a failure, which is reported.
Json lab(std::vector<std::string> args) {
    mg::studio::Host host;
    host.program = "lab_output_contract_check";
    const std::string name = args[1];
    args.push_back("--json");
    std::ostringstream out, err;
    std::istringstream in;
    const int code = mg::studio::run(args, host, out, err, in, mg::studio::builtinRegistry());
    const auto envelope = Json::parse(out.str());
    if (code != 0 || !envelope.ok()) {
        fail("FAIL lab " + name + ": exit " + std::to_string(code) + "\n" + out.str().substr(0, 500) + err.str().substr(0, 500));
        return Json();
    }
    return envelope.value()["result"];
}

std::vector<Row> readRows(const fs::path& file) {
    std::vector<Row> rows;
    std::set<std::string> seen;
    for (std::string line : split(readFile(file), '\n')) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        const auto c = split(line, '\t');
        const std::set<std::string> outputs{"arm", "labels", "detect", "rank"};
        const std::set<std::string> kinds{"string", "integer", "number", "boolean", "array", "object"};
        if (c.size() != 4 || c[1].empty() || c[1].back() == '.' || !outputs.count(c[0]) || !kinds.count(c[2]) ||
            !seen.insert(c[0] + " " + c[1] + " " + c[3]).second) {
            fail("FAIL malformed or repeated row: " + line);
            continue;
        }
        rows.push_back({c[0], c[1], c[2], c[3]});
    }
    if (rows.empty()) fail("FAIL no contract row in " + file.generic_string());
    return rows;
}

int run(const fs::path& repo, const fs::path& work) {
    const auto rows = readRows(repo / "tests/cli/studio/lab/contracts/lab-outputs.tsv");
    std::error_code ec;
    fs::create_directories(work, ec);
    const std::string song = (repo / "tests/fixtures/mgl/genres/pop.mgl").string();
    const std::string planted = (work / "planted.mgproj").string(), labels = (work / "labels.json").string();
    fs::remove(planted, ec);
    fs::remove(labels, ec);

    Outputs outputs;
    outputs["arm"] = lab({"studio", "lab", "arm", "--arm", "P-text", "--prompt", "A calm piano piece in D minor at 80 bpm", "--seed", "7"});
    lab({"studio", "lab", "plant", "--song", song, "--transform", "transpose", "--level", "1", "--seed", "1", "--labels-out", labels,
         "--out", planted});
    const auto labelDoc = Json::parse(readFile(labels));
    if (labelDoc.ok()) outputs["labels"] = labelDoc.value();
    else fail("FAIL lab plant: the label file is not JSON");
    outputs["detect"] = lab({"studio", "lab", "detect", "--song", planted, "--detector", "motif", "--labels", labels});
    outputs["rank"] = lab({"studio", "lab", "rank", "--plan", song, "--seeds", "1,2", "--ranker", "composite"});

    std::map<std::string, std::string> readers;
    for (const auto& row : rows) {
        if (!readers.count(row.reader)) readers[row.reader] = readFile(repo / row.reader);
        if (const std::string d = check(row, outputs, readers[row.reader]); !d.empty()) fail(d);
    }
    if (g_failures > 0) return 1;

    // The check must refuse every planted rename and every other kind of value, and must accept an added field.
    int refused = 0;
    for (const auto& row : rows) {
        const auto parts = split(row.field, '.');
        const auto plant = [&](const std::function<void(mg::JsonObject&, const std::string&)>& edit) {
            Outputs changed = outputs;
            changed[row.output] = edited(outputs[row.output], parts, 0, edit);
            return check(row, changed, readers[row.reader]);
        };
        const std::string renamed = plant([](mg::JsonObject& o, const std::string& name) {
            o[name + "_renamed"] = o[name];
            o.erase(name);
        });
        if (renamed.find(row.field + ": missing or renamed") != std::string::npos && renamed.find(row.reader) != std::string::npos)
            ++refused;
        else fail("FAIL the renamed field passes the contract test: " + row.output + " " + row.field + " (read by " + row.reader + ")");
        const std::string other = plant([](mg::JsonObject& o, const std::string& name) { o[name] = Json(); });
        if (other.find("is not a " + row.kind) == std::string::npos) fail("FAIL another kind of value passes: " + row.field);
        const std::string added = plant([](mg::JsonObject& o, const std::string&) { o["added_field"] = Json(1); });
        if (!added.empty()) fail("FAIL an added field is refused: " + added);
    }
    Row unread = rows.front();
    unread.field = "field_no_reader_names";
    if (check(unread, outputs, readers[unread.reader]).find("the reader does not name it") == std::string::npos)
        fail("FAIL a row that its reader does not name passes");
    if (g_failures > 0) return 1;
    std::printf("lab_output_contract_check: OK, %d fields, %d renames refused\n", static_cast<int>(rows.size()), refused);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(lab_output_contract_check, int argc, char** argv) {
    if (argc != 3) {
        std::printf("usage: lab_output_contract_check <repository folder> <work folder>\n");
        return 2;
    }
    return run(argv[1], argv[2]);
}
