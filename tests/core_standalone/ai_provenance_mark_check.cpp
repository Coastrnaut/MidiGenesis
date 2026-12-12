// MG-1225 Qt-free check: the opt-in AI provenance mark. A version written by an assistant role with a recorded model
// marks the export (one text event at tick 0 of the first MIDI track, one identification field in the score, read back
// byte-identical); a person-only song is never marked; an approval that records a model counts; an assistant version
// without a label is "unknown model"; labels and roles are sorted and listed once; a version reached only through a
// merge parent counts; without the mark the exported bytes are unchanged.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/export/ai_provenance.h"
#include "midigenesis/export/package.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/ai_provenance.h"
#include "midigenesis/workspace/service.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;
using namespace mg::ws;

Composition score(int offset) {
    Composition c;
    c.title = "Provenance";
    c.sections = {{"a", "a", 0, 1, 0.5, 0.5, false}};
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 4; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i + offset;
        n.velocity = 80;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
ChangeRequest change(const Snapshot& base, int offset, ChangeKind kind) {
    ChangeRequest r;
    r.branch = base.branch.name;
    r.baseToken = base.token.str();
    r.proposed = envelopeFromScore(score(offset)).value();
    r.kind = kind;
    r.reason = "edit";
    return r;
}
// A workspace with a person's first edit on main and a draft branch "d".
struct Ws {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    Ws() {
        svc.emplace(WorkspaceService::create(store, "mark").take());
        check(svc->commit(change(svc->snapshot("main").value(), 0, ChangeKind::ManualEdit), Actor::user()).ok(), "person's edit");
        check(svc->createBranch("d", BranchKind::Draft, "main", Actor::user()).ok(), "draft branch");
    }
    bool agentEdit(const std::string& role, std::optional<ProviderRef> p, int offset) {
        auto r = change(svc->snapshot("d").value(), offset, ChangeKind::AgentPatch);
        r.provider = std::move(p);
        return svc->commit(r, Actor::agent(role)).ok();
    }
};
std::string textEvent(const std::vector<std::uint8_t>& bytes) {  // the first 0x01 text event of track 0 at tick 0
    auto f = midi::readSmf(bytes);
    if (!f.ok() || f->tracks.empty()) return {};
    for (const auto& e : f->tracks.front().events)
        if (e.isMeta() && e.metaType == 0x01 && e.tick == 0) return std::string(e.data.begin(), e.data.end());
    return {};
}
int count(const std::string& s, const std::string& what) {
    int n = 0;
    for (std::size_t p = s.find(what); p != std::string::npos; p = s.find(what, p + 1)) ++n;
    return n;
}
}  // namespace

