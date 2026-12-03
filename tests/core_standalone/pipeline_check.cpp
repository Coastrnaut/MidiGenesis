// MG-254 Qt-free generator pipeline check (written before the implementation). Links only mg_core and runs in every
// preset including the core-only one. Covers determinism, direct strategy equivalence, hand-computed transform
// oracles, identities, order sensitivity, conditioning invariants, stream locality, provenance, lock-aware
// transactional apply and a negative table of typed errors.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/generators/pipeline.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_CODE(res, expected) do { auto&& r_ = (res); if (r_.ok() || r_.error().code != (expected)) { std::fprintf(stderr, "expected %s got %s (%s:%d)\n", expected, r_.ok() ? "ok" : r_.error().code.c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {
std::string readFile(const std::string& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}
std::string fixture(const char* name) { return readFile(std::string(MG_FIXTURE_DIR) + "/pipeline/" + name); }

Note mk(Tick s, Tick d, int p, int v) { Note n; n.start = s; n.duration = d; n.pitch = p; n.velocity = v; return n; }
using Key = std::tuple<Tick, Tick, int, int>;
std::vector<Key> keys(const std::vector<Note>& v) {
    std::vector<Key> k;
    for (const auto& n : v) k.emplace_back(n.start, n.duration, n.pitch, n.velocity);
    return k;
}
std::vector<Key> sortedKeys(std::vector<Key> k) { std::sort(k.begin(), k.end()); return k; }

// The 4-note hand fixture over one 4/4 bar at 480 ppq (bar 0 of the catalog fixture context: D minor, chord i = Dm).
std::vector<Note> four() { return {mk(0, 480, 62, 80), mk(480, 480, 65, 90), mk(960, 240, 69, 100), mk(1440, 480, 67, 70)}; }
PipelineTransform tf(const std::string& name, std::map<std::string, double> args = {}, std::string text = {}) { return {name, std::move(args), std::move(text)}; }
Result<std::vector<Note>> T(const std::vector<Note>& in, const PipelineTransform& t, LayerType type = LayerType::Pitched) {
    RandomStream rng(5);
    return applyPipelineTransform(in, type, t, catalogFixtureContext(), 0, 1, rng);
}
Result<std::vector<Note>> chain(std::vector<Note> in, const std::vector<PipelineTransform>& ts) {
    for (const auto& t : ts) {
        auto r = T(in, t);
        if (!r) return r;
        in = r.value();
    }
    return in;
}

