// MG-2515 (extends MG-455) Qt-free check. Mode ac01 (backlog.r8_242.ac01): the revision send preview names a changed
// role model (profile, model or scripted mock) before anything is sent, and has no change line otherwise. Mode ac02
// (backlog.r8_242.ac02): one announcement line per role whose configured profile or model differs from its latest
// proposal. Each mode catches a planted fault (MG-455 behaviour reverted: no change line). Synthetic records only: no
// provider, no key, no network; nothing is sent.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/orchestration/role_model_change.h"

namespace {
using namespace mg;
using namespace mg::orch;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

const std::string kProfileA = "pp_00000000000000aa";
const std::string kProfileB = "pp_00000000000000bb";
const std::string kSecretText = "make the fill in bar 4 sparser";

ProposalDetail proposal(const std::string& role, const std::string& profile, const std::string& model, bool mock, std::int64_t at,
                        const std::string& hash) {
    ProposalDetail p;
    p.candidate = hash;
    p.role = role;
    p.providerProfile = profile;
    p.model = model;
    p.mock = mock;
    p.createdAt = ws::UtcTime{at};
    return p;
}
RevisionRequestSpec request(RevisionRoute route, const std::string& profile, const std::string& model, bool mock) {
    RevisionRequestSpec s;
    s.parent = "c1";
    s.text = kSecretText;
    s.route = route;
    s.providerProfile = profile;
    s.model = model;
    s.mock = mock;
    return s;
}
RevisionPayload payload() {
    RevisionPayload p;
    p.size = 321;
    p.hash = std::string(64, 'a');
    p.scopeText = "Scope: bars 1-4, bass.";
    return p;
}
std::string firstLine(const std::string& s) { return s.substr(0, s.find('\n')); }

// Planted fault: the MG-455/MG-505 behaviour, a preview with no change line.
std::string plantedPreview(const ProposalDetail&, const RevisionRequestSpec& spec, const RevisionPayload& p) {
    if (spec.route == RevisionRoute::Offline) return "Offline revision: nothing is sent.";
    return "Sends " + std::to_string(p.size) + " bytes to " + modelSideText({spec.providerProfile, spec.model, spec.mock}) + ".";
}

int ac01() {
    const auto made = proposal("bass", kProfileA, "m1", false, 10, "c1");
    // 1. model differs
    {
        const std::string t = revisionSendPreviewText(made, request(RevisionRoute::Provider, kProfileA, "m2", false), payload());
        check(has(firstLine(t), "Model change for bass") && has(firstLine(t), kProfileA + " (m1)") && has(firstLine(t), kProfileA + " (m2)"),
              "1: model change named first: " + firstLine(t));
        check(t.find("Model change") < t.find("Sends 321 bytes") && has(t, std::string(64, 'a')), "1: change line before size and hash");
        check(!has(t, kSecretText), "1: request text not in the preview");
    }
    // 2. profile differs
    {
        const std::string t = revisionSendPreviewText(made, request(RevisionRoute::Provider, kProfileB, "m1", false), payload());
        check(has(firstLine(t), kProfileA) && has(firstLine(t), kProfileB), "2: both profiles named");
    }
    // 3. mock -> real and real -> mock
    {
        const auto mockMade = proposal("bass", kProfileA, "m1", true, 10, "c1");
        const std::string t = revisionSendPreviewText(mockMade, request(RevisionRoute::Provider, kProfileA, "m1", false), payload());
        check(has(firstLine(t), "made by " + kProfileA + " (m1, scripted mock)") && has(firstLine(t), "goes to " + kProfileA + " (m1)."),
              "3: mock side named: " + firstLine(t));
        const std::string u = revisionSendPreviewText(made, request(RevisionRoute::Provider, kProfileA, "m1", true), payload());
        check(has(firstLine(u), "goes to " + kProfileA + " (m1, scripted mock)"), "3: reverse mock side named");
    }
    // 4. same profile, model and mock: no change line
    {
        const std::string t = revisionSendPreviewText(made, request(RevisionRoute::Provider, kProfileA, "m1", false), payload());
        check(!has(t, "Model change") && t.rfind("Sends 321 bytes to " + kProfileA + " (m1) for role bass", 0) == 0, "4: no change line");
    }
    // 5. offline revision: nothing is sent, no change line
    {
        const std::string t = revisionSendPreviewText(made, request(RevisionRoute::Offline, "offline", "", false), payload());
        check(t == "Offline revision: nothing is sent.", "5: offline preview");
    }
    // Exact label compare (case included); empty model wording.
    check(roleModelChange("bass", {kProfileA, "M1", false}, {kProfileA, "m1", false}).has_value(), "labels compare exactly");
    check(modelSideText({kProfileA, "", false}) == kProfileA + " (no model recorded)", "empty model wording");
    // Planted fault.
    {
        const std::string t = plantedPreview(made, request(RevisionRoute::Provider, kProfileB, "m2", false), payload());
        const bool caught = !has(t, "Model change") || !has(t, kProfileA);
        check(caught, "planted preview without a change line is rejected");
        if (caught) std::printf("planted fault (send preview without the changed role model): caught\n");
    }
    if (failures) return 1;
    std::printf("r8_242_role_model_change_check ac01: OK\n");
    return 0;
}

RoleConfiguration config(const std::string& role, const std::string& profile, const std::string& model) {
    RoleConfiguration c = defaultRoleConfiguration(role);
    c.providerProfile = profile;
    c.model = model;
    return c;
}

int ac02() {
    const std::vector<std::string> roles = {"melody", "bass", "drums", "chords"};
    const std::vector<ProposalDetail> proposals = {
        proposal("drums", kProfileA, "m1", false, 5, "d1"),
        proposal("bass", kProfileA, "m0", false, 3, "b0"),
        proposal("bass", kProfileA, "m1", false, 9, "b1"),  // latest bass
        proposal("melody", kProfileB, "q1", false, 7, "m1"),
        proposal("bass", kProfileA, "m9", false, 9, "a9"),  // same time, smaller hash: not latest
    };
    const std::vector<RoleConfiguration> configured = {config("bass", kProfileB, "q1"), config("drums", kProfileA, "m2"),
                                                       config("melody", kProfileB, "q1"), config("chords", kProfileA, "m1")};
    const auto lines = announceRoleModelChanges(roles, proposals, configured);
    check(lines.size() == 2, "two changed roles, got " + std::to_string(lines.size()));
    if (lines.size() == 2) {
        check(lines[0].role == "bass" && lines[1].role == "drums", "role order of the caller's list");
        check(has(lines[0].text, "bass now uses " + kProfileB + " (q1)") && has(lines[0].text, "made by " + kProfileA + " (m1)"),
              "bass compared with its latest proposal: " + lines[0].text);
        check(has(lines[1].text, kProfileA + " (m2)") && has(lines[1].text, kProfileA + " (m1)"), "drums line: " + lines[1].text);
    }
    // chords has no proposal: no line; melody unchanged: no line.
    for (const auto& l : lines) check(l.role != "chords" && l.role != "melody", "no line for " + l.role);
    // Offline configuration: says nothing will be sent.
    {
        const auto off = announceRoleModelChanges({"drums"}, proposals, {config("drums", "offline", "")});
        check(off.size() == 1 && has(off[0].text, "drums now runs offline; nothing will be sent for it"), "offline configuration line");
        const auto same = announceRoleModelChanges({"x"}, {proposal("x", "offline", "", false, 1, "x1")}, {config("x", "offline", "")});
        check(same.empty(), "offline to offline: no line");
    }
    // Planted fault: an announcer with the MG-455 behaviour (no lines), held to the same US2/AC1 assertions as the real one.
    {
        auto ac1Holds = [](const std::vector<RoleModelChange>& l) {
            return l.size() == 2 && l[0].role == "bass" && l[1].role == "drums" && has(l[0].text, "bass now uses " + kProfileB + " (q1)") &&
                   has(l[0].text, "made by " + kProfileA + " (m1)") && has(l[1].text, kProfileA + " (m2)") && has(l[1].text, kProfileA + " (m1)");
        };
        auto plantedAnnouncer = [](const std::vector<std::string>&, const std::vector<ProposalDetail>&, const std::vector<RoleConfiguration>&) {
            return std::vector<RoleModelChange>{};
        };
        check(ac1Holds(lines), "real announcer meets US2/AC1");
        const bool caught = !ac1Holds(plantedAnnouncer(roles, proposals, configured));
        check(caught, "planted announcer without lines fails US2/AC1");
        if (caught) std::printf("planted fault (no announcement of the changed role model): caught\n");
    }
    // Labels the product really records (review 2026-12-22): native corrections and revisions store offline proposals as
    // profile "offline", model "native"; an offline role configuration has no model. Offline to offline is no change.
    {
        const std::vector<ProposalDetail> native = {proposal("bass", "offline", "native", false, 4, "n1")};
        const std::vector<RoleConfiguration> offline = {defaultRoleConfiguration("bass")};
        const auto none = announceRoleModelChanges({"bass"}, native, offline);
        check(none.empty(), "offline (native) to offline: no line" + (none.empty() ? std::string() : " (" + none[0].text + ")"));
        check(!roleModelChange("bass", {"offline", "native", false}, {"offline", "", false}), "preview: offline (native) to offline is no change");
        // Planted fault: the comparison before the review (exact labels) reports the unchanged offline role as changed.
        auto exactRule = [](const ProposalDetail& p, const RoleConfiguration& c) { return p.providerProfile == c.providerProfile && p.model == c.model; };
        const bool caught = !exactRule(native[0], offline[0]);
        check(caught, "planted exact-label comparison reports offline to offline as a change");
        std::printf("planted fault (an offline role that stays offline announced as changed): %s\n", caught ? "caught" : "MISSED");
        // A scripted mock is never equal to offline.
        check(roleModelChange("bass", {"offline", "native", true}, {"offline", "", false}).has_value(), "scripted mock to offline is a change");
        // The full-song placeholder labels ("provider"/"provider") read as not recorded, and the change is announced.
        const auto placeholder = announceRoleModelChanges({"bass"}, {proposal("bass", "provider", "provider", false, 4, "p1")},
                                                          {config("bass", kProfileB, "q1")});
        check(placeholder.size() == 1 && has(placeholder[0].text, "a provider whose profile and model were not recorded"),
              "placeholder labels read as not recorded" + (placeholder.empty() ? std::string() : " (" + placeholder[0].text + ")"));
        check(placeholder.empty() || !has(placeholder[0].text, "provider (provider)"), "placeholder pair never shown as a real model");
    }
    if (failures) return 1;
    std::printf("r8_242_role_model_change_check ac02: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r8_242_role_model_change_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "ac01") return ac01();
    if (mode == "ac02") return ac02();
    std::printf("usage: r8_242_role_model_change_check ac01|ac02\n");
    return 2;
}
