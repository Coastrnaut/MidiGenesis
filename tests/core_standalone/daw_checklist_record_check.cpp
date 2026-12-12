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
struct Stated { std::string daw, date, method, files, checks; };
Stated stated(const std::string& checklist) {
    Stated s;
    const auto all = lines(checklist);
    auto from = std::find(all.begin(), all.end(), "Recorded import of other MidiGenesis files (not of this export):");
    const auto to = std::find(all.begin(), all.end(), "## Song");
    auto take = [](const std::string& l, const std::string& key, std::string& out) {
        if (l.rfind("- " + key + ": ", 0) == 0) out = l.substr(key.size() + 4);
    };
    for (; from < to; ++from) {
        take(*from, "DAW", s.daw);
        take(*from, "Date", s.date);
        take(*from, "How", s.method);
        take(*from, "Files", s.files);
        take(*from, "Checks that agreed", s.checks);
    }
    return s;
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
    const std::string daw = rec["daw"].asString(), version = rec["version"].asString();
    if (s.daw.rfind(daw + " ", 0) != 0) bad.insert("daw");
    if (s.daw.size() < version.size() + 1 || s.daw.substr(s.daw.size() - version.size() - 1) != " " + version) bad.insert("version");
    if (s.date != rec["date"].asString()) bad.insert("date");
    if (s.method != rec["method"].asString()) bad.insert("method");
    const std::string files = std::to_string(rec["files"].asInt()) + ", ";
    if (s.files.rfind(files, 0) != 0) bad.insert("files");
    const std::string ver = "SMF export version " + std::to_string(rec["smf_export_version"].asInt()) + " (this export has version " +
                            std::to_string(exportVersion) + ")";
    if (s.files.find(ver) == std::string::npos) bad.insert("smf_export_version");
    std::string checks;
    for (const auto& c : rec["checks"].asArray()) checks += (checks.empty() ? "" : "; ") + c.asString();
    if (s.checks != checks) bad.insert("checks");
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
    bool row = false;
    for (const auto& l : lines(guide)) {
        if (l.rfind("| " + rec["daw"].asString() + " |", 0) != 0) continue;
        row = l.find(rec["version"].asString() + "/") != std::string::npos && l.find(rec["date"].asString()) != std::string::npos &&
              l.find("(" + std::to_string(rec["files"].asInt()) + " files") != std::string::npos &&
              l.find("SMF export version " + std::to_string(rec["smf_export_version"].asInt())) != std::string::npos;
    }
    CHECK(row);

    // Planted changes of the summary: each is found, and only in the field it touches.
    auto planted = [&](const char* field, const std::function<void(Json&)>& change) {
        Json x = Json::parse(recordText).value();  // a fresh copy: Json values share their content
        change(x);
        return disagreements(x, s, version) == std::set<std::string>{field};
    };
    CHECK(planted("version", [](Json& x) { x["version"] = "7.87"; }));
    CHECK(planted("date", [](Json& x) { x["date"] = "2026-12-02"; }));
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
