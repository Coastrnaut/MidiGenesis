// Qt-free layered piano roll keyboard check (MG-416): links only mg_core; runs in every preset.
// Acceptance: pitch labels correct; audio note-off on cancel/focus loss.
// - labels and black/white classification: fixed anchors here; the full 128 x 3 table is dumped with --dump and
//   recomputed by the independent oracle tests/scripts/pianoroll_keyboard_oracle.cpp (MG-968, was Python);
// - label policy thresholds; layout rows equal the roll's pitch rows at row heights 1..64 x 24 scroll positions (only
//   visible rows, pitch descending, octave starts); keyAtY is the exact inverse;
// - KeyAudition: pairing, slide off-before-on, cancel/release/out-of-range/second press/output swap/destruction, and a
//   randomized driver (>= 6,000 events) checking that every note-on is matched by exactly one note-off, at most one
//   note sounds across all outputs, and nothing sounds after cancel.
#include "mg_test_main.h"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/keyboard.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::roll;
using K = AuditionEvent::Kind;

namespace {

struct Lcg {
    std::uint64_t s;
    std::uint64_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return s >> 17; }
    std::int64_t range(std::int64_t lo, std::int64_t hi) { return lo + std::int64_t(next() % std::uint64_t(hi - lo + 1)); }
};

const char* convName(MiddleC mc) { return mc == MiddleC::C3 ? "C3" : mc == MiddleC::C4 ? "C4" : "C5"; }

int dump() {
    for (MiddleC mc : {MiddleC::C3, MiddleC::C4, MiddleC::C5})
        for (int p = 0; p <= 127; ++p)
            std::printf("%d %s %s %d\n", p, convName(mc), keyLabel(p, mc).c_str(), isBlackKey(p) ? 1 : 0);
    return 0;
}

int labels() {
    CHECK(middleCOctave(MiddleC::C3) == 3 && middleCOctave(MiddleC::C4) == 4 && middleCOctave(MiddleC::C5) == 5);
    CHECK(keyLabel(60) == "C4");
    CHECK(keyLabel(61) == "C#4");
    CHECK(keyLabel(0) == "C-1");
    CHECK(keyLabel(127) == "G9");
    CHECK(keyLabel(69) == "A4");
    CHECK(keyLabel(59) == "B3");
    CHECK(keyLabel(60, MiddleC::C3) == "C3");
    CHECK(keyLabel(0, MiddleC::C3) == "C-2");
    CHECK(keyLabel(127, MiddleC::C3) == "G8");
    CHECK(keyLabel(60, MiddleC::C5) == "C5");
    CHECK(keyLabel(0, MiddleC::C5) == "C0");
    CHECK(keyLabel(-1).empty() && keyLabel(128).empty());
    int blacks = 0;
    for (int p = 0; p <= 127; ++p) blacks += isBlackKey(p) ? 1 : 0;
    CHECK(blacks == 53);  // 10 full octaves x 5 + C#, D#, F# of the top partial octave (C..G)
    CHECK(isBlackKey(61) && isBlackKey(63) && isBlackKey(66) && isBlackKey(68) && isBlackKey(70));
    CHECK(!isBlackKey(60) && !isBlackKey(62) && !isBlackKey(64) && !isBlackKey(65) && !isBlackKey(71));
    CHECK(!isBlackKey(-1) && !isBlackKey(128));
    CHECK(keyDescription(60) == "Piano key C4 (60), white key");
    CHECK(keyDescription(61, MiddleC::C3) == "Piano key C#3 (61), black key");
    CHECK(keyDescription(200).empty());
    CHECK(labelPolicy(1) == LabelPolicy::None && labelPolicy(6) == LabelPolicy::None);
    CHECK(labelPolicy(7) == LabelPolicy::COnly && labelPolicy(11) == LabelPolicy::COnly);
    CHECK(labelPolicy(12) == LabelPolicy::All && labelPolicy(256) == LabelPolicy::All);
    return 0;
}

