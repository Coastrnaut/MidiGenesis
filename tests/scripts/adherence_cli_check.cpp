// CLI check of `midigenesis adherence` (research mismatch item 11a: MG-084 / MG-271 product route) cli.adherence,
// converted to C++ by MG-969 (Round 7 HA; was adherence_cli_check.py).
// Generates a song offline through the real CLI (a process only), then checks it against JSON and MGL briefs: a
// matching brief has no hard violation, a mismatching one does (tempo, key, excluded role with its region), refusals
// use the documented exit codes (2 usage, 3 I/O, 4 parse, 5 validation) and the file is never changed (test-only
// sha256 of tests/harness). The first failed step prints `adherence_cli_check: FAIL <message>` and exits 1, as the old
// check did; brief files are written with the old check's bytes (text files with the platform line ending).
// Prints `adherence_cli_check: OK` on success.
// Usage: mg_core_tests adherence_cli_check MIDIGENESIS_EXE WORK_DIR
// Assertion map: specs/969-mg-969-convert-cli-checks/evidence/adherence_cli_check.assertion-map.md
#include "files.h"
#include "json_canon.h"
#include "mg_test_main.h"
#include "subprocess.h"

#include <cstdio>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

namespace {

using mgh::JsonValue;

struct Failed {
    std::string message;
};

[[noreturn]] void fail(const std::string& id, const std::string& msg) {
    (void)id;
    throw Failed{msg};
}

struct Out {
    int code = -1;
    std::string out;
    std::string err;
};

Out run(const std::string& exe, std::vector<std::string> args) {
    mgh::RunSpec spec;
    spec.program = exe;
    spec.args = std::move(args);
    spec.timeoutSeconds = 240;
    const auto r = mgh::run(spec);
    return {r.exitCode, r.out, r.err};
}

std::string text(const fs::path& p) {
    const std::u8string u = p.u8string();
    return std::string(u.begin(), u.end());
}

fs::path u8path(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }

// Text written as Python's write_text did: LF becomes the platform line ending.
void writeText(const fs::path& p, const std::string& s) {
#ifdef _WIN32
    std::string t;
    for (const char c : s) {
        if (c == '\n') {
            t += "\r\n";
        } else {
            t.push_back(c);
        }
    }
    mgh::writeBytes(p, t);
#else
    mgh::writeBytes(p, s);
#endif
}

std::string strip(const std::string& s) {
    const auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) {
        return std::string();
    }
    const auto e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

// A parsed document; a missing member or non-JSON output ends the run as the old check's exception did.
JsonValue parse(const std::string& out, const std::string& id, const std::string& step) {
    try {
        return mgh::parseJson(out);
    } catch (const mgh::JsonError& e) {
        fail(id, step + " output is not JSON: " + e.what());
    }
}

const JsonValue& member(const JsonValue& v, const std::string& key, const std::string& id) {
    const JsonValue* m = v.find(key);
    if (!m) {
        fail(id, "missing field " + key);
    }
    return *m;
}

bool truthy(const JsonValue& v) {
    switch (v.kind) {
        case JsonValue::Kind::Null:
            return false;
        case JsonValue::Kind::Bool:
            return v.boolean;
        case JsonValue::Kind::Number:
            try {
                return std::stod(v.text) != 0.0;
            } catch (...) {
                return true;
            }
        case JsonValue::Kind::String:
            return !v.text.empty();
        case JsonValue::Kind::Array:
            return !v.items.empty();
        case JsonValue::Kind::Object:
            return !v.members.empty();
    }
    return false;
}

// A number field; any other kind ends the run (the old check's comparison raised on it).
double number(const JsonValue& v, const std::string& id) {
    if (v.kind == JsonValue::Kind::Bool) {
        return v.boolean ? 1.0 : 0.0;
    }
    if (v.kind != JsonValue::Kind::Number) {
        fail(id, "a number field holds " + mgh::canonical(v));
    }
    try {
        return std::stod(v.text);
    } catch (...) {
        fail(id, "a number field holds " + v.text);
    }
}

const JsonValue& item(const JsonValue& part, const std::string& constraint, const std::string& structId) {
    const JsonValue& items = member(part, "items", structId);
    for (const auto& i : items.items) {
        const JsonValue* c = i.find("constraint");
        if (c && c->text == constraint) {
            return i;
        }
    }
    fail("ADH-001", "no item " + constraint);
}

// Python repr of a tuple of strings.
std::string pyTuple(const std::vector<std::string>& v) {
    std::string s = "(";
    for (std::size_t k = 0; k < v.size(); ++k) {
        std::string e;
        for (const char c : v[k]) {
            if (c == '\\' || c == '\'') {
                e.push_back('\\');
            }
            e.push_back(c);
        }
        s += (k ? ", '" : "'") + e + "'";
    }
    if (v.size() == 1) {
        s += ",";
    }
    return s + ")";
}

int body(const std::string& exe, const fs::path& work) {
    constexpr const char* kStructure = "ADH-022";  // a document missing a field the old check indexed
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    const fs::path mid = (work / "song.mid").make_preferred();
    const fs::path proj = (work / "song.mgproj").make_preferred();
    auto r = run(exe, {"generate", "--preset", "progressive_trance", "--tempo", "128", "--key", "D:minor", "--seed", "7",
                       "--out", text(mid), "--project", text(proj)});
    if (r.code != 0) {
        fail("ADH-002", "generate rc=" + std::to_string(r.code) + " " + r.err);
    }
    std::string digest;
    try {
        digest = mgh::sha256File(proj);
    } catch (const std::exception& e) {
        fail("ADH-023", std::string("generated project unreadable: ") + e.what());
    }

    const fs::path good = (work / "good.json").make_preferred();
    writeText(good, "{\"schema\": \"midigenesis.brief/1\", \"tempo\": 128, \"key\": \"D minor\", \"meter\": \"4/4\", "
                    "\"required_roles\": [\"drums\", \"bass\"]}");
    r = run(exe, {"adherence", text(proj), "--brief", text(good)});
    if (r.code != 0) {
        fail("ADH-003", "good brief rc=" + std::to_string(r.code) + " " + r.err);
    }
    JsonValue doc = parse(r.out, "ADH-019", "good brief");
    {
        const JsonValue& schema = member(doc, "schema", kStructure);
        const JsonValue& source = member(doc, "source", kStructure);
        if (schema.text != "midigenesis.adherence/1" || source.text != "json") {
            fail("ADH-004", "schema/source " + r.out.substr(0, 200));
        }
    }
    if (truthy(member(member(doc, "prompt", kStructure), "hard_violations", kStructure)) ||
        number(member(member(doc, "structure", kStructure), "hard_violations", kStructure), kStructure) != 0.0) {
        fail("ADH-005", "matching brief reported a hard violation");
    }
    if (!truthy(member(item(member(doc, "prompt", kStructure), "tempo", kStructure), "satisfied", kStructure))) {
        fail("ADH-006", "tempo not satisfied");
    }

    const fs::path bad = (work / "bad.json").make_preferred();
    writeText(bad, "{\"prompt\": \"jazz at 90 bpm in F# major\", \"excluded_roles\": [\"drums\"]}");
    r = run(exe, {"adherence", text(mid), "--brief", text(bad)});
    if (r.code != 0) {
        fail("ADH-007", "bad brief rc=" + std::to_string(r.code) + " " + r.err);
    }
    doc = parse(r.out, "ADH-020", "bad brief");
    {
        const JsonValue& prompt = member(doc, "prompt", kStructure);
        if (!truthy(member(prompt, "hard_violations", kStructure)) ||
            truthy(member(item(prompt, "tempo", kStructure), "satisfied", kStructure))) {
            fail("ADH-008", "mismatching tempo not reported");
        }
        const JsonValue& ex = item(member(doc, "structure", kStructure), "song.excluded_role", kStructure);
        const JsonValue& region = member(ex, "region", kStructure);
        if (truthy(member(ex, "satisfied", kStructure)) || number(member(region, "track", kStructure), kStructure) < 0 ||
            !truthy(member(region, "note_ids", kStructure))) {
            fail("ADH-009", "excluded role without region");
        }
    }

    r = run(exe, {"adherence", text(proj), "--prompt", "progressive trance at 128 bpm in D minor"});
    if (r.code != 0) {
        fail("ADH-010", "prompt form rc=" + std::to_string(r.code));
    }
    {
        const JsonValue pdoc = parse(r.out, "ADH-024", "prompt form");
        const JsonValue* prompt = pdoc.find("prompt");
        const JsonValue* hv = prompt ? prompt->find("hard_violations") : nullptr;
        if (!hv || truthy(*hv)) {
            fail("ADH-025", "prompt form rc=" + std::to_string(r.code));
        }
    }

    const fs::path mgl = (work / "brief.mgl").make_preferred();
    writeText(mgl, "MGL 1\nCOMPOSITION \"Brief\"\nKEY D_MINOR\nTEMPO 128\nMETER 4/4\nSECTION A 16 BARS\n"
                   "TRACK BASS { ROLE bass; ENGINE bass_octave }\n");
    r = run(exe, {"adherence", text(proj), "--brief", text(mgl)});
    if (r.code != 0) {
        fail("ADH-011", "mgl brief rc=" + std::to_string(r.code) + " " + r.err);
    }
    doc = parse(r.out, "ADH-021", "mgl brief");
    if (member(doc, "source", kStructure).text != "mgl" ||
        truthy(member(member(doc, "prompt", kStructure), "hard_violations", kStructure)) ||
        !truthy(member(member(doc, "structure", kStructure), "items", kStructure))) {
        fail("ADH-012", "mgl brief " + r.out.substr(0, 300));
    }

    // MG-1055: --findings adds the findings document and changes nothing else; exit 0 even with hard findings; the
    // option given twice is a usage error.
    {
        const Out plain = run(exe, {"adherence", text(mid), "--brief", text(bad)});
        const Out with = run(exe, {"adherence", text(mid), "--brief", text(bad), "--findings"});
        if (plain.code != 0 || with.code != 0) {
            fail("ADH-F01", "findings rc=" + std::to_string(with.code) + " " + with.err);
        }
        JsonValue a = parse(plain.out, "ADH-F02", "findings plain");
        JsonValue b = parse(with.out, "ADH-F02", "findings flag");
        if (a.find("findings")) {
            fail("ADH-F03", "findings present without --findings");
        }
        const JsonValue& f = member(b, "findings", "ADH-F04");
        if (member(f, "schema", "ADH-F04").text != "midigenesis.findings/1" || !truthy(member(f, "findings", "ADH-F04")) ||
            number(member(member(f, "counts", "ADH-F04"), "hard", "ADH-F04"), "ADH-F04") < 1.0) {
            fail("ADH-F04", "findings document " + mgh::canonical(f).substr(0, 300));
        }
        bool hanging = false;
        for (const auto& x : member(f, "findings", "ADH-F04").items) {
            const JsonValue* code = x.find("code");
            hanging = hanging || (code && code->text == "note.hanging");
        }
        if (hanging) {
            fail("ADH-F05", "note.hanging reported on a generated MIDI file that closes every note");
        }
        b.members.erase("findings");
        if (const auto d = mgh::firstDifference(a, b)) {
            fail("ADH-F06", "--findings changed the adherence document: " + *d);
        }
        const Out twice = run(exe, {"adherence", text(mid), "--brief", text(bad), "--findings", "--findings"});
        if (twice.code != 2) {
            fail("ADH-F07", "repeated --findings rc=" + std::to_string(twice.code));
        }
        // A project input has no import report: the hanging-note check is not estimable, never skipped.
        const Out proj1 = run(exe, {"adherence", text(proj), "--brief", text(good), "--findings"});
        const JsonValue pf = parse(proj1.out, "ADH-F08", "findings project");
        bool notEstimable = false;
        for (const auto& x : member(member(pf, "findings", "ADH-F08"), "findings", "ADH-F08").items) {
            const JsonValue* code = x.find("code");
            const JsonValue* status = x.find("status");
            notEstimable = notEstimable || (code && code->text == "note.hanging" && status && status->text == "not_estimable");
        }
        if (proj1.code != 0 || !notEstimable) {
            fail("ADH-F08", "project input: note.hanging not_estimable missing");
        }
    }

    const fs::path unknown = (work / "unknown.json").make_preferred();
    writeText(unknown, "{\"tempo\": 120, \"actor\": \"user\"}");
    struct Case {
        std::vector<std::string> args;
        int code;
        const char* id;
    };
    const std::vector<Case> expected = {
        {{}, 2, "ADH-013.1"},
        {{text(proj)}, 2, "ADH-013.2"},
        {{text(proj), "--brief", text(good), "--prompt", "x"}, 2, "ADH-013.3"},
        {{text(proj), "--brief", text((work / "missing.json").make_preferred())}, 3, "ADH-013.4"},
        {{text((work / "missing.mgproj").make_preferred()), "--brief", text(good)}, 3, "ADH-013.5"},
        {{text(proj), "--brief", text(unknown)}, 5, "ADH-013.6"},
    };
    for (const auto& c : expected) {
        std::vector<std::string> args = {"adherence"};
        args.insert(args.end(), c.args.begin(), c.args.end());
        r = run(exe, args);
        if (r.code != c.code) {
            fail(c.id, "args " + pyTuple(c.args) + " rc=" + std::to_string(r.code) + " expected " +
                           std::to_string(c.code) + " (" + strip(r.err) + ")");
        }
    }
    if (run(exe, {"adherence", text(proj), "--brief", text(unknown)}).err.find("adherence.brief.field") ==
        std::string::npos) {
        fail("ADH-014", "unknown field not named");
    }
    r = run(exe, {});
    if (r.out.find("midigenesis adherence") == std::string::npos) {
        fail("ADH-015", "usage does not list the adherence verb");
    }
    std::string after;
    try {
        after = mgh::sha256File(proj);
    } catch (const std::exception&) {
        after.clear();
    }
    if (after != digest) {
        fail("ADH-016", "the project changed");
    }
    std::printf("adherence_cli_check: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(adherence_cli_check, int argc, char** argv) {
    if (argc != 3) {
        std::printf("usage: mg_core_tests adherence_cli_check MIDIGENESIS_EXE WORK_DIR\n");
        return 2;
    }
    try {
        return body(argv[1], u8path(argv[2]));
    } catch (const Failed& f) {
        std::printf("adherence_cli_check: FAIL %s\n", f.message.c_str());
        std::fflush(stdout);
        return 1;
    }
}
