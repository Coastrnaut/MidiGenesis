// MG-648 (R6-027) cli.r6_export_report, converted to C++ by MG-969 (Round 7 HA; was r6_export_report_check.py).
// `midigenesis export` writes the export report sidecar and it equals the golden report.
// Exports the planted fixture (tempo change after the last measure, a rounded tempo, a key change after the last
// measure, a dorian key change, a chord with different lengths, a duplicate pitch and a same-pitch overlap) twice with
// `--no-audio` through the real CLI (a process only) and checks: exit 0; export_report.json equals GOLDEN exactly
// (missing and extra items are named); the two reports are byte-identical; manifest.json lists the report sha256
// (test-only sha256 of tests/harness); musicxmlStructure.checked is true with no issues; the
// `export_report: <path> items=<n>` line and one `export_drop: <kind>=<count>` line per kind (sorted) match the report;
// and, as a self-check of the comparison, removing any one golden item (in memory, on this program's own reading of
// GOLDEN) makes the comparison fail and name the item. `--write-golden` writes GOLDEN from the export (an explicit,
// reviewed developer change; CTest never passes it). Items are keyed by a sorted-key JSON text in the old helper's
// spelling (", " and ": " separators, non-ASCII escaped). Prints "r6_export_report_check: OK items=N" on success;
// exits 1 with "FAIL ..." lines otherwise.
// Usage: mg_core_tests r6_export_report_check CLI_EXE FIXTURE GOLDEN OUT_DIR [--write-golden]
// Assertion map: specs/969-mg-969-convert-cli-checks/evidence/r6_export_report_check.assertion-map.md
#include "files.h"
#include "json_canon.h"
#include "mg_test_main.h"
#include "subprocess.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

using mgh::JsonValue;

int g_fails = 0;

void check(bool cond, const std::string& id, const std::string& what) {
    if (!cond) {
        ++g_fails;
        std::printf("FAIL %s\n", what.c_str());
        std::fflush(stdout);
        (void)id;
    }
}

fs::path u8path(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }

std::string trim(const std::string& s) {
    const auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) {
        return std::string();
    }
    const auto e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

void appendEscaped(std::string& out, const std::string& s) {
    static const char* hex = "0123456789abcdef";
    auto u4 = [&](unsigned cp) {
        out += "\\u";
        for (int sh = 12; sh >= 0; sh -= 4) {
            out.push_back(hex[(cp >> sh) & 0xF]);
        }
    };
    out.push_back('"');
    for (std::size_t i = 0; i < s.size(); ++i) {
        const unsigned c = static_cast<unsigned char>(s[i]);
        if (c == '"' || c == '\\') {
            out.push_back('\\');
            out.push_back(static_cast<char>(c));
        } else if (c == '\n') {
            out += "\\n";
        } else if (c == '\r') {
            out += "\\r";
        } else if (c == '\t') {
            out += "\\t";
        } else if (c == '\b') {
            out += "\\b";
        } else if (c == '\f') {
            out += "\\f";
        } else if (c < 0x20) {
            u4(c);
        } else if (c < 0x80) {
            out.push_back(static_cast<char>(c));
        } else {
            unsigned cp = 0;
            int more = 0;
            if ((c & 0xE0) == 0xC0) {
                cp = c & 0x1F;
                more = 1;
            } else if ((c & 0xF0) == 0xE0) {
                cp = c & 0x0F;
                more = 2;
            } else {
                cp = c & 0x07;
                more = 3;
            }
            for (int k = 0; k < more && i + 1 < s.size(); ++k) {
                cp = (cp << 6) | (static_cast<unsigned char>(s[++i]) & 0x3F);
            }
            if (cp >= 0x10000) {
                cp -= 0x10000;
                u4(0xD800 + (cp >> 10));
                u4(0xDC00 + (cp & 0x3FF));
            } else {
                u4(cp);
            }
        }
    }
    out.push_back('"');
}

// json.dumps(v, sort_keys=True) spelling of the old helper (numbers keep their source text).
std::string pyDumps(const JsonValue& v) {
    std::string out;
    switch (v.kind) {
        case JsonValue::Kind::Null:
            return "null";
        case JsonValue::Kind::Bool:
            return v.boolean ? "true" : "false";
        case JsonValue::Kind::Number:
            return v.text;
        case JsonValue::Kind::String:
            appendEscaped(out, v.text);
            return out;
        case JsonValue::Kind::Array:
            out = "[";
            for (std::size_t i = 0; i < v.items.size(); ++i) {
                out += (i ? ", " : "") + pyDumps(v.items[i]);
            }
            return out + "]";
        case JsonValue::Kind::Object: {
            out = "{";
            bool first = true;
            for (const auto& [k, m] : v.members) {
                if (!first) {
                    out += ", ";
                }
                first = false;
                appendEscaped(out, k);
                out += ": " + pyDumps(m);
            }
            return out + "}";
        }
    }
    return out;
}

