// MG-2288 (extends MG-037) backlog.r8_015.ac01: a motif under the baseline and the project Markov model, planted songs
// built in code, offline. The expected scores are computed here from the formula (spec FR-004, its clarifications and
// edge cases), not by the product's scorer:
//   - order-1 counts: in each training run, interval k (k >= 1) after interval k - 1; the unigram sums every counted next;
//   - the vocabulary: every interval in a counted pair of either model, plus the motif's own;
//   - P = (count + 1) / (total + |vocabulary|); the first interval by the unigram, the others by the previous interval;
//   - seen: the first when the unigram has it, the others when their context was counted.
// Cases: `steps` (seconds) is closer to the baseline, `leaps` (fourths and fifths) closer to the project; a one-note motif
// has no_intervals; a motif without tagged notes reads its degrees; a song without motifs gives the `melody` row with
// project null (no_motif); one interval outside the motif gives project_too_short.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/analysis/markov_compare.h"
#include "midigenesis/generators/generators.h"

using namespace mg;

namespace {

int g_failures = 0;
void expect(bool cond, const std::string& what) {
    if (!cond) {
        std::fprintf(stderr, "FAIL %s\n", what.c_str());
        ++g_failures;
    }
}
double round6(double v) { return std::round(v * 1e6) / 1e6; }
bool near6(double a, double b) { return std::fabs(a - b) < 5e-7; }

struct RefModel {
    std::map<int, std::map<int, int>> pairs;  // previous interval -> next interval -> count
    std::map<int, int> unigram;
    std::set<int> known;
};
std::vector<int> intervals(const std::vector<int>& p) {
    std::vector<int> iv;
    for (std::size_t i = 1; i < p.size(); ++i) iv.push_back(p[i] - p[i - 1]);
    return iv;
}
RefModel train(const std::vector<std::vector<int>>& runs) {
    RefModel m;
    for (const auto& run : runs) {
        const auto iv = intervals(run);
        for (std::size_t k = 1; k < iv.size(); ++k) {
            ++m.pairs[iv[k - 1]][iv[k]];
            ++m.unigram[iv[k]];
            m.known.insert(iv[k - 1]);
            m.known.insert(iv[k]);
        }
    }
    return m;
}
struct RefScore { double mean = 0, seen = 0; };
RefScore score(const RefModel& m, const std::vector<int>& iv, std::size_t vocabulary) {
    double sum = 0;
    int seen = 0;
    for (std::size_t k = 0; k < iv.size(); ++k) {
        const std::map<int, int>* dist = nullptr;
        if (k == 0) {
            dist = &m.unigram;
            seen += m.unigram.count(iv[0]) ? 1 : 0;
        } else if (auto it = m.pairs.find(iv[k - 1]); it != m.pairs.end()) {
            dist = &it->second;
            ++seen;
        }
        double total = 0, hit = 0;
        if (dist) {
            for (const auto& [x, n] : *dist) total += n;
            if (auto h = dist->find(iv[k]); h != dist->end()) hit = h->second;
        }
        sum += std::log2((hit + 1) / (total + double(vocabulary)));
    }
    return {sum / double(iv.size()), double(seen) / double(iv.size())};
}

Note note(Tick start, int pitch, const std::string& motif = {}) {
    Note n;
    n.start = start;
    n.duration = 240;
    n.pitch = pitch;
    n.motifId = motif;
    return n;
}
// A Lead track of the given pitch runs, each a pair (motif id or "", pitches), one note every 240 ticks.
Composition song(const std::vector<std::pair<std::string, std::vector<int>>>& parts, const std::vector<MotifDef>& motifs) {
    Composition c;
    c.motifs = motifs;
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    Tick at = 0;
    for (const auto& [id, pitches] : parts)
        for (int p : pitches) {
            t.notes.push_back(note(at, p, id));
            t.notes.back().id = c.allocateId();
            at += 240;
        }
    c.tracks.push_back(t);
    return c;
}
MotifDef motif(const std::string& id, std::vector<int> degrees = {}) {
    MotifDef m;
    m.id = id;
    m.degrees = std::move(degrees);
    return m;
}
const Json* row(const Json& j, const std::string& id) {
    for (const auto& r : j["rows"].asArray())
        if (r["id"].asString() == id) return &r;
    return nullptr;
}
// Checks one scored row against the reference: the motif's intervals under the baseline and the project runs.
void checkRow(const Json& j, const std::string& id, const std::vector<int>& motifPitches, const std::vector<std::vector<int>>& projectRuns,
              const std::string& closer) {
    const Json* r = row(j, id);
    expect(r != nullptr, id + ": row present");
    if (!r) return;
    const auto iv = intervals(motifPitches);
    std::vector<std::vector<int>> corpus;
    for (const auto& s : gen::markovBaselineCorpus()) corpus.push_back(s.pitches);
    const RefModel base = train(corpus), project = train(projectRuns);
    std::set<int> vocabulary(iv.begin(), iv.end());
    vocabulary.insert(base.known.begin(), base.known.end());
    vocabulary.insert(project.known.begin(), project.known.end());
    const auto b = score(base, iv, vocabulary.size()), p = score(project, iv, vocabulary.size());
    const auto& got = (*r)["intervals"].asArray();
    expect(got.size() == iv.size(), id + ": interval count " + std::to_string(got.size()) + ", expected " + std::to_string(iv.size()));
    for (std::size_t k = 0; k < got.size() && k < iv.size(); ++k) expect(got[k].asInt() == iv[k], id + ": interval " + std::to_string(k));
    expect(near6((*r)["baseline"]["mean_log2"].asDouble(99), round6(b.mean)), id + ": baseline mean " + (*r)["baseline"].dump() + ", expected " + std::to_string(round6(b.mean)));
    expect(near6((*r)["baseline"]["seen_share"].asDouble(99), round6(b.seen)), id + ": baseline seen share");
    expect(near6((*r)["project"]["mean_log2"].asDouble(99), round6(p.mean)), id + ": project mean " + (*r)["project"].dump() + ", expected " + std::to_string(round6(p.mean)));
    expect(near6((*r)["project"]["seen_share"].asDouble(99), round6(p.seen)), id + ": project seen share");
    expect((*r)["closer_to"].asString() == closer, id + ": closer_to " + (*r)["closer_to"].dump() + ", expected " + closer);
    expect((*r)["source"].asString() == "notes", id + ": source notes");
    expect((*r)["reason"].isNull() && (*r)["project_reason"].isNull(), id + ": no reasons");
}

}  // namespace

