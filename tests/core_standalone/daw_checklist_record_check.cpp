// MG-1391: the DAW import checklist says what the recorded REAPER import showed, and nothing more (CTest
// governance.daw_checklist_record). The facts are read back from the text of a real checklist and compared, field by
// field, with the committed record summary and with the row of the compatibility guide the summary was taken from.
// Planted changes of the summary must be found in the field they touch. Qt-free; no DAW is involved.
//
//   daw_checklist_record_check RECORD.json COMPATIBILITY_GUIDE.md
#include "mg_temp_dir.h"
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/export/production_midi.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
namespace fs = std::filesystem;

namespace {
std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

std::vector<std::string> lines(const std::string& text) {
    std::vector<std::string> out;
    std::istringstream in(text);
    for (std::string l; std::getline(in, l);) {
        if (!l.empty() && l.back() == '\r') l.pop_back();
        out.push_back(l);
    }
    return out;
}

// The paragraph's statements as name -> text, read from the checklist.
struct Stated { std::string daw, date, method, files, checks; int items = 0; };  // items: list lines in the paragraph
Stated stated(const std::string& checklist) {
    Stated s;
    const auto all = lines(checklist);
    auto from = std::find(all.begin(), all.end(), "Recorded import of other MidiGenesis files (not of this export):");
    const auto to = std::find(all.begin(), all.end(), "## Song");
    auto take = [](const std::string& l, const std::string& key, std::string& out) {
        if (l.rfind("- " + key + ": ", 0) == 0) out = l.substr(key.size() + 4);
    };
    for (; from < to; ++from) {
        if (from->rfind("- ", 0) == 0) ++s.items;
        take(*from, "DAW", s.daw);
        take(*from, "Date", s.date);
        take(*from, "How", s.method);
        take(*from, "Files", s.files);
        take(*from, "Checks that agreed", s.checks);
    }
    return s;
}

// One line that holds two fields: first + between + second + after. The whole line has to agree; a difference is named
// by the field whose side of the line is wrong, or by both when that cannot be told.
void compareTwo(const std::string& whole, const std::string& first, const std::string& between, const std::string& second, const std::string& after,
                const char* firstName, const char* secondName, std::set<std::string>& bad) {
    if (whole == first + between + second + after) return;
    const std::string head = first + between, tail = between + second + after;
    const bool headAgrees = whole.rfind(head, 0) == 0;
    const bool tailAgrees = whole.size() >= tail.size() && whole.compare(whole.size() - tail.size(), tail.size(), tail) == 0;
    if (!headAgrees || tailAgrees) bad.insert(firstName);
    if (!tailAgrees || headAgrees) bad.insert(secondName);
}

// Names of the record fields that disagree with the checklist. A field that is missing or unknown disagrees.
std::set<std::string> disagreements(const Json& rec, const Stated& s, int exportVersion) {
    static const std::vector<std::string> kFields = {"schema", "daw", "version", "date", "method", "files", "smf_export_version", "checks", "source"};
    std::set<std::string> bad;
    if (!rec.isObject()) return {"schema"};
    for (const auto& f : kFields)
        if (!rec.contains(f)) bad.insert(f);
    for (const auto& [k, v] : rec.asObject())
        if (std::find(kFields.begin(), kFields.end(), k) == kFields.end()) bad.insert(k);
    if (!bad.empty()) return bad;
    if (rec["schema"].asString() != "mg.daw_import_record/1") bad.insert("schema");
    compareTwo(s.daw, rec["daw"].asString(), " ", rec["version"].asString(), "", "daw", "version", bad);
    if (s.date != rec["date"].asString()) bad.insert("date");
    if (s.method != rec["method"].asString()) bad.insert("method");
    compareTwo(s.files, std::to_string(rec["files"].asInt()), ", SMF export version ", std::to_string(rec["smf_export_version"].asInt()),
               " (this export has version " + std::to_string(exportVersion) + ")", "files", "smf_export_version", bad);
    std::string checks;
    for (const auto& c : rec["checks"].asArray()) checks += (checks.empty() ? "" : "; ") + c.asString();
    if (s.checks != checks) bad.insert("checks");
    return bad;
}

// The cells of a table row, without the spaces around them.
std::vector<std::string> cells(const std::string& row) {
    std::vector<std::string> out;
    std::istringstream in(row);
    for (std::string cell; std::getline(in, cell, '|');) {
        const auto from = cell.find_first_not_of(' ');
        out.push_back(from == std::string::npos ? std::string() : cell.substr(from, cell.find_last_not_of(' ') - from + 1));
    }
    return out;
}

// Names of the record fields that disagree with the guide's row of this DAW. The row has to exist exactly once. The method
// and the checks are worded differently there, so they are compared with the checklist only.
std::set<std::string> guideDisagreements(const Json& rec, const std::string& guide) {
    std::vector<std::vector<std::string>> rows;
    for (const auto& l : lines(guide))
        if (auto row = cells(l); row.size() == 5 && row[1] == rec["daw"].asString()) rows.push_back(row);
    if (rows.size() != 1) return {"daw"};
    const auto& row = rows.front();  // nothing before the first bar | DAW | version and platform | import seen | result
    std::set<std::string> bad;
    if (row[2].rfind("yes: " + rec["version"].asString() + "/", 0) != 0) bad.insert("version");
    if (row[3].rfind("yes, " + rec["date"].asString() + ", ", 0) != 0) bad.insert("date");
    if (row[3].find("(" + std::to_string(rec["files"].asInt()) + " files, ") == std::string::npos) bad.insert("files");
    if (row[4].rfind("observed: with SMF export version " + std::to_string(rec["smf_export_version"].asInt()) + ", ", 0) != 0) bad.insert("smf_export_version");
    return bad;
}
}  // namespace