int determinismAndProvenance() {
    auto p = parsePipelineText(fixture("melody_bass.json"));
    CHECK(p.ok());
    CHECK(validatePipeline(p.value()).ok());
    const Context ctx = catalogFixtureContext();
    auto a = runPipeline(p.value(), ctx);
    auto b = runPipeline(p.value(), ctx);
    CHECK(a.ok() && b.ok());
    CHECK(a.value().fingerprint == b.value().fingerprint);
    CHECK(a.value().layers.size() == 5 && a.value().records.size() == 5);
    for (std::size_t i = 0; i < a.value().layers.size(); ++i) CHECK(keys(a.value().layers[i].notes) == keys(b.value().layers[i].notes));
    CHECK(pipelineResultJson(a.value()).dump() == pipelineResultJson(b.value()).dump());

    // A different seed changes the generated (open-policy) lead.
    Pipeline p8 = p.value();
    p8.seed = 8;
    auto c = runPipeline(p8, ctx);
    CHECK(c.ok());
    CHECK(keys(c.value().layer("lead")->notes) != keys(a.value().layer("lead")->notes));

    // Direct equivalence: the generate stage equals the strategy run on its own with the documented stream.
    const auto& reg = GeneratorRegistry::builtin();
    auto info = reg.info("contour_arch");
    CHECK(info.ok());
    StrategyInput in = catalogFixtureInput(info.value());
    in.ctx = ctx; in.role = TrackRole::Lead; in.startBar = 0; in.bars = 8; in.low = 60; in.high = 84;
    auto direct = reg.run("contour_arch", in, RandomStream(7).substream("pipeline:lead"));
    CHECK(direct.ok());
    CHECK(keys(direct.value()) == keys(a.value().layer("lead")->notes));

    // Provenance: stage order, strategy version, stream names, counts and fingerprints recomputed independently.
    const auto& rec = a.value().records;
    const char* order[] = {"lead", "lead_dev", "bass", "drums", "both_leads"};
    std::string concat;
    for (std::size_t i = 0; i < 5; ++i) {
        CHECK(rec[i].stage == order[i]);
        const auto* layer = a.value().layer(rec[i].stage);
        CHECK(layer);
        CHECK(rec[i].notesOut == layer->notes.size());
        CHECK(rec[i].fingerprint == catalogFingerprint(layer->notes));
        concat += rec[i].stage + ":" + rec[i].fingerprint + ";";
    }
    CHECK(a.value().fingerprint == sha256Hex(concat));
    CHECK(rec[0].op == "generate" && rec[0].strategy == "contour_arch" && rec[0].strategyVersion == info.value().version);
    CHECK(rec[0].stream == "pipeline:lead/contour_arch");
    for (const auto& prm : info.value().params) CHECK(rec[0].params.count(prm.name) == 1);  // defaults resolved
    CHECK(rec[1].op == "transform" && rec[1].inputs == std::vector<std::string>{"lead"} && rec[1].notesIn == rec[0].notesOut);
    CHECK(rec[1].stream == "pipeline:lead_dev");
    CHECK(rec[1].note.find("invert") < rec[1].note.find("retrograde"));  // declared order recorded
    CHECK(rec[3].strategy == "drums_rock" && a.value().layer("drums")->type == LayerType::Percussion);
    CHECK(rec[4].notesOut == rec[0].notesOut + rec[1].notesOut);
    CHECK(rec[2].notesOut + rec[2].skipped > 0);

    // Stream locality: inserting an unrelated generate stage first changes no other layer.
    Pipeline px = p.value();
    PipelineStage extra;
    extra.id = "extra"; extra.op = "generate"; extra.strategy = "contour_wave"; extra.role = TrackRole::Lead;
    px.stages.insert(px.stages.begin(), extra);
    auto d = runPipeline(px, ctx);
    CHECK(d.ok());
    for (const auto& l : a.value().layers) CHECK(keys(d.value().layer(l.id)->notes) == keys(l.notes));
    std::printf("determinism/provenance: %zu stages, fingerprint %s\n", rec.size(), a.value().fingerprint.c_str());
    return 0;
}