const std::vector<JsonValue>& itemsOf(const JsonValue& doc) {
    static const std::vector<JsonValue> none;
    const JsonValue* it = doc.find("items");
    return it && it->kind == JsonValue::Kind::Array ? it->items : none;
}

std::string shown(const JsonValue* v) { return v ? pyDumps(*v) : "None"; }

// The differences between a report and the golden report (empty when equal).
std::vector<std::string> compare(const JsonValue& report, const std::vector<JsonValue>& reportItems,
                                 const JsonValue& golden) {
    std::vector<std::string> diffs, got, want;
    for (const auto& i : reportItems) {
        got.push_back(pyDumps(i));
    }
    for (const auto& i : itemsOf(golden)) {
        want.push_back(pyDumps(i));
    }
    for (const auto& w : want) {
        if (std::find(got.begin(), got.end(), w) == got.end()) {
            diffs.push_back("missing item " + w);
        }
    }
    for (const auto& g : got) {
        if (std::find(want.begin(), want.end(), g) == want.end()) {
            diffs.push_back("extra item " + g);
        }
    }
    if (diffs.empty() && got != want) {
        diffs.push_back("item order differs");
    }
    std::set<std::string> keys;
    for (const auto& [k, v] : report.members) {
        keys.insert(k);
    }
    for (const auto& [k, v] : golden.members) {
        keys.insert(k);
    }
    for (const auto& k : keys) {
        if (k == "items") {
            continue;
        }
        const JsonValue* a = report.find(k);
        const JsonValue* b = golden.find(k);
        const bool same = (a && b) ? !mgh::firstDifference(*a, *b).has_value() : (a == nullptr && b == nullptr);
        if (!same) {
            diffs.push_back("field " + k + " differs: " + shown(a) + " != " + shown(b));
        }
    }
    return diffs;
}

struct Export {
    std::string out;
    fs::path bundle;
};

Export exportOnce(const std::string& exe, const std::string& fixture, const std::string& outDir,
                  const std::string& name) {
    mgh::RunSpec spec;
    spec.program = exe;
    spec.args = {"export", fixture, "--dir", outDir, "--name", name, "--no-audio"};
    spec.timeoutSeconds = 300;
    const auto r = mgh::run(spec);
    check(r.exitCode == 0, "EXR-001",
          "export " + name + " exit " + std::to_string(r.exitCode) + ": " + trim(r.err));
    return {r.out, u8path(outDir) / name};
}

long long intOf(const JsonValue* v, long long fallback) {
    if (!v || v->kind != JsonValue::Kind::Number) {
        return fallback;
    }
    try {
        return std::stoll(v->text);
    } catch (...) {
        return fallback;
    }
}