int layout() {
    int layouts = 0;
    for (int rh = 1; rh <= 64; ++rh) {
        Viewport vp;
        vp.width = 300;
        vp.height = 400;
        vp.rowHeight = rh;
        const std::int64_t total = std::int64_t(128) * rh;
        std::vector<std::int64_t> scrolls = {vp.minScrollY(), -1000, -401, -400, -399, -1, 0, 1, 7, rh - 1, rh, 100,
                                             total / 3, total / 2, total - 401, total - 400, total - 399, total - 1,
                                             total, vp.maxScrollY(), 3 * std::int64_t(rh) + 1, 60 * std::int64_t(rh),
                                             60 * std::int64_t(rh) - 200, 127 * std::int64_t(rh)};
        for (std::int64_t sy : scrolls) {
            vp.scrollY = sy;
            vp.clampScroll();
            for (MiddleC mc : {MiddleC::C4, MiddleC::C3}) {
                KeyboardLayout l = keyboardLayout(vp, mc);
                ++layouts;
                CHECK(l.middleC == mc);
                CHECK(l.policy == labelPolicy(rh));
                std::vector<int> expect;
                for (int p = 127; p >= 0; --p) {
                    std::int64_t y = vp.yOfPitch(p);
                    if (y + rh > 0 && y < vp.height) expect.push_back(p);
                }
                CHECK(l.keys.size() == expect.size());
                for (std::size_t i = 0; i < expect.size(); ++i) {
                    const KeyRow& k = l.keys[i];
                    CHECK(k.pitch == expect[i]);
                    CHECK(k.y == vp.yOfPitch(k.pitch) && k.h == rh);
                    CHECK(k.black == isBlackKey(k.pitch));
                    CHECK(k.octaveStart == (k.pitch % 12 == 0));
                    bool shouldLabel = l.policy == LabelPolicy::All || (l.policy == LabelPolicy::COnly && k.pitch % 12 == 0);
                    CHECK(k.labelled == shouldLabel);
                    CHECK(k.label == (shouldLabel ? keyLabel(k.pitch, mc) : std::string()));
                }
                // keyAtY: exact inverse of the rows; -1 outside 0..127.
                for (std::int64_t y = -2; y < vp.height + 2; ++y) {
                    int p = vp.pitchAtY(y);
                    int expectKey = (p >= 0 && p <= 127) ? p : -1;
                    CHECK(keyAtY(vp, y) == expectKey);
                }
                for (const KeyRow& k : l.keys) {
                    CHECK(keyAtY(vp, k.y) == k.pitch);
                    CHECK(keyAtY(vp, k.y + k.h - 1) == k.pitch);
                }
            }
        }
    }
    std::printf("layouts checked: %d\n", layouts);
    return 0;
}

std::vector<AuditionEvent> on(int p) { return {{K::On, p, KeyAudition::kVelocity}}; }
std::vector<AuditionEvent> off(int p) { return {{K::Off, p, 0}}; }
std::vector<AuditionEvent> cat(std::vector<AuditionEvent> a, const std::vector<AuditionEvent>& b) {
    a.insert(a.end(), b.begin(), b.end());
    return a;
}

int auditionBasics() {
    RecordingAudition r;
    {
        KeyAudition a;
        CHECK(!a.available());
        Status s = a.press(60);
        CHECK(!s.ok() && s.error().code == "pianoroll.audition_unavailable");
        a.setOutput(&r);
        CHECK(a.available());
        CHECK(a.press(64).ok());
        CHECK(a.sounding() == 64);
        a.release();
        CHECK(a.sounding() == -1);
        CHECK(r.events() == cat(on(64), off(64)));
        r.clear();
        // slide: off before on; same key: nothing
        CHECK(a.press(64).ok());
        a.moveTo(64);
        a.moveTo(65);
        CHECK(r.events() == cat(cat(on(64), off(64)), on(65)));
        r.clear();
        // cancel then release sends nothing more
        a.cancel();
        a.release();
        a.cancel();
        CHECK(r.events() == off(65));
        r.clear();
        // out of range while pressed stops, nothing new starts; moving back does not restart
        CHECK(a.press(127).ok());
        a.moveTo(128);
        a.moveTo(126);
        a.release();
        CHECK(r.events() == cat(on(127), off(127)));
        r.clear();
        // out-of-range press refused, nothing sent
        Status bad = a.press(-1);
        CHECK(!bad.ok() && bad.error().code == "pianoroll.pitch_out_of_range");
        CHECK(!a.press(128).ok());
        CHECK(r.events().empty());
        // second press stops the first
        CHECK(a.press(40).ok());
        CHECK(a.press(41).ok());
        CHECK(r.events() == cat(cat(on(40), off(40)), on(41)));
        r.clear();
        // output swap stops on the old output
        RecordingAudition r2;
        a.setOutput(&r2);
        CHECK(r.events() == off(41));
        CHECK(r2.events().empty());
        CHECK(a.sounding() == -1);
        r.clear();
        CHECK(a.press(50).ok());
        CHECK(r2.events() == on(50));
        a.setOutput(nullptr);
        CHECK(r2.events() == cat(on(50), off(50)));
        a.setOutput(&r);
        CHECK(a.press(70).ok());
    }  // destruction stops
    CHECK(r.events() == cat(on(70), off(70)));
    return 0;
}