int transformOracles() {
    // Hand-computed expected notes.
    auto r = T(four(), tf("retrograde"));
    CHECK(r.ok() && keys(r.value()) == keys({mk(0, 480, 67, 70), mk(720, 240, 69, 100), mk(960, 480, 65, 90), mk(1440, 480, 62, 80)}));
    r = T(four(), tf("invert", {{"axis", 64}}));
    CHECK(r.ok() && keys(r.value()) == keys({mk(0, 480, 66, 80), mk(480, 480, 63, 90), mk(960, 240, 59, 100), mk(1440, 480, 61, 70)}));
    r = T(four(), tf("augment", {{"factor", 2}}));
    CHECK(r.ok() && keys(r.value()) == keys({mk(0, 960, 62, 80), mk(960, 960, 65, 90), mk(1920, 480, 69, 100), mk(2880, 960, 67, 70)}));
    r = T(four(), tf("transpose_degrees", {{"steps", 1}}));  // D natural minor: D->E, F->G, A->Bb, G->A
    CHECK(r.ok() && keys(r.value()) == keys({mk(0, 480, 64, 80), mk(480, 480, 67, 90), mk(960, 240, 70, 100), mk(1440, 480, 69, 70)}));
    r = T(four(), tf("snap_chord"));  // Dm: G (67) is equidistant from F and A; ties resolve downward
    CHECK(r.ok() && keys(r.value()) == keys({mk(0, 480, 62, 80), mk(480, 480, 65, 90), mk(960, 240, 69, 100), mk(1440, 480, 65, 70)}));
    r = T(four(), tf("velocity", {{"scale", 1.5}, {"offset", -10}}));
    CHECK(r.ok() && keys(r.value()) == keys({mk(0, 480, 62, 110), mk(480, 480, 65, 125), mk(960, 240, 69, 127), mk(1440, 480, 67, 95)}));
    r = T({mk(250, 100, 60, 90), mk(230, 100, 64, 90)}, tf("quantize", {{"grid", 480}}));
    CHECK(r.ok() && keys(r.value()) == keys({mk(0, 100, 64, 90), mk(480, 100, 60, 90)}));
    r = T(four(), tf("double_octave", {{"octaves", -1}}));
    CHECK(r.ok() && r.value().size() == 8 && r.value()[0].pitch == 50 && r.value()[1].pitch == 62);
    r = T(four(), tf("sequence", {{"interval", 2}, {"repetitions", 1}}));
    CHECK(r.ok() && r.value().size() == 8 && keys(r.value())[4] == Key(1920, 480, 64, 80));
    r = T(four(), tf("articulation", {}, "staccato"));
    CHECK(r.ok());
    for (const auto& n : r.value()) CHECK(n.articulation == Articulation::Staccato);
    r = T(four(), tf("groove", {{"amount", 0.0}}, "swing_8th"));
    CHECK(r.ok() && keys(r.value()) == keys(four()));

    // Identities.
    CHECK(keys(chain(four(), {}).value()) == keys(four()));
    CHECK(keys(chain(four(), {tf("retrograde"), tf("retrograde")}).value()) == keys(four()));
    CHECK(keys(chain(four(), {tf("invert", {{"axis", 66}}), tf("invert", {{"axis", 66}})}).value()) == keys(four()));
    CHECK(keys(chain(four(), {tf("transpose", {{"semitones", 7}}), tf("transpose", {{"semitones", -7}})}).value()) == keys(four()));
    CHECK(keys(chain(four(), {tf("augment", {{"factor", 3}}), tf("diminish", {{"factor", 3}})}).value()) == keys(four()));
    CHECK(keys(chain(four(), {tf("velocity", {{"scale", 1}, {"offset", 0}})}).value()) == keys(four()));
    CHECK(keys(chain(four(), {tf("quantize", {{"grid", 240}})}).value()) == keys(four()));
    CHECK(keys(chain(four(), {tf("transpose_degrees", {{"steps", 3}}), tf("transpose_degrees", {{"steps", -3}})}).value()) == keys(four()));

    // Order sensitivity: [transpose +12, clamp 60..72] folds back; [clamp, transpose +12] does not.
    auto tc = chain(four(), {tf("transpose", {{"semitones", 12}}), tf("clamp_range", {{"low", 60}, {"high", 72}})});
    auto ct = chain(four(), {tf("clamp_range", {{"low", 60}, {"high", 72}}), tf("transpose", {{"semitones", 12}})});
    CHECK(tc.ok() && ct.ok());
    CHECK(keys(tc.value()) == keys(four()));
    CHECK(keys(ct.value()) == keys({mk(0, 480, 74, 80), mk(480, 480, 77, 90), mk(960, 240, 81, 100), mk(1440, 480, 79, 70)}));
    // Retrograde and diminution do not commute (hand-computed both ways).
    auto rd = chain(four(), {tf("retrograde"), tf("diminish", {{"factor", 2}})});
    auto dr = chain(four(), {tf("diminish", {{"factor", 2}}), tf("retrograde")});
    CHECK(rd.ok() && dr.ok());
    CHECK(keys(rd.value()) == keys({mk(0, 240, 67, 70), mk(360, 120, 69, 100), mk(480, 240, 65, 90), mk(720, 240, 62, 80)}));
    CHECK(keys(dr.value()) == keys({mk(960, 240, 67, 70), mk(1320, 120, 69, 100), mk(1440, 240, 65, 90), mk(1680, 240, 62, 80)}));
    // Augmenting past the region end and then reversing leaves the timeline: typed error, not a crash.
    CHECK_CODE(chain(four(), {tf("augment", {{"factor", 2}}), tf("retrograde")}), "pipeline.time_out_of_range");

    // Typed failures.
    CHECK_CODE(T({mk(0, 480, 100, 90)}, tf("transpose", {{"semitones", 48}})), "pipeline.pitch_out_of_range");  // 148
    CHECK_CODE(T(four(), tf("invert", {{"axis", 0}})), "pipeline.pitch_out_of_range");
    CHECK_CODE(T({mk(0, 3, 60, 90)}, tf("diminish", {{"factor", 4}})), "pipeline.bad_param");
    CHECK_CODE(T(four(), tf("transpose", {{"semitones", 2}}), LayerType::Percussion), "pipeline.type_mismatch");
    CHECK_CODE(T(four(), tf("groove", {{"amount", 0.5}}, "no_such_groove")), "pipeline.bad_param");
    CHECK_CODE(T(four(), tf("no_such_transform")), "pipeline.unknown_transform");
    CHECK(T(four(), tf("retrograde"), LayerType::Percussion).ok());  // timing transforms accept percussion
    std::printf("transform oracles: ok\n");
    return 0;
}

