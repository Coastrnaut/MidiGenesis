// MG-3726 (research P2): the chart writer never writes a zero-length note silently. A verbatim (TAKE) note of length 0
// gives one warning chart.write.zero_length_note per lane (lane, count, first tick); the note is still written with its
// note-off after its note-on on the same tick (MG-3714); a chart without one gets no such diagnostic.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>
#include "midigenesis/mgl/chart.h"

#define CK(x) do { if (!(x)) { std::fprintf(stderr, "chart_zero_length_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (false)

namespace {
using namespace mg;
using namespace mg::chart;
std::string song(const std::string& takes) {
    return "CHART 3\nSONG \"t\"\nTEMPO 100\nMETRE 4/4\nSWING 50\nKEY C D E F G A B\nPAT b BASS\nN 3:2:G1:90 9:2:A1:90\n"
           "SECTION \"A\" bars=1\n1 b\n" + takes + "END OF SONG\n";
}
std::vector<Diagnostic> zeroDiags(const std::string& text) {
    const auto r = compileChart(text, Dialect::Funk);
    std::vector<Diagnostic> out;
    if (!r.ok()) return out;
    for (const auto& d : r.value().doc.problems)
        if (d.code == "chart.write.zero_length_note") out.push_back(d);
    return out;
}
bool compiles(const std::string& text) {
    const auto r = compileChart(text, Dialect::Funk);
    if (!r.ok()) return false;
    for (const auto& d : r.value().doc.problems)
        if (d.severity == Severity::Error) return false;
    return true;
}
}  // namespace

MG_TEST_MAIN(chart_zero_length_check) {
    // AC-1: one zero-length note.
    const std::string one = song("TAKE KICK 0 120 36 100 480 0 36 100\n");
    CK(compiles(one));
    const auto d1 = zeroDiags(one);
    CK(d1.size() == 1);
    CK(d1[0].severity == Severity::Warning && d1[0].phase == Phase::Expand && d1[0].songLevel);
    std::printf("chart_zero_length_check: %s\n", d1[0].message.c_str());
    CK(d1[0].message == "lane KICK: 1 zero-length notes written (note-on and note-off on the same tick), first at tick 480");
    // Three in one lane: one diagnostic with the count and the first tick.
    // Distinct keys: the reader refuses same-key notes out of order; listed out of time order, the first tick is still 240.
    const std::string three = song("TAKE KICK 960 0 36 100 240 0 38 90 1440 0 42 90\n");
    const auto d3 = zeroDiags(three);
    CK(d3.size() == 1 && d3[0].message.find(": 3 zero-length notes") != std::string::npos);
    CK(d3[0].message.find("first at tick 240") != std::string::npos);
    // Still written: the exported song keeps the note (note-off on the same tick, after the note-on).
    {
        const auto r = compileChart(one, Dialect::Funk);
        CK(r.ok());
        int zero = 0;
        for (const auto& l : r.value().song.lanes)
            for (const auto& n : l.notes)
                if (n.literal && n.length == 0 && n.start == 480) ++zero;
        CK(!writeSmf(r.value().song).empty());
        CK(zero == 1);
    }
    // A clean chart: no such diagnostic.
    const std::string clean = song("TAKE KICK 0 120 36 100 480 120 36 100\n");
    CK(compiles(clean) && zeroDiags(clean).empty());
    CK(zeroDiags(song("")).empty());
    std::printf("chart_zero_length_check: OK\n");
    return 0;
}
