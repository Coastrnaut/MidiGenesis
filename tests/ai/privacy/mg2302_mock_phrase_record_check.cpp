// MG-2302 (extends MG-071) Qt-free check, backlog.r8_029.ac01: the phrase outcome record of the text-to-MIDI model route (MG-066,
// the route that remains after MG-138 removed the MG-071 adapter backend) says where the notes came from (mock, model or
// fallback) and counts only a real model's notes as model validation; a mock result carries "mock result: not model
// validation". The applied notes, the engine text and the log are unchanged. Scripted providers only: no network, no spend.
// Planted faults: the MG-071-state mock record (source mock, no mark) and a mock record counted as validation are rejected.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/generators/song.h"

namespace {
using namespace mg;
using namespace mg::ai;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const char* kReply = R"({"notes":[{"start":0,"duration":480,"pitch":64,"velocity":90}]})";

// A provider that does not label itself mock; it answers from a script, so nothing leaves the process.
class ScriptedModel : public PlanProvider {
public:
    explicit ScriptedModel(std::string reply) : reply_(std::move(reply)) {}
    std::string name() const override { return "scripted-model"; }
    bool isMock() const override { return false; }
    ProviderResponse complete(const std::string&, const std::string&) override { return {reply_, "scripted-1", true, {}}; }

private:
    std::string reply_;
};

// Oracle: source, validation flag and mark follow the data model; nothing else may say otherwise.
bool recordOk(const PhraseOutcome& o, const std::string& source) {
    if (o.source != source) return false;
    if (o.modelValidation != (source == "model")) return false;
    if (source == "mock") return o.validationNote == "mock result: not model validation";
    if (source == "fallback") return o.validationNote == "fallback: not model validation";
    return o.validationNote.empty();
}

struct Run {
    PhraseOutcome out;
    std::vector<Note> notes;
};

Run runWith(PlanProvider& p) {
    gen::ComposeRequest base;
    base.preset = "synthwave";
    base.seed = 3;
    auto c = gen::composeSong(base).value();
    Track* lead = nullptr;
    for (auto& t : c.tracks)
        if (t.role == TrackRole::Lead) lead = &t;
    Run r;
    if (!lead) return r;
    const PhraseRequest pr{0, 1, 8, 4, TrackRole::Lead, "lead phrase"};
    auto out = generatePhraseWithModel(p, c, lead->id, pr, "contour_wave", 1);
    if (out.ok()) r.out = out.value();
    r.notes = lead->notes;
    return r;
}

bool sameNotes(const std::vector<Note>& a, const std::vector<Note>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].start != b[i].start || a[i].duration != b[i].duration || a[i].pitch != b[i].pitch || a[i].velocity != b[i].velocity)
            return false;
    return true;
}
}  // namespace

MG_TEST_MAIN(mg2302_mock_phrase_record_check) {
    MockProvider mock({kReply});
    ScriptedModel model(kReply);
    MockProvider mockJunk({"nonsense"});
    ScriptedModel modelJunk("nonsense");
    const Run m = runWith(mock), r = runWith(model), mj = runWith(mockJunk), rj = runWith(modelJunk);

    check(m.out.usedModel && m.out.engine == "mock", "mock run applies the mock's notes, engine 'mock' (unchanged)");
    check(recordOk(m.out, "mock"), "mock run: source mock, not model validation, marked");
    check(r.out.usedModel && r.out.engine == "llm:scripted-1", "model run engine unchanged");
    check(recordOk(r.out, "model"), "model run: source model, counts as model validation");
    check(!mj.out.usedModel && mj.out.engine == "contour_wave" && recordOk(mj.out, "fallback"), "mock with unusable replies falls back");
    check(!rj.out.usedModel && recordOk(rj.out, "fallback"), "model with unusable replies falls back");
    check(sameNotes(m.notes, r.notes), "the same reply applies the same notes for mock and model");
    check(sameNotes(mj.notes, rj.notes), "the fallback applies the same notes for mock and model");
    int validations = 0;
    for (const auto* o : {&m.out, &r.out, &mj.out, &rj.out}) validations += o->modelValidation ? 1 : 0;
    check(validations == 1, "exactly one of four runs counts as model validation");

    // Planted fault (MG-071 state): a mock record with the source but no mark, and one counted as validation.
    PhraseOutcome plantedA = m.out;
    plantedA.validationNote.clear();
    PhraseOutcome plantedB = m.out;
    plantedB.modelValidation = true;
    const bool caught = !recordOk(plantedA, "mock") && !recordOk(plantedB, "mock");
    check(caught, "planted MG-071 records are rejected");
    std::printf("planted fault (MG-071 record without the mark): %s\n", caught ? "caught" : "MISSED");

    if (failures) return 1;
    std::printf("mg2302_mock_phrase_record_check: OK\n");
    return 0;
}