std::string pyStrList(const std::vector<std::string>& v) {
    std::string s = "[";
    for (std::size_t k = 0; k < v.size(); ++k) {
        s += (k ? ", '" : "'") + v[k] + "'";
    }
    return s + "]";
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_export_report_check, int argc, char** argv) {
    std::vector<std::string> args;
    bool write = false;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--write-golden") {
            write = true;
        }
        if (a.rfind("--", 0) != 0) {
            args.push_back(a);
        }
    }
    if (args.size() != 4) {
        std::printf("Usage: r6_export_report_check CLI_EXE FIXTURE GOLDEN OUT_DIR [--write-golden]\n");
        return 2;
    }
    const std::string exe = args[0], fixture = args[1], goldenPath = args[2], outDir = args[3];
    std::error_code ec;
    fs::remove_all(u8path(outDir), ec);
    fs::create_directories(u8path(outDir), ec);
    const Export e1 = exportOnce(exe, fixture, outDir, "planted");
    const Export e2 = exportOnce(exe, fixture, outDir, "planted_again");
    if (g_fails != 0) {
        return 1;
    }
    std::string raw1, raw2;
    JsonValue report, golden, manifest;
    try {
        raw1 = mgh::readBytes(e1.bundle / "export_report.json");
        raw2 = mgh::readBytes(e2.bundle / "export_report.json");
    } catch (const std::exception& ex) {
        check(false, "EXR-002", std::string("export report unreadable: ") + ex.what());
        return 1;
    }
    check(raw1 == raw2, "EXR-003", "repeat export gives a byte-identical report");
    try {
        report = mgh::parseJson(raw1);
    } catch (const std::exception& ex) {
        check(false, "EXR-004", std::string("export report is not JSON: ") + ex.what());
        return 1;
    }
    if (write) {
        mgh::writeBytes(u8path(goldenPath), raw1);
        std::printf("wrote golden %s\n", goldenPath.c_str());
    }
    try {
        golden = mgh::parseJson(mgh::readBytes(u8path(goldenPath)));
    } catch (const std::exception& ex) {
        check(false, "EXR-005", std::string("golden report unreadable: ") + ex.what());
        return 1;
    }
    for (const auto& d : compare(report, itemsOf(report), golden)) {
        check(false, "EXR-006", "golden: " + d);
    }
    // manifest hash and structure check
    try {
        manifest = mgh::parseJson(mgh::readBytes(e1.bundle / "manifest.json"));
    } catch (const std::exception& ex) {
        check(false, "EXR-007", std::string("manifest unreadable: ") + ex.what());
        return 1;
    }
    {
        const JsonValue* files = manifest.find("files");
        const JsonValue* h = files ? files->find("export_report.json") : nullptr;
        check(h && h->kind == JsonValue::Kind::String && h->text == mgh::sha256Hex(raw1), "EXR-008",
              "manifest lists the report sha256");
    }
    {
        const JsonValue* st = report.find("musicxmlStructure");
        const JsonValue* checked = st ? st->find("checked") : nullptr;
        const JsonValue* issues = st ? st->find("issues") : nullptr;
        check(checked && checked->kind == JsonValue::Kind::Bool && checked->boolean && issues &&
                  issues->kind == JsonValue::Kind::Array && issues->items.empty(),
              "EXR-009", "structure check ran on the bundle score with no issues");
    }
    // planted kinds present
    const JsonValue* counts = report.find("counts");
    for (const char* kind : {"tempo_change", "key_change", "chord_duration", "duplicate_pitch", "same_pitch_overlap"}) {
        check(intOf(counts ? counts->find(kind) : nullptr, 0) >= 1, "EXR-010",
              std::string("planted kind ") + kind + " listed");
    }
    const JsonValue* totalV = report.find("total");
    const long long total = intOf(totalV, -1);
    long long sum = 0;
    if (counts) {
        for (const auto& [k, v] : counts->members) {
            sum += intOf(&v, 0);
        }
    }
    const auto nItems = static_cast<long long>(itemsOf(report).size());
    check(totalV && total == nItems && nItems == sum, "EXR-011", "total equals items and counts");
    // CLI lines (US2 AS1)
    std::vector<std::string> lines;
    {
        std::size_t start = 0;
        const std::string& o = e1.out;
        while (start < o.size()) {
            std::size_t nl = o.find('\n', start);
            if (nl == std::string::npos) {
                nl = o.size();
            }
            std::string line = o.substr(start, nl - start);
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            lines.push_back(line);
            start = nl + 1;
        }
    }
    std::vector<std::string> repLines, dropLines;
    bool rewritten = false;
    for (const auto& l : lines) {
        if (l.rfind("export_report: ", 0) == 0) {
            repLines.push_back(l);
        }
        if (l.rfind("export_drop: ", 0) == 0) {
            dropLines.push_back(l.substr(13));
        }
        rewritten = rewritten || l.rfind("midi_rewritten: ", 0) == 0;
    }
    check(repLines.size() == 1, "EXR-012", "one export_report line");
    if (!repLines.empty()) {
        const std::string suffix = "export_report.json items=" + std::to_string(total);
        const std::string& l0 = repLines[0];
        check(l0.size() >= suffix.size() && l0.compare(l0.size() - suffix.size(), suffix.size(), suffix) == 0,
              "EXR-013", "export_report line: " + l0);
    }
    std::vector<std::string> wantLines;
    if (counts) {
        for (const auto& [k, v] : counts->members) {
            wantLines.push_back(k + "=" + std::to_string(intOf(&v, 0)));
        }
    }
    check(dropLines == wantLines, "EXR-014",
          "export_drop lines " + pyStrList(dropLines) + " == " + pyStrList(wantLines));
    check(rewritten, "EXR-015", "existing midi_rewritten lines kept");
    // self-check: a removed planted item must be detected and named (AS7)
    const auto& goldenItems = itemsOf(golden);
    for (std::size_t i = 0; i < goldenItems.size(); ++i) {
        const JsonValue& it = goldenItems[i];
        const std::string key = pyDumps(it);
        std::vector<JsonValue> cut;
        for (const auto& x : itemsOf(report)) {
            if (pyDumps(x) != key) {
                cut.push_back(x);
            }
        }
        const JsonValue* kindV = it.find("kind");
        const std::string kind = kindV ? kindV->text : std::string();
        bool detected = false;
        for (const auto& d : compare(report, cut, golden)) {
            detected = detected || (d.rfind("missing item", 0) == 0 && d.find(kind) != std::string::npos);
        }
        check(detected, "EXR-016",
              "self-check: removing golden item " + std::to_string(i) + " (" + kind + ") is detected");
    }
    if (g_fails != 0) {
        std::printf("r6_export_report_check: %d failure(s)\n", g_fails);
        return 1;
    }
    std::printf("r6_export_report_check: OK items=%lld\n", total);
    return 0;
}