MG_TEST_MAIN(ai_provenance_mark_check) {
    // ---- AS1, AS2, AS5: composer version with "claude-x" ----
    {
        Ws w;
        check(w.agentEdit("composer", ProviderRef{"claude.api:default", "claude-x"}, 2), "AS1: composer version committed");
        const Snapshot snap = w.svc->snapshot("d").value();
        const auto mark = aiProvenanceMark(*w.svc, snap);
        check(mark.has_value(), "AS1: a model-written history gives a mark");
        if (mark) {
            const std::string want = "MidiGenesis AI provenance: AI-assisted; models=claude-x; roles=composer; app=MidiGenesis " +
                                     std::string(MIDIGENESIS_VERSION) + "; revision=" + snap.token.str();
            check(mark->text() == want, "AS1: mark text names AI involvement, the model, the role, the app and the revision: " + mark->text());
            const Composition& c = snap.envelope.score;
            auto smf = midi::compositionToSmf(c);
            const auto plain = midi::writeSmf(smf);
            exporter::addToSmf(*mark, smf);
            const auto marked = midi::writeSmf(smf);
            check(textEvent(marked) == want, "AS5: the text event reads back byte-identical from the MIDI file");
            auto back = midi::readSmf(marked);
            int texts = 0;
            if (back.ok())
                for (const auto& e : back->tracks.front().events) texts += e.isMeta() && e.metaType == 0x01 && std::string(e.data.begin(), e.data.end()) == want;
            check(texts == 1, "AS1: exactly one mark event on the first track");
            check(textEvent(plain).find("AI provenance") == std::string::npos, "AS3: the unmarked MIDI file holds no mark");
            check(midi::writeSmf(midi::compositionToSmf(c)) == plain, "AS3: unmarked MIDI bytes unchanged");
            const std::string xml = exporter::toMusicXml(c, &*mark).value().xml;
            const std::string field = "<miscellaneous><miscellaneous-field name=\"midigenesis-ai-provenance\">" + want + "</miscellaneous-field></miscellaneous>";
            check(count(xml, field) == 1, "AS2: one identification field with the same text");
            check(xml.find("</encoding>" + field + "</identification>") != std::string::npos, "AS2: the field follows the encoding");
            std::string stripped = xml;
            stripped.erase(stripped.find(field), field.size());
            check(stripped == exporter::toMusicXml(c).value().xml, "AS3: the score without the mark equals the unmarked export");
            check(exporter::checkMusicXmlStructure(xml).empty(), "AS2: marked score passes the structure check");
        }
    }
    // ---- AS4: person-only history is never marked ----
    {
        Ws w;
        check(w.svc->commit(change(w.svc->snapshot("main").value(), 5, ChangeKind::ManualEdit), Actor::user()).ok(), "AS4: second person edit");
        check(!aiProvenanceMark(*w.svc, w.svc->snapshot("main").value()).has_value(), "AS4: no mark for a person-only song");
        check(!aiProvenanceMark(*w.svc, w.svc->snapshot("d").value()).has_value(), "AS4: no mark for the unchanged draft");
    }
    // ---- an approval that records the model counts; roles are none recorded ----
    {
        Ws w;
        auto r = change(w.svc->snapshot("main").value(), 3, ChangeKind::Approval);
        r.provider = ProviderRef{"prof_local_qwen", "qwen/qwen3.8-27b"};
        check(w.svc->commit(r, Actor::user()).ok(), "approval committed");
        const auto mark = aiProvenanceMark(*w.svc, w.svc->snapshot("main").value());
        check(mark && mark->text().find("models=qwen/qwen3.8-27b; roles=none recorded;") != std::string::npos, "approval with a model: marked, roles none recorded");
    }
    // ---- unknown model; sorted, listed once; merge parent counts ----
    {
        Ws w;
        check(w.agentEdit("melody", std::nullopt, 1), "unlabelled assistant version");
        check(w.agentEdit("bass", ProviderRef{"p1", "zeta-model"}, 2), "second assistant version");
        check(w.agentEdit("bass", ProviderRef{"p1", "alpha-model"}, 3), "third assistant version");
        check(w.agentEdit("bass", ProviderRef{"p1", "alpha-model"}, 4), "fourth assistant version");
        const auto mark = aiProvenanceMark(*w.svc, w.svc->snapshot("d").value());
        check(mark && mark->text().find("models=alpha-model,unknown model,zeta-model; roles=bass,melody;") != std::string::npos,
              "labels and roles sorted and listed once, unlabelled version named unknown model");
        const Snapshot dHead = w.svc->snapshot("d").value();
        auto m = change(w.svc->snapshot("main").value(), 9, ChangeKind::Merge);
        m.mergeParents = {dHead.revision.id};
        check(w.svc->commit(m, Actor::user()).ok(), "merge committed");
        const auto merged = aiProvenanceMark(*w.svc, w.svc->snapshot("main").value());
        check(merged && merged->text().find("roles=bass,melody;") != std::string::npos, "a version reached through a merge parent counts");
    }
    if (failures) {
        std::printf("ai_provenance_mark_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("ai_provenance_mark_check: OK\n");
    return 0;
}
