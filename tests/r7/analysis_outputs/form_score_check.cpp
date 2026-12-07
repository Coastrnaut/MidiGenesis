// MG-920 core.r7_form_score: the core port of E02's notes-only segmentation and form score, and the SMF view with
// smf.py semantics, on hand-built SMF bytes with hand-computed expectations (T1: constants written here, no round
// trip through the code under test). Cases:
//  - two-part song (8 bars, channel 0 then channel 1): novelty peak 0.5 at bar 4 -> boundaries [0, 4], labels [0, 1];
//    target AB and BA score 1, AA scores 0.5 (count only), AABA scores 0;
//  - AABA song (16 bars, A on channel 0, B on channel 1): equal peaks at 8 and 12 -> [0, 8, 12], labels [0, 1, 0];
//    target ABA scores 1, AABA scores 0 (the flat/unfaithful floor: both checks fail);
//  - 3 bars -> one segment [0] labelled [0]; no note -> no bar, empty boundaries and labels;
//  - reader: running status with velocity-0 note-ons as offs, an unmatched note-on dropped, a non-MTrk chunk skipped,
//    a 3/4 time signature (bar 288 ticks at ppq 96), a not-SMF file and a truncated event refused;
//  - CPython 3.12 sum: ten times 0.1 sums to exactly 1.0 (plain addition gives 0.9999999999999999).
// Usage: r7_form_score_check. Prints "r7_form_score_check: OK". Offline; reads no file.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/py_sum.h"
#include "midigenesis/analysis/smf_view.h"
#include "midigenesis/analysis/structure_adherence.h"

namespace {

using namespace mg::analysis;

int g_fail = 0;
void expect(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++g_fail;
    }
}

std::string be(unsigned long long v, int n) {
    std::string s;
    for (int k = n - 1; k >= 0; --k) s += static_cast<char>((v >> (8 * k)) & 0xFF);
    return s;
}
std::string vl(unsigned long long v) {
    std::string s(1, static_cast<char>(v & 0x7F));
    while (v > 0x7F) {
        v >>= 7;
        s.insert(s.begin(), static_cast<char>((v & 0x7F) | 0x80));
    }
    return s;
}
std::string chunk(const std::string& id, const std::string& body) { return id + be(body.size(), 4) + body; }
std::string header(int ntrk, int ppq) { return chunk("MThd", be(1, 2) + be(static_cast<unsigned>(ntrk), 2) + be(static_cast<unsigned>(ppq), 2)); }

struct Ev {
    long long tick;
    std::string bytes;
};
std::string track(std::vector<Ev> evs) {
    std::string body;
    long long last = 0;
    for (const auto& e : evs) {
        body += vl(static_cast<unsigned long long>(e.tick - last)) + e.bytes;
        last = e.tick;
    }
    body += vl(0) + std::string("\xFF\x2F\x00", 3);
    return chunk("MTrk", body);
}
std::string on(int ch, int p, int v) { return std::string{static_cast<char>(0x90 | ch), static_cast<char>(p), static_cast<char>(v)}; }
std::string off(int ch, int p) { return std::string{static_cast<char>(0x80 | ch), static_cast<char>(p), 0}; }

// One note per bar at the bar start (ppq 96, 4/4 -> bar 384), channel per bar from `chans`.
std::string barsSong(const std::vector<int>& chans) {
    std::vector<Ev> evs;
    for (std::size_t b = 0; b < chans.size(); ++b) {
        const long long t = static_cast<long long>(b) * 384;
        evs.push_back({t, on(chans[b], 60, 90)});
        evs.push_back({t + 96, off(chans[b], 60)});
    }
    return header(1, 96) + track(evs);
}

FormSegmentation segOf(const std::string& bytes) {
    auto v = smfview::readSmf(bytes);
    if (!v) {
        std::fprintf(stderr, "FAIL: read: %s\n", v.error().message.c_str());
        ++g_fail;
        return {};
    }
    return formSegment(formBarVectors(v.value()));
}

double scoreOf(const std::vector<int>& labels, const std::vector<std::string>& target) { return formScore(labels, formCanon(target)).score; }

}  // namespace