int auditionRandom() {
    Lcg rng{0x416416u};
    std::vector<std::unique_ptr<RecordingAudition>> outs;
    for (int i = 0; i < 3; ++i) outs.push_back(std::make_unique<RecordingAudition>());
    auto a = std::make_unique<KeyAudition>();
    a->setOutput(outs[0].get());
    int events = 0, ons = 0, cancels = 0;
    auto soundingAcross = [&]() {
        int n = 0;
        for (auto& o : outs) {
            int bal = 0;
            for (const AuditionEvent& e : o->events()) bal += e.kind == K::On ? 1 : -1;
            n += bal;
        }
        return n;
    };
    for (int i = 0; i < 6500; ++i, ++events) {
        int op = int(rng.range(0, 99));
        int p = int(rng.range(-4, 131));
        if (op < 30) {
            Status s = a->press(p);
            bool valid = p >= 0 && p <= 127 && a->available();
            CHECK(s.ok() == valid);
            if (valid) { CHECK(a->sounding() == p); ++ons; }
        } else if (op < 60) {
            int before = a->sounding();
            a->moveTo(p);
            if (before < 0) CHECK(a->sounding() == -1);
            else if (p >= 0 && p <= 127) CHECK(a->sounding() == p);
            else CHECK(a->sounding() == -1);
        } else if (op < 75) {
            a->release();
            CHECK(a->sounding() == -1);
        } else if (op < 88) {
            a->cancel();  // Escape / focus loss / hide
            CHECK(a->sounding() == -1);
            CHECK(soundingAcross() == 0);
            ++cancels;
        } else if (op < 96) {
            int k = int(rng.range(0, 3));
            a->setOutput(k == 3 ? nullptr : outs[std::size_t(k)].get());
            CHECK(a->sounding() == -1);
            CHECK(soundingAcross() == 0);
        } else {
            AuditionOutput* o = a->output();
            a.reset();  // widget destroyed
            CHECK(soundingAcross() == 0);
            a = std::make_unique<KeyAudition>();
            a->setOutput(o);
        }
        int across = soundingAcross();
        CHECK(across == (a->sounding() >= 0 ? 1 : 0));
        CHECK(across <= 1);
    }
    a.reset();
    CHECK(soundingAcross() == 0);
    // Pairing per output: alternating On(p) / Off(p) with the same pitch.
    for (auto& o : outs) {
        int open = -1;
        for (const AuditionEvent& e : o->events()) {
            if (e.kind == K::On) {
                CHECK(open == -1);
                CHECK(e.velocity == KeyAudition::kVelocity && e.pitch >= 0 && e.pitch <= 127);
                open = e.pitch;
            } else {
                CHECK(open == e.pitch);
                open = -1;
            }
        }
        CHECK(open == -1);
    }
    std::printf("audition events: %d (note-ons %d, cancels %d)\n", events, ons, cancels);
    CHECK(events >= 5000 && ons > 500 && cancels > 300);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(pianoroll_keyboard_check, int argc, char** argv) {
    if (argc > 1 && std::strcmp(argv[1], "--dump") == 0) return dump();
    if (labels() != 0) return 1;
    if (layout() != 0) return 1;
    if (auditionBasics() != 0) return 1;
    if (auditionRandom() != 0) return 1;
    std::printf("pianoroll_keyboard_check: OK\n");
    return 0;
}