MG_TEST_MAIN_ARGS(daw_checklist_record_check, int argc, char** argv) {
    CHECK(argc == 3);
    const std::string recordText = readAll(pathFromUtf8(argv[1]));
    auto parsed = Json::parse(recordText);
    CHECK(parsed.ok());
    const Json rec = parsed.value();

    // A real export, so the text is the one a person gets.
    const mgtest::ScopedTempDir temp("mg-daw-checklist-");
    CHECK(temp.ok());
    Composition c;
    c.title = "Record text";
    Track t;
    t.id = c.allocateId();
    t.name = "Piano";
    t.notes.push_back({c.allocateId(), 0, 480, 60, 90});
    c.tracks.push_back(t);
    auto r = exporter::exportProductionMidi(c, pathToUtf8(temp.path()), {});
    CHECK(r.ok());
    const std::string text = readAll(pathFromUtf8(r.value().directory) / "daw_import_checklist.md");
    const int version = static_cast<int>(r.value().metadata["smf_export_version"].asInt());
    const Stated s = stated(text);
    const auto differences = disagreements(rec, s, version);
    for (const auto& f : differences) std::fprintf(stderr, "the checklist and the record summary disagree on '%s'\n", f.c_str());
    CHECK(differences.empty());
    CHECK(s.items == 5);  // no second line of a kind and no statement that the summary does not hold

    // Nothing is claimed for this export: every box is empty and both results stay pending.
    int boxes = 0;
    for (const auto& l : lines(text)) {
        if (l.rfind("- [", 0) != 0) continue;
        ++boxes;
        CHECK(l.rfind("- [ ] ", 0) == 0);
    }
    CHECK(boxes > 0);
    CHECK(text.find("**pending human validation**") != std::string::npos);
    CHECK(text.find("- Result (passed / failed): pending") != std::string::npos);
    CHECK(text.find("Nothing is recorded for any other DAW. Every box below is still pending for this export.") != std::string::npos);
    // Other programs may be named in instructions, never in the record paragraph.
    const auto a = text.find("Recorded import of other"), b = text.find("## Song");
    CHECK(a != std::string::npos && b != std::string::npos && a < b);
    const std::string para = text.substr(a, b - a);
    for (const char* other : {"Ableton", "Cubase", "Logic", "FL Studio", "Bitwig", "Studio One", "Reason", "Pro Tools"})
        CHECK(para.find(other) == std::string::npos);

    // The summary says what the committed guide says: the REAPER row holds version, date and number of files.
    const std::string guide = readAll(pathFromUtf8(argv[2]));
    CHECK(rec["source"].asString() == "docs/lab/reference/guides/daw-compatibility.md");
    const auto guideDifferences = guideDisagreements(rec, guide);
    for (const auto& f : guideDifferences) std::fprintf(stderr, "the compatibility guide and the record summary disagree on '%s'\n", f.c_str());
    CHECK(guideDifferences.empty());

    // Planted changes of the summary: each is found, and only in the field it touches.
    auto planted = [&](const char* field, const std::function<void(Json&)>& change) {
        Json x = Json::parse(recordText).value();  // a fresh copy: Json values share their content
        change(x);
        return disagreements(x, s, version) == std::set<std::string>{field};
    };
    using Change = std::function<void(Json&)>;
    // These fields stand in the checklist and in the guide. Parts of the right value are wrong too.
    const std::vector<std::pair<const char*, Change>> both = {
        {"daw", [](Json& x) { x["daw"] = "REAPE"; }},
        {"daw", [](Json& x) { x["daw"] = "REAPER 7.86"; }},
        {"version", [](Json& x) { x["version"] = "7.87"; }},
        {"version", [](Json& x) { x["version"] = "7.8"; }},
        {"version", [](Json& x) { x["version"] = "86"; }},
        {"date", [](Json& x) { x["date"] = "2026-12-02"; }},
        {"date", [](Json& x) { x["date"] = "2026-12"; }},
        {"files", [](Json& x) { x["files"] = 4; }},
        {"files", [](Json& x) { x["files"] = 1; }},
        {"smf_export_version", [](Json& x) { x["smf_export_version"] = 3; }},
        {"smf_export_version", [](Json& x) { x["smf_export_version"] = 21; }},
    };
    for (const auto& [field, change] : both) {
        CHECK(planted(field, change));
        Json x = Json::parse(recordText).value();
        change(x);
        CHECK(guideDisagreements(x, guide) == std::set<std::string>{field});
    }
    CHECK(planted("schema", [](Json& x) { x["schema"] = "mg.daw_import_record/2"; }));
    CHECK(planted("method", [](Json& x) { x["method"] = "automated script import"; }));
    CHECK(planted("person", [](Json& x) { x["person"] = "somebody"; }));
    // A line with more text than the two fields, between them or behind them, does not pass.
    for (const char* line : {"REAPER beta 7.86", "REAPER 7.86 and others", "Other REAPER 7.86", "REAPER"}) {
        Stated other = s;
        other.daw = line;
        CHECK(!disagreements(rec, other, version).empty());
    }
    for (const std::string& line : {"about " + s.files, s.files + ", all good", s.files.substr(0, s.files.find(" ("))}) {
        Stated other = s;
        other.files = line;
        CHECK(!disagreements(rec, other, version).empty());
    }
    CHECK(planted("checks", [](Json& x) { x["checks"].push(Json("articulations")); }));
    CHECK(planted("checks", [](Json& x) {
        Json shorter = Json::array();
        const auto& all = x["checks"].asArray();
        for (std::size_t i = 0; i + 1 < all.size(); ++i) shorter.push(all[i]);
        x["checks"] = shorter;
    }));
    std::printf("daw_checklist_record_check: OK (%d empty boxes)\n", boxes);
    return 0;
}