MG_TEST_MAIN(r7_form_score_check) {
    // ---- two-part song ----
    const auto two = segOf(barsSong({0, 0, 0, 0, 1, 1, 1, 1}));
    expect(two.bars == 8, "two-part: 8 bars");
    expect(two.starts == std::vector<int>({0, 4}), "two-part: boundaries [0, 4]");
    expect(two.labels == std::vector<int>({0, 1}), "two-part: labels [0, 1]");
    expect(scoreOf(two.labels, {"A", "B"}) == 1.0, "two-part: AB scores 1");
    expect(scoreOf(two.labels, {"B", "A"}) == 1.0, "two-part: BA scores 1 (canonical order)");
    expect(scoreOf(two.labels, {"A", "A"}) == 0.5, "two-part: AA scores 0.5 (count only)");
    expect(scoreOf(two.labels, {"A", "A", "B", "A"}) == 0.0, "two-part: AABA scores 0");
    expect(formScore(two.labels, formCanon(std::vector<std::string>{"A", "A"})).countOk, "two-part: AA count ok");
    expect(!formScore(two.labels, formCanon(std::vector<std::string>{"A", "A"})).orderOk, "two-part: AA order not ok");

    // ---- AABA song ----
    const auto aaba = segOf(barsSong({0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0}));
    expect(aaba.starts == std::vector<int>({0, 8, 12}), "aaba: boundaries [0, 8, 12]");
    expect(aaba.labels == std::vector<int>({0, 1, 0}), "aaba: labels [0, 1, 0]");
    expect(scoreOf(aaba.labels, {"verse", "chorus", "verse"}) == 1.0, "aaba: verse,chorus,verse scores 1");
    expect(scoreOf(aaba.labels, {"A", "A", "B", "A"}) == 0.0, "aaba: AABA scores 0 (both checks fail)");
    expect(scoreOf(aaba.labels, {}) == 0.0, "aaba: empty target scores 0");

    // ---- short and empty songs ----
    const auto three = segOf(barsSong({0, 1, 0}));
    expect(three.bars == 3 && three.starts == std::vector<int>({0}) && three.labels == std::vector<int>({0}), "3 bars: one segment");
    const auto none = segOf(header(1, 96) + track({}));
    expect(none.bars == 0 && none.starts.empty() && none.labels.empty(), "no note: empty segmentation");

    // ---- reader semantics ----
    {
        // running status, velocity-0 on as off, an unmatched on (pitch 64), a non-MTrk chunk before the track.
        std::string body;
        body += vl(0) + on(2, 60, 100);                         // status 0x92
        body += vl(48) + std::string{static_cast<char>(60), 0};  // running status: velocity 0 -> off
        body += vl(0) + std::string{static_cast<char>(62), 80};  // running status: on
        body += vl(0) + std::string{static_cast<char>(64), 70};  // on, never closed
        body += vl(96) + std::string{static_cast<char>(62), 0};  // off of 62
        body += vl(0) + std::string("\xFF\x58\x04\x03\x02\x18\x08", 7);  // 3/4 at tick 144
        body += vl(0) + std::string("\xFF\x2F\x00", 3);
        const std::string smf = header(1, 96) + chunk("XXXX", "junk") + chunk("MTrk", body);
        auto v = smfview::readSmf(smf);
        expect(v.ok(), "reader: parses");
        if (v.ok()) {
            const auto& n = v.value().notes;
            expect(n.size() == 2, "reader: two closed notes, the unmatched on dropped");
            if (n.size() == 2) {
                expect(n[0].onset == 0 && n[0].pitch == 60 && n[0].duration == 48 && n[0].velocity == 100 && n[0].channel == 2, "reader: note 60");
                expect(n[1].onset == 48 && n[1].pitch == 62 && n[1].duration == 96 && n[1].velocity == 80, "reader: note 62 via running status");
            }
            expect(v.value().metres.size() == 1 && v.value().metres[0].tick == 144 && v.value().metres[0].numerator == 3 &&
                       v.value().metres[0].denominator == 4,
                   "reader: 3/4 metre at tick 144");
            expect(smfview::barTicks(v.value()) == 288, "reader: bar of 3/4 at ppq 96 is 288 ticks");
            const auto bo = smfview::barOf(300, 96, v.value().metres);  // the 3/4 metre at 144 applies only from a bar start
            expect(bo.first == 0 && bo.second == 384, "reader: bar_of keeps 4/4 for the first bar (metre applies at a bar start)");
        }
        expect(!smfview::readSmf("RIFF....").ok() && smfview::readSmf("RIFF....").error().code == "smf.not_smf", "reader: not an SMF refused");
        const std::string truncated = header(1, 96) + chunk("MTrk", vl(0) + std::string{static_cast<char>(0x90), static_cast<char>(60)});
        expect(!smfview::readSmf(truncated).ok() && smfview::readSmf(truncated).error().code == "smf.truncated", "reader: truncated event refused");
    }

    // ---- CPython 3.12 sum ----
    {
        std::vector<double> tenths(10, 0.1);
        expect(pySum(tenths.begin(), tenths.end(), [](double x) { return x; }) == 1.0, "pySum: ten 0.1 sum to 1.0");
        double plain = 0.0;
        for (double x : tenths) plain += x;
        expect(plain != 1.0, "pySum: plain addition differs (the compensation matters)");
    }

    if (g_fail) {
        std::fprintf(stderr, "r7_form_score_check: %d failure(s)\n", g_fail);
        return 1;
    }
    std::printf("r7_form_score_check: OK\n");
    return 0;
}