int conditioning() {
    const Context ctx = catalogFixtureContext();
    // Follow: hand oracle over one bar, every 2 beats: onsets 0 and 960 selected; Dm chord tones below 62 and 69 in 28..55.
    auto f = followLayer(four(), ctx, 0, 1, 28, 55, 2);
    CHECK(f.ok());
    CHECK(keys(f.value().notes) == keys({mk(0, 960, 53, 80), mk(960, 960, 53, 100)}));
    CHECK(f.value().skipped == 0);
    auto none = followLayer({mk(0, 480, 29, 80)}, ctx, 0, 1, 28, 55, 1);  // only 28 (E) lies below 29 in range: not a Dm tone
    CHECK(none.ok() && none.value().notes.empty() && none.value().skipped == 1);

    auto p = parsePipelineText(fixture("melody_bass.json"));
    auto res = runPipeline(p.value(), ctx);
    CHECK(res.ok());
    const auto& lead = res.value().layer("lead")->notes;
    const auto& bass = res.value().layer("bass")->notes;
    CHECK(!bass.empty());
    std::map<Tick, int> top;
    for (const auto& n : lead) top[n.start] = std::max(top.count(n.start) ? top[n.start] : 0, n.pitch);
    for (const auto& n : bass) {
        CHECK(top.count(n.start) == 1);           // subset of source onsets
        CHECK(n.pitch >= 28 && n.pitch <= 55);    // range
        CHECK(n.pitch < top[n.start]);            // below the source
        const ChordEvent* ch = ctx.chordAt(n.start);
        CHECK(ch && std::find(ch->pitchClasses.begin(), ch->pitchClasses.end(), n.pitch % 12) != ch->pitchClasses.end());
    }

    // rhythm_pitch: timing of the rhythm layer, pitch sequence of the pitch layer cycled (multiset per note).
    auto rp = parsePipelineText(fixture("rhythm_pitch.json"));
    CHECK(rp.ok());
    auto rr = runPipeline(rp.value(), ctx);
    CHECK(rr.ok());
    const auto& rhythm = rr.value().layer("groove")->notes;
    const auto& tune = rr.value().layer("tune")->notes;
    const auto& riff = rr.value().layer("riff")->notes;
    CHECK(!rhythm.empty() && !tune.empty() && riff.size() == rhythm.size());
    std::vector<Key> expect;
    for (std::size_t i = 0; i < rhythm.size(); ++i) expect.emplace_back(rhythm[i].start, rhythm[i].duration, tune[i % tune.size()].pitch, rhythm[i].velocity);
    CHECK(sortedKeys(expect) == sortedKeys(keys(riff)));
    CHECK(rr.value().layer("riff")->type == LayerType::Pitched);
    for (const auto& n : rr.value().layer("riff_shaped")->notes) CHECK(n.articulation == Articulation::Staccato);
    std::printf("conditioning: %zu bass notes, %zu riff notes\n", bass.size(), riff.size());
    return 0;
}

