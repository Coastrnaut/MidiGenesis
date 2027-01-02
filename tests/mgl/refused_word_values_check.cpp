// MG-3002 Qt-free check: a refused word in a plan is shown as written (a role in lower case), with its code, a hint and the
// values the check accepts (specs/3002-mg-3002-cap-cli-mcp-mgl-lint-eng). Each value a hint lists is checked to be accepted by the same
// check (a plan with it validates without that code), and every built-in instrument is listed when no near name exists.
// Prints "refused_word_values_check: OK" or "N failures".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/fixits.h"
#include "midigenesis/theory/theory.h"

namespace {
using namespace mg;
int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

const std::string kHead = "MGL 1\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\nSECTION A 4 BARS { HARMONY h }\n";

std::optional<mgl::Diagnostic> first(const std::string& plan, const std::string& code) {
    for (const auto& d : mgl::checkPlan(plan).diagnostics)
        if (d.code == code) return d;
    return std::nullopt;
}

// The words of a hint after its lead-in ("use ", "roles: ", "instruments: "), split at ", " and " or ".
std::vector<std::string> listed(std::string hint, const std::string& lead) {
    std::vector<std::string> out;
    if (hint.rfind(lead, 0) != 0) return out;
    hint = hint.substr(lead.size());
    for (const std::string sep : {" or "}) {
        for (std::size_t at; (at = hint.find(sep)) != std::string::npos;) hint.replace(at, sep.size(), ", ");
    }
    std::size_t from = 0;
    for (std::size_t at; (at = hint.find(", ", from)) != std::string::npos; from = at + 2) out.push_back(hint.substr(from, at - from));
    out.push_back(hint.substr(from));
    return out;
}

// A refused line is complete when it quotes the word as written, has a code and a hint, and the hint lists the values.
bool lineComplete(const mgl::Diagnostic& d, const std::string& written, const std::vector<std::string>& values) {
    if (d.code.empty() || d.hint.empty() || d.message.find("'" + written + "'") == std::string::npos) return false;
    for (const auto& v : values)
        if (d.hint.find(v) == std::string::npos) return false;
    return !values.empty();
}

struct EnumCase {
    std::string written, lead, code;
    std::string (*plan)(const std::string& word);
};

void enumCases() {
    const std::string harmony = "HARMONY h { C | Am | F | G }\n";
    const std::string theme = "THEME T { MOTIF C5 E5 G5 E5; RHYTHM 1/4 1/4 1/4 1/4 }\n";
    const std::string track = "TRACK LEAD { ROLE LEAD; THEME T }\n";
    struct Row {
        std::string written;
        std::string before, after;  // the plan is before + word + after
    };
    const std::vector<Row> rows = {
        {"WIDE", kHead + "HARMONY h { C | Am | F | G; VOICING ", " }\n" + theme + track},
        {"Wide", kHead + "HARMONY h { C | Am | F | G; VOICING ", " }\n" + theme + track},
        {"AUTENTIC", kHead + "HARMONY h { C | Am | F | G; CADENCE ", " }\n" + theme + track},
        {"SMOOTH", kHead + harmony + theme + track + "PATCH TRACK LEAD BAR 1 { ARTICULATION ", " }\n"},
        {"SOME", kHead + harmony + theme + track + "PATCH TRACK LEAD BAR 1 { CLEAR ", " }\n"},
        {"TWIST", kHead + harmony + theme + "THEME V FROM T { TRANSFORM ", " }\n" + track},
        {"SPIRAL", kHead + harmony + "THEME T { MOTIF C5 E5 G5 E5; RHYTHM 1/4 1/4 1/4 1/4; DEVELOPMENT ", " }\n" + track},
    };
    for (const auto& r : rows) {
        const auto d = first(r.before + r.written + r.after, "mgl.parse.bad_enum");
        check(d.has_value(), "'" + r.written + "' is refused with mgl.parse.bad_enum");
        if (!d) continue;
        const auto values = listed(d->hint, "use ");
        check(lineComplete(*d, r.written, values), "the line for '" + r.written + "' is complete: " + d->message + " (" + d->hint + ")");
        // FR-003: each listed value is accepted where the word was (CLEAR and TRANSFORM values carry their own words).
        for (auto v : values) {
            if (v.rfind("CLEAR ", 0) == 0) v = v.substr(6);
            if (const auto space = v.find(' '); space != std::string::npos) continue;  // a transform with an argument
            check(!first(r.before + v + r.after, "mgl.parse.bad_enum"), "the listed value " + v + " is accepted where '" + r.written + "' was");
        }
    }
}

void roleCase() {
    const std::string plan = kHead + "HARMONY h { C | Am | F | G }\nTHEME T { MOTIF C5 E5 G5 E5; RHYTHM 1/4 1/4 1/4 1/4 }\nTRACK LEAD { ROLE ";
    const std::string after = "; THEME T }\n";
    const auto d = first(plan + "LEADD" + after, "mgl.sem.unknown_role");
    check(d.has_value(), "ROLE LEADD is refused with mgl.sem.unknown_role");
    if (!d) return;
    const auto values = listed(d->hint, "roles: ");
    // The stored role is lower case and is quoted so (specs/3002 Assumptions); the other words are quoted as written.
    check(lineComplete(*d, "leadd", values), "the role line is complete: " + d->message + " (" + d->hint + ")");
    for (const auto& v : values) check(!first(plan + v + after, "mgl.sem.unknown_role"), "the listed role " + v + " is accepted");
    for (int k = 0; k <= static_cast<int>(TrackRole::Other); ++k) {
        const std::string name = roleName(static_cast<TrackRole>(k));
        check(std::find(values.begin(), values.end(), name) != values.end(), "the role line lists " + name + ": " + d->hint);
    }
}

void instrumentCases() {
    const std::string plan = kHead + "HARMONY h { C | Am | F | G }\nTHEME T { MOTIF C5 E5 G5 E5; RHYTHM 1/4 1/4 1/4 1/4 }\nTRACK LEAD { ROLE LEAD; THEME T; INSTRUMENT ";
    const std::string after = " }\n";
    std::vector<std::string> catalog;
    for (const auto& i : theory::instruments()) catalog.push_back(i.name);
    // Far from every name: all built-in names, in catalog order, under the 1,024-byte bound.
    const auto far = first(plan + "kazoo_orchestra" + after, "mgl.arr.unknown_instrument");
    check(far.has_value(), "INSTRUMENT kazoo_orchestra is refused with mgl.arr.unknown_instrument");
    if (far) {
        check(lineComplete(*far, "kazoo_orchestra", catalog), "the far instrument line lists every built-in name: " + far->hint);
        check(listed(far->hint, "instruments: ") == catalog, "the names are in catalog order: " + far->hint);
        check(far->hint.size() < 1024, "the hint stays under 1,024 bytes");
    }
    const auto piano = first(plan + "PIANO" + after, "mgl.arr.unknown_instrument");  // US1/AC1
    check(piano && lineComplete(*piano, "PIANO", catalog), "INSTRUMENT PIANO lists every built-in name: " + (piano ? piano->hint : std::string("none")));
    // Near a name: the hint stays exactly "did you mean synth_pad?" (the offered fix reads that form).
    const auto near = first(plan + "synth_pd" + after, "mgl.arr.unknown_instrument");
    check(near && near->hint == "did you mean synth_pad?", "the near instrument keeps 'did you mean synth_pad?': " + (near ? near->hint : std::string("none")));
    if (!near) return;
    std::vector<mgl::Diagnostic> offered{*near};
    mgl::attachFixes(offered, plan + "synth_pd" + after);
    check(offered[0].fixes.size() == 1, "the near instrument has one offered fix");
    if (offered[0].fixes.empty()) return;
    const auto fixed = mgl::applyFix(plan + "synth_pd" + after, offered[0].fixes[0]);
    check(fixed.ok() && fixed.value() == plan + "synth_pad" + after, "the offered fix writes synth_pad in the word's place");
}

void plantedLines() {
    // F1: the word lowered (not as written); F2: a hint with no values. Both must be rejected.
    mgl::Diagnostic lowered;
    lowered.code = "mgl.parse.bad_enum";
    lowered.message = "unknown voicing 'wide'";
    lowered.hint = "use CLOSE, OPEN, DROP2, DROP3 or SPREAD";
    check(!lineComplete(lowered, "WIDE", listed(lowered.hint, "use ")), "F1 (the word lowered) is rejected");
    mgl::Diagnostic noValues;
    noValues.code = "mgl.arr.unknown_instrument";
    noValues.message = "unknown instrument 'kazoo_orchestra'";
    noValues.hint = "use an instrument from the built-in catalog, e.g. electric_bass, synth_pad, strings";
    std::vector<std::string> catalog;
    for (const auto& i : theory::instruments()) catalog.push_back(i.name);
    check(!lineComplete(noValues, "kazoo_orchestra", catalog), "F2 (three examples instead of the values) is rejected");
}

}  // namespace

MG_TEST_MAIN(refused_word_values_check) {
    enumCases();
    roleCase();
    instrumentCases();
    plantedLines();
    if (failures) std::printf("refused_word_values_check: %d failures\n", failures);
    else std::printf("refused_word_values_check: OK\n");
    return failures ? 1 : 0;
}