MG_TEST_MAIN(mg2288_markov_compare_check) {
    const std::vector<int> steps = {60, 62, 64, 65, 67}, leaps = {60, 65, 72, 65};
    const std::vector<int> u1 = {60, 65, 72, 67, 60, 65, 72}, u2 = {67, 60, 67, 72, 65, 60, 65};
    {  // the planted song: steps, leaps outside the motifs, the leaps motif, more leaps
        const auto c = song({{"steps", steps}, {"", u1}, {"leaps", leaps}, {"", u2}}, {motif("steps"), motif("leaps")});
        const Json j = analysis::toJson(analysis::markovMotifComparison(c));
        expect(j["order"].asInt() == 1, "order 1");
        expect(j["baseline"]["sequences"].asInt() == 5, "baseline sequences 5");
        int baseIntervals = 0;
        for (const auto& s : gen::markovBaselineCorpus()) baseIntervals += int(s.pitches.size()) - 1;
        expect(j["baseline"]["intervals"].asInt() == baseIntervals, "baseline intervals");
        const auto& rows = j["rows"].asArray();
        expect(rows.size() == 2 && rows[0]["id"].asString() == "steps" && rows[1]["id"].asString() == "leaps", "two rows in plan order");
        std::vector<int> rest = u1;  // the line without the steps motif: one run
        rest.insert(rest.end(), leaps.begin(), leaps.end());
        rest.insert(rest.end(), u2.begin(), u2.end());
        checkRow(j, "steps", steps, {rest}, "baseline");
        std::vector<int> before = steps;  // the line without the leaps motif: two runs, split at the left-out notes
        before.insert(before.end(), u1.begin(), u1.end());
        checkRow(j, "leaps", leaps, {before, u2}, "project");
    }
    {  // a one-note motif has no intervals; a motif without tagged notes reads its degrees from the key's tonic
        const auto c = song({{"one", {64}}, {"", u1}, {"", u2}}, {motif("one"), motif("arp", {0, 2, 4})});
        const Json j = analysis::toJson(analysis::markovMotifComparison(c));
        const Json* one = row(j, "one");
        expect(one && (*one)["reason"].asString() == "no_intervals" && (*one)["baseline"].isNull() && (*one)["project"].isNull() &&
                   (*one)["closer_to"].isNull(),
               "one-note motif: no_intervals, no scores");
        const Json* arp = row(j, "arp");
        expect(arp && (*arp)["source"].asString() == "degrees", "motif without notes: source degrees");
        expect(arp && (*arp)["intervals"].asArray().size() == 2 && (*arp)["intervals"].asArray()[0].asInt() == 4 &&
                   (*arp)["intervals"].asArray()[1].asInt() == 3,
               "degrees 0 2 4 in C major: intervals 4 3");
    }
    {  // no motif: one melody row, baseline only
        const auto c = song({{"", u1}}, {});
        const Json j = analysis::toJson(analysis::markovMotifComparison(c));
        const auto& rows = j["rows"].asArray();
        expect(rows.size() == 1 && rows[0]["id"].asString() == "melody" && rows[0]["source"].asString() == "melody", "one melody row");
        expect(!rows.empty() && rows[0]["project"].isNull() && rows[0]["project_reason"].asString() == "no_motif" &&
                   rows[0]["closer_to"].isNull() && rows[0]["baseline"].isObject(),
               "melody row: project null, no_motif");
    }
    {  // one interval outside the motif: project_too_short
        const auto c = song({{"steps", steps}, {"", {60, 65}}}, {motif("steps")});
        const Json j = analysis::toJson(analysis::markovMotifComparison(c));
        const Json* r = row(j, "steps");
        expect(r && (*r)["project"].isNull() && (*r)["project_reason"].asString() == "project_too_short" && (*r)["closer_to"].isNull() &&
                   (*r)["baseline"].isObject(),
               "short project: project null, project_too_short");
    }
    if (g_failures) {
        std::fprintf(stderr, "mg2288_markov_compare_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("mg2288_markov_compare_check: OK\n");
    return 0;
}