Composition applyFixture() {
    Composition c;
    const Context ctx = catalogFixtureContext();
    c.timeMap = ctx.timeMap;
    c.key = ctx.key;
    c.chords = ctx.chords;
    c.sections = {{"a", "verse", 0, 16, 0.5, 0.5, false}};
    Track lead; lead.id = c.allocateId(); lead.role = TrackRole::Lead; lead.name = "Lead";
    for (int bar = 0; bar < 16; ++bar) {
        Note n = mk(bar * 1920, 960, 70, 90);
        n.id = c.allocateId();
        n.locked = bar == 3;  // a locked note inside the region
        lead.notes.push_back(n);
    }
    Track bass; bass.id = c.allocateId(); bass.role = TrackRole::Bass; bass.name = "Bass"; bass.channel = 1; bass.locked = true;
    Note bn = mk(0, 1920, 38, 90); bn.id = c.allocateId(); bass.notes.push_back(bn);
    c.tracks = {lead, bass};
    return c;
}

int applyChecks() {
    const Context ctx = catalogFixtureContext();
    auto p = parsePipelineText(fixture("melody_bass.json"));
    CHECK(p.ok());
    auto res = runPipeline(p.value(), ctx);
    CHECK(res.ok());

    // Locked bass track: refused, composition unchanged (the lead output before it is rolled back too).
    Composition c = applyFixture();
    const std::string before = toJson(c).dump();
    CHECK_CODE(applyPipeline(c, p.value(), res.value()), "pipeline.locked_track");
    CHECK(toJson(c).dump() == before);

    // Without the bass output: lead replaced in bars 0..7 except the locked note; drums track created.
    Pipeline q = p.value();
    q.outputs.erase(q.outputs.begin() + 1);
    auto rep = applyPipeline(c, q, res.value());
    CHECK(rep.ok());
    CHECK(rep.value().outputs.size() == 2 && !rep.value().outputs[0].created && rep.value().outputs[1].created);
    const Composition orig = applyFixture();
    const Tick E = c.timeMap.barToTick(8);
    const Track& lead = c.tracks[0];
    const Track& lead0 = orig.tracks[0];
    std::vector<Note> keptOrig, keptNow;
    for (const auto& n : lead0.notes) if (n.locked || n.start >= E) keptOrig.push_back(n);
    for (const auto& n : lead.notes) if (n.locked || n.start >= E) keptNow.push_back(n);
    CHECK(keptOrig == keptNow);  // byte-identical (ids included)
    std::size_t regionNew = 0;
    for (const auto& n : lead.notes) if (!n.locked && n.start < E) { ++regionNew; CHECK(n.end() <= E && n.id >= orig.nextId); }
    std::size_t inRegion = 0;
    for (const auto& n : res.value().layer("lead_dev")->notes) if (n.start >= 0 && n.start < E) ++inRegion;
    CHECK(regionNew == inRegion);
    CHECK(rep.value().outputs[0].added == inRegion && rep.value().outputs[0].removed == 7);
    CHECK(c.tracks[1] == orig.tracks[1]);  // locked bass untouched
    CHECK(c.chords == orig.chords && c.sections == orig.sections && c.timeMap.ppq() == orig.timeMap.ppq());
    CHECK(c.tracks.size() == 3 && c.tracks[2].role == TrackRole::Drums && c.tracks[2].channel == kPercussionChannel);

    // Type mismatch on apply: a percussion layer bound to a pitched role.
    Composition c2 = applyFixture();
    Pipeline bad = p.value();
    bad.outputs = {{"drums", TrackRole::Lead, 0}};
    CHECK_CODE(validatePipeline(bad), "pipeline.type_mismatch");
    bad.outputs = {{"lead_dev", TrackRole::Lead, 999}};
    CHECK_CODE(applyPipeline(c2, bad, res.value()), "pipeline.unknown_track");
    CHECK(toJson(c2).dump() == toJson(applyFixture()).dump());
    std::printf("apply: %zu region notes written, locks preserved\n", regionNew);
    return 0;
}

