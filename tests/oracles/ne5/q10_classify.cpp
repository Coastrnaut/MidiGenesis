// NE5' Q10 record check and cause classification (MG-1149 T019, T020, T022; q10-rule-v2 §3(a), §6, §7).
// A record failure is instrument-caused when the wire `result` record of the affected request is missing, when the
// wire record proves an intact accepted answer (successful, with a response sha256), or when a run label or binary
// identity is false; otherwise ambiguous. A window with a record failure (every window for a false label or identity)
// is set aside from the rebuild comparison, origin check and sidecar check.
#include "../fileformat/sha256.h"
#include "q10.h"

namespace ne5::q10 {

namespace {

// The records show the check that the answer was taken from (specs/5365-.../contracts/role-result-folder.md).
bool checkSeen(const Case& c, const Answer& a) {
    if (a.fromCheck < 1 || c.song.arm == "P+") return false;
    for (const Receipt& r : c.receipts)
        if (r.tool == "window_check_draft" && r.window == a.window && r.draftState == "current") return true;
    return false;
}

}  // namespace

std::vector<Failure> recordCheck(const Case& c, std::set<int>& setAside) {
    std::vector<Failure> out;
    const Song& s = c.song;
    auto wireProves = [&](int w) {
        for (const Wire& x : c.wires)
            if (x.window == w && x.success && !x.sha.empty()) return true;
        return false;
    };
    auto wireFor = [&](int w) {
        for (const Wire& x : c.wires)
            if (x.window == w) return true;
        return false;
    };
    bool allProve = true;
    for (const Window& w : s.windows)
        if (w.route == "provider" && !wireProves(w.index)) allProve = false;
    auto songLevel = [&](const std::string& kind, const std::string& detail, bool instrument) {
        out.push_back(Failure{"record", kind, -1, "", detail, instrument ? "instrument" : "ambiguous", ""});
        setAside.insert(-1);
    };

    // Run label and binary identity (§3(a); false label or identity is instrument-caused).
    if (!c.runPresent) {
        songLevel("missing_record", "run.json", allProve);
    } else {
        if (c.run.identity != c.run.actualIdentity)
            songLevel("false_identity", c.run.identity + " != " + c.run.actualIdentity, true);
        if (c.run.label != c.run.actualLabel) songLevel("false_label", c.run.label + " != " + c.run.actualLabel, true);
        if (c.run.label == "real")
            for (const Answer& a : c.answers)
                if (a.accepted && a.source == "mock") {
                    songLevel("false_label", "mock answer in a real-labelled run, window " + std::to_string(a.window), true);
                    break;
                }
    }
    if (!c.smfPresent) songLevel("missing_record", "song.mid (missing export)", allProve);
    if (c.answersUnparseable > 0) songLevel("unparseable_record", "answers.jsonl", allProve);
    if (c.wireUnparseable > 0) songLevel("unparseable_record", "wire.jsonl", allProve);

    for (const Window& w : s.windows) {
        if (w.route != "provider") continue;
        auto fail = [&](const std::string& kind, const std::string& detail, bool instrument) {
            out.push_back(Failure{"record", kind, w.index, "", detail, instrument ? "instrument" : "ambiguous", ""});
            setAside.insert(w.index);
        };
        std::vector<const Answer*> acc;
        for (const Answer& a : c.answers)
            if (a.accepted && a.window == w.index) acc.push_back(&a);
        if (!c.wirePresent || !wireFor(w.index)) {
            fail("missing_wire", "no wire result record for window " + std::to_string(w.index), true);
            if (acc.empty()) fail("missing_record", "no accepted answer", true);
            continue;
        }
        if (acc.empty()) {
            fail("missing_record", "no accepted answer", wireProves(w.index));
            continue;
        }
        if (acc.size() > 1) {
            fail("duplicate_record", std::to_string(acc.size()) + " accepted answers", wireProves(w.index));
            continue;
        }
        const Answer& a = *acc.front();
        std::vector<const Wire*> wires;
        for (const Wire& x : c.wires)
            if (x.requestId == a.requestId) wires.push_back(&x);
        if (wires.empty()) {
            fail("missing_wire", "no wire result record for request " + a.requestId, true);
            continue;
        }
        if (wires.size() > 1) {
            fail("duplicate_record", "wire result record duplicated for " + a.requestId, wireProves(w.index));
            continue;
        }
        const Wire& x = *wires.front();
        const bool proves = x.success && !x.sha.empty();
        auto bytes = c.answerBytes.find(a.bytesFile);
        if (bytes == c.answerBytes.end() || !bytes->second.first) {
            fail("missing_record", "answer bytes " + a.bytesFile, proves);
            continue;
        }
        const std::string actual = oracle::sha256Hex(bytes->second.second);
        // MG-5365: a check-built answer is the draft of a tool call; the wire record holds the hash of the last reply.
        const bool linked = a.source == "check" ? proves && checkSeen(c, a) : a.sha == x.sha;
        if (actual != a.sha || !linked || !x.success)
            fail("wire_mismatch", "answer bytes, answer record and wire record disagree for " + a.requestId, proves);
    }
    return out;
}

void classify(SongResult& r) {
    bool model = false, instrument = false, ambiguous = false;
    for (const Failure& f : r.failures) {
        model = model || f.cls == "model";
        instrument = instrument || f.cls == "instrument";
        ambiguous = ambiguous || f.cls == "ambiguous";
    }
    r.cause = model ? "model" : instrument ? "instrument" : ambiguous ? "ambiguous" : "none";
    r.q10 = r.failures.empty() ? 1 : 0;
    for (const Failure& f : r.failures) {
        if (!f.flag.empty()) r.flags.insert(f.flag);
        if (f.cls == r.cause) continue;
        if (f.cls == "instrument") r.flags.insert("instrument_flag");
        if (f.cls == "ambiguous") r.flags.insert("ambiguous_flag");
    }
}

}  // namespace ne5::q10
