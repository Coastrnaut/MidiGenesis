// MG-3450 (core.brief_personal): personal details in the Proof E sentence, Qt-free. Argument: the fixture folder
// tests/fixtures/brief_personal (made-up details only). Cases: every planted line is flagged with exactly its planted
// kinds and every clean musical line has no finding; spans are sorted and never overlap; sanitise changes only the
// flagged spans and the result scans clean; the summary line, the step record and the run record hold none of the
// planted words. Proof E over a memory workspace and a counting mock transport (no provider, no network): an unreviewed
// brief send and write send are refused with brief.personal_unreviewed and 0 calls, a Keep for another sentence is
// refused the same way, a Keep for this sentence sends once with byte-identical text and a count-only step row, and a
// clean sentence sends with no personal row. The refusal oracle is also run against two planted faults (the check
// passed without a Keep, and the scan left empty); each must be caught.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/brief.h"
#include "midigenesis/ai/brief_personal.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/chart_patch.h"
#include "midigenesis/orchestration/sentence_song.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace {
using namespace mg;
namespace pd = mg::ai::personal;
namespace br = mg::ai::brief;
namespace se = mg::orch::sentence;
namespace cp = mg::orch::chartpatch;

int g_fail = 0;
#define EXPECT(cond)                                                                  \
    do {                                                                              \
        if (!(cond)) {                                                                \
            std::printf("brief_personal_check: FAIL %s (line %d)\n", #cond, __LINE__); \
            ++g_fail;                                                                 \
        }                                                                             \
    } while (0)

// The brief of a sentence; a brief that can't be made is named and is empty, so the checks after it still run.
br::Brief briefOf(const std::string& sentence) {
    auto b = br::localBrief(sentence);
    EXPECT(b.ok());
    return b.ok() ? std::move(b).take() : br::Brief{};
}

struct Line {
    std::set<std::string> kinds;
    std::string sentence;
};

std::vector<std::string> readLines(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::vector<std::string> out;
    std::string l;
    while (std::getline(f, l)) {
        if (!l.empty() && l.back() == '\r') l.pop_back();
        if (l.empty() || l[0] == '#') continue;
        out.push_back(l);
    }
    return out;
}

std::vector<Line> planted(const std::string& dir) {
    std::vector<Line> out;
    for (const auto& l : readLines(dir + "/planted.txt")) {
        const auto tab = l.find('\t');
        if (tab == std::string::npos) continue;
        Line x;
        std::stringstream ks(l.substr(0, tab));
        std::string k;
        while (std::getline(ks, k, ',')) x.kinds.insert(k);
        x.sentence = l.substr(tab + 1);
        out.push_back(std::move(x));
    }
    return out;
}

bool holdsAnyWord(const std::string& text, const pd::Review& r) {
    for (const auto& f : r.findings)
        if (text.find(f.words) != std::string::npos) return true;
    return false;
}

void caseScan(const std::string& dir) {
    const auto lines = planted(dir);
    EXPECT(lines.size() >= 8);
    std::map<std::string, int> perKind;
    for (const auto& l : lines) {
        const auto r = pd::scan(l.sentence);
        std::set<std::string> got;
        for (const auto& f : r.findings) got.insert(pd::kindName(f.kind));
        for (const auto& k : l.kinds) ++perKind[k];
        if (got != l.kinds) {
            std::string g;
            for (const auto& k : got) g += k + " ";
            std::printf("planted line kinds differ (got: %s): %s\n", g.c_str(), l.sentence.c_str());
            ++g_fail;
        }
        for (std::size_t i = 0; i < r.findings.size(); ++i) {
            const auto& f = r.findings[i];
            EXPECT(f.offset + f.length <= l.sentence.size() && l.sentence.substr(f.offset, f.length) == f.words);
            EXPECT(f.suggestion == pd::suggestion(f.kind));
            if (i) EXPECT(r.findings[i - 1].offset + r.findings[i - 1].length <= f.offset);  // sorted, no overlap
        }
        EXPECT(r.sentenceSha256 == sha256Hex(l.sentence));
        // Sanitise: only the flagged spans change, and the result scans clean.
        const std::string s = pd::sanitise(l.sentence, r);
        EXPECT(!pd::scan(s).flagged());
        std::size_t a = 0, b = 0;
        for (const auto& f : r.findings) {
            EXPECT(l.sentence.substr(a, f.offset - a) == s.substr(b, f.offset - a));
            b += f.offset - a;
            EXPECT(s.compare(b, f.suggestion.size(), f.suggestion) == 0);
            b += f.suggestion.size();
            a = f.offset + f.length;
        }
        EXPECT(l.sentence.substr(a) == s.substr(b));
        // Records: counts and kinds only.
        EXPECT(!holdsAnyWord(pd::summaryLine(r, "kept"), r));
        EXPECT(!holdsAnyWord(pd::rowRecord(r, "kept").dump(), r));
        EXPECT(pd::rowRecord(r, "kept")["count"].asInt() == static_cast<std::int64_t>(r.findings.size()));
        EXPECT(pd::questionText(r).find("can miss a detail") != std::string::npos);
        const auto noKeep = pd::checkSend(r, {});
        EXPECT(!noKeep.ok() && noKeep.error().code == pd::kUnreviewedCode);
        EXPECT(pd::checkSend(r, {r.sentenceSha256}).ok());
    }
    for (const char* k : {"name", "health", "place", "contact"}) EXPECT(perKind[k] >= 2);
    const auto clean = readLines(dir + "/clean.txt");
    EXPECT(clean.size() >= 12);
    for (const auto& c : clean) {
        const auto r = pd::scan(c);
        if (r.flagged()) {
            std::printf("clean line flagged (%s): %s\n", pd::summaryLine(r, "").c_str(), c.c_str());
            ++g_fail;
        }
        EXPECT(pd::checkSend(r, {}).ok());
        EXPECT(pd::sanitise(c, r) == c);
    }
    EXPECT(pd::summaryLine(pd::scan("my friend Tavi has asthma"), "kept") == "2 personal details: name 1, health 1; kept");
}

struct Counting {
    std::vector<std::string> requests;
    se::Transport transport() {
        return [this](const std::string& request) {
            requests.push_back(request);
            return cp::Dispatch{cp::DispatchStatus::Failed, {}};
        };
    }
};

const std::string kBackend = "counting mock (not a real model)";
const std::string kSentence = "a funk song at 104 BPM for my sister Maren Holloway, who is recovering from chemotherapy";

struct Project {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
};
bool open(Project& p) {
    auto created = ws::WorkspaceService::create(p.store, "Personal details");
    if (!created.ok()) return false;
    p.svc.emplace(std::move(created).take());
    return true;
}

// The refusal oracle: a flagged brief send without a Keep reaches the transport 0 times and leaves no step.
// plant: "" = the product as built; "nocheck" = the check passed without the person's Keep; "noscan" = the scan empty.
bool refusedWithoutCall(const std::string& plant) {
    Project p;
    if (!open(p)) return false;
    const ws::Actor person = ws::Actor::user();
    auto run = se::startRun(*p.svc, kBackend, true, person);
    if (!run.ok()) return false;
    auto prep = se::prepareBrief(*p.svc, run.value(), kSentence);
    if (!prep.ok()) return false;
    se::PreparedSend send = prep.value();
    if (plant == "nocheck") run.value().personalKept.push_back(send.personal.sentenceSha256);
    if (plant == "noscan") send.personal = pd::Review{};
    Counting t;
    auto r = se::sendBrief(*p.svc, run.value(), send, kBackend, t.transport());
    return !r.ok() && r.error().code == pd::kUnreviewedCode && t.requests.empty() && run.value().sends == 0 &&
           run.value().steps.asArray().empty();
}

void caseSend() {
    EXPECT(refusedWithoutCall(""));
    EXPECT(!refusedWithoutCall("nocheck"));  // planted fault caught
    EXPECT(!refusedWithoutCall("noscan"));   // planted fault caught
    std::printf("planted faults caught: nocheck, noscan\n");

    Project p;
    EXPECT(open(p));
    const ws::Actor person = ws::Actor::user();
    auto run = se::startRun(*p.svc, kBackend, true, person);
    EXPECT(run.ok());
    if (!run.ok()) return;
    se::Run& r = run.value();
    // Write: an approved brief whose sentence holds the details is refused the same way without a Keep.
    auto local = br::localBrief(kSentence);
    EXPECT(local.ok() && local.value().unresolved.empty());
    if (!local.ok()) return;
    auto w = se::prepareWrite(*p.svc, r, local.value());
    EXPECT(w.ok() && w.value().personal.flagged());
    Counting tw;
    std::optional<orch::CandidateFlow> flow;
    {
        auto f = orch::CandidateFlow::open(*p.svc, r.branch);
        EXPECT(f.ok());
        if (f.ok()) flow.emplace(std::move(f).take());
    }
    if (flow && w.ok()) {
        auto sw = se::sendWrite(*p.svc, *flow, r, w.value(), local.value(), kBackend, tw.transport(), tw.transport(),
                                [](const std::string&) { return false; });
        EXPECT(!sw.ok() && sw.error().code == pd::kUnreviewedCode && tw.requests.empty() && r.sends == 0);
    }
    // A Keep for another sentence does not cover this one.
    auto prep = se::prepareBrief(*p.svc, r, kSentence);
    EXPECT(prep.ok());
    if (!prep.ok()) return;
    r.personalKept.push_back(pd::scan(kSentence + " ").sentenceSha256);
    Counting t1;
    EXPECT(!se::sendBrief(*p.svc, r, prep.value(), kBackend, t1.transport()).ok() && t1.requests.empty());
    // The person's Keep for this sentence: one send, the prepared text byte for byte, a count-only row.
    r.personalKept.push_back(prep.value().personal.sentenceSha256);
    Counting t2;
    (void)se::sendBrief(*p.svc, r, prep.value(), kBackend, t2.transport());
    EXPECT(t2.requests.size() == 1 && t2.requests[0] == prep.value().text);
    EXPECT(r.steps.asArray().size() == 1);
    if (!r.steps.asArray().empty()) {
        const Json& row = r.steps.asArray().back();
        EXPECT(row["personal"]["count"].asInt() == 2 && row["personal"]["kinds"]["name"].asInt() == 1 &&
               row["personal"]["kinds"]["health"].asInt() == 1 && row["personal"]["choice"].asString() == "kept");
        EXPECT(!holdsAnyWord(row.dump(), prep.value().personal));
    }
    EXPECT(!holdsAnyWord(se::runRecord(r).dump(), prep.value().personal));

    // A clean sentence: no Keep needed, no personal row.
    Project q;
    EXPECT(open(q));
    auto run2 = se::startRun(*q.svc, kBackend, true, person);
    EXPECT(run2.ok());
    if (!run2.ok()) return;
    auto clean = se::prepareBrief(*q.svc, run2.value(), "a funk song at 104 BPM with a slap bass and a long horn break");
    EXPECT(clean.ok() && !clean.value().personal.flagged());
    if (!clean.ok()) return;
    Counting t3;
    (void)se::sendBrief(*q.svc, run2.value(), clean.value(), kBackend, t3.transport());
    EXPECT(t3.requests.size() == 1 && !run2.value().steps.asArray().empty() && !run2.value().steps.asArray().back().contains("personal"));
}

// MG-5360: the review and the cleaning of a whole brief.
void caseBrief() {
    const std::string clean = "a funk song at 104 BPM with a slap bass and a long horn break";
    // No detail: the review is the sentence's and the brief stays as it is.
    const br::Brief plain = briefOf(clean);
    EXPECT(!pd::reviewBrief(plain).flagged() && pd::reviewBrief(plain).sentenceSha256 == pd::scan(clean).sentenceSha256);
    EXPECT(br::briefJson(pd::cleanBrief(plain)) == br::briefJson(plain));
    // The copied intent is no second finding, and it is made again from the cleaned sentence.
    const br::Brief local = briefOf(kSentence);
    const auto lr = pd::reviewBrief(local);
    EXPECT(local.intent.find("Holloway") != std::string::npos);
    EXPECT(lr.findings.size() == 2 && lr.sentenceSha256 == pd::scan(kSentence).sentenceSha256);
    const br::Brief lc = pd::cleanBrief(local);
    EXPECT(lc.sentence == pd::sanitise(kSentence, pd::scan(kSentence)));
    EXPECT(lc.intent == briefOf(lc.sentence).intent);
    EXPECT(!holdsAnyWord(br::writerBriefBlock(lc), lr) && !pd::reviewBrief(lc).flagged());
    // The sentence alone: a repeat without a cue goes too, by the same letters and capitals, as whole words.
    EXPECT(pd::cleanSentence("for my sister Maren Holloway; Maren, maren, Marena, Holloway") ==
           "for my sister [a name]; [a name], maren, Marena, [a name]");
    EXPECT(pd::cleanSentence(clean) == clean);
    // A detail across the place where the intent is cut (300 bytes): no part of it stays.
    std::string far = clean;
    while (far.size() < 288) far += " na";
    far.resize(287);
    far += " maren.h@example.com";
    const br::Brief cut = briefOf(far);
    EXPECT(cut.intent.find("maren.h@exam") != std::string::npos && cut.intent.find("example.com") == std::string::npos);
    EXPECT(br::briefJson(pd::cleanBrief(cut)).find("maren") == std::string::npos);
    // Another text's own detail: named once, the Keep of the sentence does not cover it, and it is replaced everywhere.
    br::Brief ai = plain;
    ai.sentence = clean + ", Tavi asked for it";
    ai.intent = "Song for my friend Tavi";
    ai.sections.front().name = "Tavi's intro";
    ai.lanes.front().role = "bass, Tavita";
    const auto ar = pd::reviewBrief(ai);
    EXPECT(ar.findings.size() == 1 && ar.findings.front().words == "Tavi" && ar.findings.front().field == "intent");
    const auto sentenceKeep = pd::checkSend(ar, {pd::scan(ai.sentence).sentenceSha256});
    EXPECT(!sentenceKeep.ok() && sentenceKeep.error().code == pd::kUnreviewedCode);
    EXPECT(pd::checkSend(ar, {ar.sentenceSha256}).ok());
    EXPECT(pd::sanitise(ai.sentence, ar) == ai.sentence);  // a finding of another text has no place in the sentence
    const br::Brief ac = pd::cleanBrief(ai);
    EXPECT(ac.sentence == clean + ", [a name] asked for it" && ac.intent == "Song for my friend [a name]");
    EXPECT(ac.sections.front().name == "[a name]'s intro" && ac.lanes.front().role == "bass, Tavita");  // whole words only
    br::Brief later = ai;
    later.feel = "for my son Orrin";
    const auto earlierKeep = pd::checkSend(pd::reviewBrief(later), {ar.sentenceSha256});
    EXPECT(!earlierKeep.ok() && earlierKeep.error().code == pd::kUnreviewedCode);
    // The cleaned intent keeps to its 400 characters; a checksum is no phone number, any other parent text is looked at.
    br::Brief full = plain;
    full.intent = "hiv " + std::string(390, 'x') + " hiv";
    const br::Brief fc = pd::cleanBrief(full);
    EXPECT(fc.intent.size() == br::kMaxIntentChars && fc.intent.rfind("[a health detail] x", 0) == 0);
    full = plain;
    full.parent = "12345678" + std::string(56, 'a');
    EXPECT(!pd::reviewBrief(full).flagged());
    full.parent = "my friend Tavi";
    EXPECT(pd::reviewBrief(full).flagged() && pd::cleanBrief(full).parent == "my friend [a name]");
}

// MG-5360 FR-007: a detail outside the sentence reaches the transport only after a Keep of this brief.
void caseBriefGuard() {
    for (const bool inIntent : {false, true}) {
        Project p;
        if (!open(p)) {
            EXPECT(false);
            return;
        }
        auto run = se::startRun(*p.svc, kBackend, true, ws::Actor::user());
        EXPECT(run.ok());
    if (!run.ok()) return;
        se::Run& r = run.value();
        br::Brief b = briefOf(inIntent ? kSentence : std::string("a funk song at 104 BPM with a slap bass"));
        (inIntent ? b.intent : b.sections.back().name) = "for my friend Tavi";
        r.personalKept.push_back(pd::scan(b.sentence).sentenceSha256);
        auto w = se::prepareWrite(*p.svc, r, b);
        auto flow = orch::CandidateFlow::open(*p.svc, r.branch);
        EXPECT(w.ok() && w.value().personal.flagged() && flow.ok());
        if (!w.ok() || !flow.ok()) return;
        const auto no = [](const std::string&) { return false; };
        Counting t;
        auto refused = se::sendWrite(*p.svc, flow.value(), r, w.value(), b, kBackend, t.transport(), t.transport(), no);
        EXPECT(!refused.ok() && refused.error().code == pd::kUnreviewedCode && t.requests.empty() && r.sends == 0);
        r.personalKept.push_back(w.value().personal.sentenceSha256);
        (void)se::sendWrite(*p.svc, flow.value(), r, w.value(), b, kBackend, t.transport(), t.transport(), no);
        EXPECT(t.requests.size() == 1 && t.requests[0] == w.value().text);
        EXPECT(r.steps.asArray().size() == 1 && r.steps.asArray().back()["personal"]["count"].asInt() == (inIntent ? 3 : 1));
        EXPECT(!holdsAnyWord(se::runRecord(r).dump(), w.value().personal));
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(brief_personal_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: brief_personal_check <fixture folder>\n");
        return 2;
    }
    caseScan(argv[1]);
    caseSend();
    caseBrief();
    caseBriefGuard();
    if (g_fail) {
        std::printf("brief_personal_check: %d failure(s)\n", g_fail);
        return 1;
    }
    std::printf("brief_personal_check: OK\n");
    return 0;
}