int negatives() {
    const std::string head = R"("schema":"midigenesis.pipeline","version":1,"seed":1,"startBar":0,"bars":4,)";
    const std::string gen = R"({"id":"a","op":"generate","strategy":"contour_arch","role":"lead"})";
    auto doc = [&](const std::string& stages, const std::string& outputs = "[]") { return "{" + head + "\"stages\":" + stages + ",\"outputs\":" + outputs + "}"; };
    std::string many = "[";
    for (int i = 0; i < 33; ++i) many += (i ? "," : "") + std::string(R"({"id":"s)") + std::to_string(i) + R"(","op":"generate","strategy":"contour_arch"})";
    many += "]";
    std::string manyT = R"([)" + gen + R"(,{"id":"b","op":"transform","input":"a","transforms":[)";
    for (int i = 0; i < 9; ++i) manyT += (i ? "," : "") + std::string(R"({"name":"retrograde"})");
    manyT += "]}]";
    const std::vector<std::pair<std::string, std::string>> cases = {
        {"{not json", "pipeline.bad_json"},
        {R"({"schema":"other","version":1,"stages":[]})", "pipeline.bad_schema"},
        {R"({"schema":"midigenesis.pipeline","version":2,"stages":[]})", "pipeline.bad_version"},
        {doc("[]"), "pipeline.empty"},
        {doc(many), "pipeline.too_many_stages"},
        {"{" + std::string(R"("schema":"midigenesis.pipeline","version":1,"bars":65,"stages":)") + "[" + gen + "]}", "pipeline.bad_region"},
        {doc("[" + gen + "," + gen + "]"), "pipeline.duplicate_layer"},
        {fixture("bad_forward_ref.json"), "pipeline.unknown_layer"},
        {doc(R"([{"id":"a","op":"explode"}])"), "pipeline.unknown_op"},
        {doc(R"([{"id":"a","op":"generate","strategy":"no_such_strategy"}])"), "pipeline.unknown_strategy"},
        {doc(R"([{"id":"a","op":"generate","strategy":"contour_arch","role":"drums"}])"), "pipeline.role_mismatch"},
        {doc(R"([{"id":"a","op":"generate","strategy":"contour_arch","params":{"no_such_param":1}}])"), "pipeline.bad_param"},
        {doc(R"([{"id":"a","op":"generate","strategy":"contour_arch","low":90,"high":80}])"), "pipeline.bad_param"},
        {doc(manyT), "pipeline.too_many_transforms"},
        {doc("[" + gen + R"(,{"id":"b","op":"transform","input":"a","transforms":[{"name":"wobble"}]}])"), "pipeline.unknown_transform"},
        {doc("[" + gen + R"(,{"id":"b","op":"transform","input":"a","transforms":[{"name":"invert"}]}])"), "pipeline.bad_param"},
        {doc(R"([{"id":"d","op":"generate","strategy":"drums_rock","role":"drums"},{"id":"b","op":"transform","input":"d","transforms":[{"name":"transpose","semitones":2}]}])"), "pipeline.type_mismatch"},
        {doc(R"([{"id":"d","op":"generate","strategy":"drums_rock","role":"drums"},{"id":"b","op":"follow","input":"d"}])"), "pipeline.type_mismatch"},
        {doc(R"([{"id":"d","op":"generate","strategy":"drums_rock","role":"drums"},)" + gen + R"(,{"id":"m","op":"merge","inputs":["a","d"]}])"), "pipeline.type_mismatch"},
        {doc("[" + gen + "]", R"([{"layer":"zz","role":"lead"}])"), "pipeline.unknown_layer"},
        {doc(R"([{"id":"Bad Id","op":"generate","strategy":"contour_arch"}])"), "pipeline.bad_id"},
        {doc("[" + gen + R"(,{"id":"b","op":"transform","input":"a","transforms":[{"name":"sequence","interval":0,"repetitions":17}]}])"), "pipeline.bad_param"},
        {doc("[" + gen + R"(,{"id":"b","op":"transform","input":"a","transforms":[{"name":"retrograde","extra":1}]}])"), "pipeline.bad_param"},
    };
    int n = 0;
    for (const auto& [text, code] : cases) {
        auto p = parsePipelineText(text);
        Status st = p.ok() ? validatePipeline(p.value()) : Status(p.error());
        if (st.ok() || st.error().code != code) {
            std::fprintf(stderr, "negative %d: expected %s got %s\n", n, code.c_str(), st.ok() ? "ok" : st.error().code.c_str());
            return 1;
        }
        if (p.ok()) CHECK(!runPipeline(p.value(), catalogFixtureContext()).ok());  // run validates too
        CHECK(st.error().message.size() > 0);
        ++n;
    }
    // Run-time bound: 16 repetitions of a sequence over a dense layer exceed the note cap.
    auto big = parsePipelineText(doc(R"([{"id":"a","op":"generate","strategy":"drums_rock","role":"drums"},{"id":"b","op":"transform","input":"a","transforms":[{"name":"retrograde"},{"name":"augment","factor":1}]}])"));
    CHECK_CODE(big.ok() ? validatePipeline(big.value()) : Status(big.error()), "pipeline.bad_param");  // factor 1 is not allowed
    auto dense = parsePipelineText(doc(R"([{"id":"a","op":"generate","strategy":"contour_arch","params":{}},{"id":"b","op":"transform","input":"a","transforms":[{"name":"double_octave","octaves":1},{"name":"sequence","interval":0,"repetitions":16},{"name":"sequence","interval":0,"repetitions":16}]}])"));
    CHECK(dense.ok() && validatePipeline(dense.value()).ok());
    auto dr = runPipeline(dense.value(), catalogFixtureContext());
    CHECK_CODE(dr, "pipeline.too_many_notes");
    CHECK(dr.error().message.find("'b'") != std::string::npos);  // names the stage
    std::printf("negatives: %d typed errors\n", n + 2);
    return 0;
}
int edgeCases() {
    // A strategy that returns a typed error: stage_failed naming the stage and the strategy's own code.
    GeneratorRegistry reg;
    StrategyInfo info;
    info.id = "always_fails"; info.name = "Always fails"; info.category = "test"; info.roles = {TrackRole::Lead};
    info.description = "test strategy"; info.provenance = "test fixture (MG-254)";
    CHECK(reg.add(info, [](const StrategyInput&, RandomStream&) { return Result<std::vector<Note>>::fail("test.boom", "boom"); }).ok());
    Pipeline p;
    p.bars = 2;
    PipelineStage s;
    s.id = "x"; s.op = "generate"; s.strategy = "always_fails";
    p.stages = {s};
    auto res = runPipeline(p, catalogFixtureContext(), reg);
    CHECK_CODE(res, "pipeline.stage_failed");
    CHECK(res.error().message.find("'x'") != std::string::npos && res.error().message.find("test.boom") != std::string::npos);
    CHECK(reg.setEnabled("always_fails", false).ok());
    CHECK_CODE(validatePipeline(p, reg), "pipeline.disabled_strategy");

    // A region beyond the composition's current length: notes land there, nothing earlier changes; without
    // harmony at those bars the follow stage falls back to the tonic triad and says so.
    auto mb = parsePipelineText(fixture("melody_bass.json"));
    CHECK(mb.ok());
    Pipeline far = mb.value();
    far.startBar = 20;
    far.bars = 4;
    far.outputs.erase(far.outputs.begin() + 1);  // the bass track of the fixture is locked
    Composition c = applyFixture();
    const Context ctx = contextFromComposition(c);
    auto r = runPipeline(far, ctx);
    CHECK(r.ok());
    CHECK(r.value().records[2].note.find("tonic triad") != std::string::npos);
    const Composition before = c;
    auto rep = applyPipeline(c, far, r.value());
    CHECK(rep.ok());
    const Tick S = c.timeMap.barToTick(20), E = c.timeMap.barToTick(24);
    std::size_t kept = 0, added = 0;
    for (const auto& n : c.tracks[0].notes) {
        if (n.start < S) { CHECK(std::find(before.tracks[0].notes.begin(), before.tracks[0].notes.end(), n) != before.tracks[0].notes.end()); ++kept; }
        else { CHECK(n.start < E && n.end() <= E); ++added; }
    }
    CHECK(kept == before.tracks[0].notes.size() && added == rep.value().outputs[0].added && added > 0);
    CHECK(c.endTick() > before.endTick());
    std::printf("edge cases: stage_failed, disabled, far region (%zu notes at bars 20-23)\n", added);
    return 0;
}
}  // namespace

MG_TEST_MAIN(pipeline_core_check) {
    try {
        if (determinismAndProvenance()) return 1;
        if (transformOracles()) return 1;
        if (conditioning()) return 1;
        if (applyChecks()) return 1;
        if (negatives()) return 1;
        if (edgeCases()) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::printf("pipeline_check: OK\n");
    return 0;
}
