// MG-3545: sections and patterns to notes, in the order of `build_song.py`. The order matters: every note draws its
// small shift and its loudness from one sequence of random numbers that starts at the seed of the text.
// Places and lengths are decimals until the last step, where Python cuts them off; the calculations keep its order.
#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>

#include "midigenesis/analysis/py_random.h"
#include "song_text_parse.h"

namespace mg::songtext {

namespace {

constexpr int kShortestNote = 20;  // ticks, when a note is written
constexpr int kLeastLeft = 5;      // ticks a note needs when the next one of its key follows
constexpr int kGap = 4;            // ticks between two notes of one key
constexpr int kTail = 1920;        // ticks after the last bar
constexpr std::size_t kMostTempos = 10'000;

// What sounds on one lane: not yet a note of the score.
struct Placed {
    int lane = 0;
    double at = 0;      // ticks
    double length = 0;  // sixteenths
    std::vector<int> pitches;
    int loudness = 0;
    std::string marks;
};

// Where a note was written, and where it really starts after its small shift.
struct Begin {
    double written = 0, real = 0;  // ticks
};
// A movement of the pitch: a slide, a fall, a DIP or a BEND. It is collected first and written when all notes are known.
struct BendPoint {
    double at = 0, halfSteps = 0;
};
struct Gesture {
    std::vector<BendPoint> points;
    double back = 0;  // where the pitch goes back to 0 at the latest
};

// One layer of a ready-made factory hit.
struct HitLayer {
    const char* voice;
    const char* lane;
    int pitch, loudness, length;
};
constexpr HitLayer kHitLayers[] = {{"small", "METAL", 38, 120, 2}, {"small", "METAL", 49, 100, 2}, {"large", "IMPACT", 40, 100, 3},
                                   {"large", "METAL", 30, 124, 3}, {"large", "METAL", 37, 112, 2}, {"far", "METAL", 30, 84, 3},
                                   {"far", "METAL", 37, 60, 2}};

int cutOff(double v, int low, int high) { return static_cast<int>(std::trunc(std::clamp(v, static_cast<double>(low), static_cast<double>(high)))); }
int wrapped(int v, int size) { return ((v % size) + size) % size; }
bool inRange(const std::vector<int>& pitches) {
    return std::all_of(pitches.begin(), pitches.end(), [](int p) { return p >= 0 && p <= 127; });
}
bool isOneOf(const std::vector<int>& list, int v) { return std::find(list.begin(), list.end(), v) != list.end(); }

class Player {
public:
    Player(Sheet& sheet, const Limits& limits) : sheet_(sheet), limits_(limits), random_(sheet.seed), lanes_(kLanes), begins_(kLanes), gestures_(kLanes) { tempo(0, sheet.tempo); }

    Performance play() {
        for (auto& section : sheet_.sections) playSection(section);
        for (const auto& p : sheet_.patterns)
            if (!p.used) sheet_.say(p.line, false, "pattern " + p.name + " is never used");
        for (const auto& layer : sheet_.layers)
            for (const auto& name : layer.sections) {
                work(sheet_.sections.size());
                if (std::none_of(sheet_.sections.begin(), sheet_.sections.end(), [&](const SectionText& s) { return s.name == name; }))
                    sheet_.say(layer.line, true, "LAYER names a section \"" + name + "\" that does not exist");
            }
        for (std::size_t lane = 0; lane < lanes_.size(); ++lane) writeBends(lane);
        finishNotes();
        return std::move(out_);
    }

private:
    // ------------------------------------------------ small helpers

    void work(std::size_t steps) { sheet_.work.add(steps); }
    void countEvents(std::size_t more) {
        events_ += more;
        if (events_ > limits_.maxEvents) throw TooMuch{"the song has more than " + std::to_string(limits_.maxEvents) + " notes and controllers"};
    }
    void tempo(double tick, double bpm) {
        out_.tempos[static_cast<Tick>(tick)] = static_cast<std::uint32_t>(60e6 / bpm);
        if (out_.tempos.size() > kMostTempos) throw TooMuch{"the song has more than " + std::to_string(kMostTempos) + " tempo changes"};
    }
    // A whole number from -n to n.
    int random(int n) { return n == 0 ? 0 : static_cast<int>(random_.randbelow(static_cast<std::uint64_t>(2 * n + 1))) - n; }

    // ------------------------------------------------ what a lane plays

    void note(int lane, double at, double length, const std::vector<int>& pitches, int loudness) {
        const std::string code = lanes()[static_cast<std::size_t>(lane)].code;
        const int spread = code == "SEQ" || code == "ARP" || code == "SUB" ? 1 : 3;
        const int shift = random(lanes()[static_cast<std::size_t>(lane)].loose);
        countEvents(pitches.size());
        begins_[static_cast<std::size_t>(lane)].push_back({at, std::max(0.0, std::trunc(at + shift))});
        for (int p : pitches) {
            Note n;
            n.velocity = std::clamp(loudness + random(spread), 1, 127);
            n.start = static_cast<Tick>(std::max(0.0, std::trunc(at + shift)));
            n.duration = cutOff(length * kStep, kShortestNote, 1'000'000'000);
            n.pitch = p;
            lanes_[static_cast<std::size_t>(lane)].notes.push_back(n);
        }
    }
    void event(int lane, double at, ControlType type, int a, int b) {
        countEvents(1);
        lanes_[static_cast<std::size_t>(lane)].controls.push_back({static_cast<Tick>(std::max(0.0, std::trunc(at))), type, a, b});
    }
    void controller(int lane, double at, int number, double value) { event(lane, at, ControlType::ControlChange, number, cutOff(value, 0, 127)); }
    // `hold`: ticks from the last point until the pitch goes back to 0.
    void gesture(int lane, std::vector<BendPoint> points, double hold = 0) {
        countEvents(points.size() + 1);
        const double back = points.back().at + hold;
        gestures_[static_cast<std::size_t>(lane)].push_back({std::move(points), back});
    }

    void ornament(int lane, double at, double length, const std::string& marks) {
        const double n = std::min(length, 2.0);
        std::vector<BendPoint> points(9);
        if (marks.find('/') != std::string::npos) {  // slides up into the note
            for (int k = 0; k <= 8; ++k) points[static_cast<std::size_t>(k)] = {at + k * n * kStep / 16, -2 * (1 - k / 8.0)};
            gesture(lane, points);
        }
        if (marks.find('\\') != std::string::npos) {  // falls off at the end
            for (int k = 0; k <= 8; ++k) points[static_cast<std::size_t>(k)] = {at + (length - n + k * n / 8) * kStep, -2 * k / 8.0};
            gesture(lane, points, 40);
        }
        if (marks.find('~') != std::string::npos) {  // vibrato on the second half
            controller(lane, at + length * kStep * .4, 1, 70);
            controller(lane, at + length * kStep, 1, 0);
        }
    }

    void control(const std::vector<int>& where, double at, const PatternControl& c) {
        const auto& v = c.values;
        for (int lane : where) {
            if (c.kind == "DIP") {
                std::vector<BendPoint> points;
                for (int k = 0; k <= 8; ++k) points.push_back({at + k * v[1] * kStep / 8, v[0] * (1 - std::abs(k - 4) / 4.0)});
                gesture(lane, std::move(points));
            } else if (c.kind == "BEND") {
                std::vector<BendPoint> points;
                for (int k = 0; k <= 16; ++k) points.push_back({at + k * v[2] * kStep / 16, v[0] + (v[1] - v[0]) * k / 16});
                gesture(lane, std::move(points), 30);
            } else {
                const bool swell = c.kind == "SWELL";
                const int number = swell ? 11 : static_cast<int>(v[0]);
                const std::size_t first = swell ? 0 : 1;
                const double a = v[first], b = v[first + 1], n = v[first + 2];
                for (int k = 0; k <= 16; ++k) controller(lane, at + k * n * kStep / 16, number, a + (b - a) * k / 16);
            }
        }
    }

    // ------------------------------------------------ one section

    void playSection(SectionText& section) {
        section_ = &section;
        placed_.clear();
        startBars();
        for (const auto& t : section.tempo) tempoLine(t);
        for (const auto& u : section.uses) use(u);
        std::vector<int> own;  // lanes with music of their own
        for (const auto& x : placed_)
            if (!isOneOf(own, x.lane)) own.push_back(x.lane);
        for (const auto& d : section.derived) derive(d.first, d.last, d.derived, d.line);
        // A whole-song layer keeps out of sections where its lane has its own music.
        for (const auto& layer : sheet_.layers) {
            work(layer.sections.size() + 1);
            const bool here = layer.everywhere || std::find(layer.sections.begin(), layer.sections.end(), section.name) != layer.sections.end();
            if (here && !isOneOf(own, layer.derived.to)) derive(0, section.bars - 1, layer.derived, layer.line);
        }
        for (const auto& m : section.mutes) mute(m);
        for (const auto& x : placed_) {
            note(x.lane, x.at, x.length, x.pitches, x.loudness);
            ornament(x.lane, x.at, x.length, x.marks);
        }
        reportEmptyBars();
    }

    void startBars() {
        starts_.clear();
        out_.sections.push_back({section_->name, static_cast<int>(out_.metres.size()), section_->bars});
        for (const Metre& m : section_->metres) {
            out_.metres.push_back(m);
            starts_.push_back(now_);
            now_ += stepsIn(m) * kStep;
        }
        starts_.push_back(now_);  // so that bar i ends at starts_[i + 1]
    }
    Tick start(int bar) const { return starts_[static_cast<std::size_t>(bar)]; }
    Tick end(int bar) const { return starts_[static_cast<std::size_t>(bar) + 1]; }
    // The bar of the section that holds the place, or -1.
    int barAt(double tick) const {
        const auto after = std::upper_bound(starts_.begin(), starts_.end(), tick, [](double t, Tick s) { return t < static_cast<double>(s); });
        return after == starts_.begin() || after == starts_.end() ? -1 : static_cast<int>(after - starts_.begin()) - 1;
    }
    // A note up to one tick early still belongs to its bar.
    bool inside(double at, const Place& p) const {
        const int bar = barAt(at + 1);
        if (bar < p.first || bar > p.last) return false;
        const auto from = static_cast<double>(start(bar));
        return from + p.fromStep * kStep - 1 <= at && at < from + p.toStep * kStep - 1;
    }

    void tempoLine(const TempoLine& t) {
        const Tick from = start(t.first);
        if (t.speeds.size() == 1) return tempo(static_cast<double>(from), t.speeds[0]);
        const int n = static_cast<int>(std::max<Tick>(1, (end(t.last) - from) / (kStep * 2)));
        for (int k = 0; k <= n; ++k)
            tempo(static_cast<double>(from + k * kStep * 2 - (k == n ? 1 : 0)), t.speeds[0] + (t.speeds[1] - t.speeds[0]) * k / n);
    }

    struct Span {
        Tick at;         // where the bar of the pattern starts
        int patternBar;
    };
    std::vector<Span> spansOf(const Use& u, const Pattern& p) {
        std::vector<Span> out;
        const Tick from = start(u.place.first), to = end(u.place.last);
        if (u.loop) {  // runs freely over the bar lines
            const Tick total = static_cast<Tick>(p.bars) * p.size() * kStep;
            const Tick rounds = (to - from) / total + 1;
            work(static_cast<std::size_t>(rounds * p.bars));
            for (Tick k = 0; k < rounds; ++k)
                for (int b = 0; b < p.bars; ++b) out.push_back({from + k * total + static_cast<Tick>(b) * p.size() * kStep, b});
            return out;
        }
        for (int i = u.place.first; i <= u.place.last; ++i) {
            const int count = i - u.place.first + u.start;
            if (!(u.once && count >= p.bars)) out.push_back({start(i), wrapped(count, p.bars)});
        }
        return out;
    }
    void checkMetres(const Use& u, const Pattern& p) {
        const auto& metres = section_->metres;
        const int firstSteps = stepsIn(metres[static_cast<std::size_t>(u.place.first)]);
        bool shorter = false;
        for (int i = u.place.first; i <= u.place.last; ++i) {
            const Metre m = metres[static_cast<std::size_t>(i)];
            shorter = shorter || (m != p.metre && stepsIn(m) < p.size());
        }
        if (shorter && firstSteps != p.size())
            sheet_.say(u.line, false, "pattern " + p.name + " has bars of " + std::to_string(p.size()) + " sixteenths, the section " + std::to_string(firstSteps));
    }

    void use(const Use& u) {
        Pattern& p = sheet_.patterns[u.pattern];
        p.used = true;
        const std::vector<int> covered = lanesOf(p.part);
        work(placed_.size());
        if (u.over) {
            std::erase_if(placed_, [&](const Placed& x) { return isOneOf(covered, x.lane) && inside(x.at, u.place); });
        } else if (p.kind != "drums" && p.kind != "anvil" &&
                   std::any_of(placed_.begin(), placed_.end(), [&](const Placed& x) { return isOneOf(covered, x.lane) && inside(x.at, u.place); })) {
            sheet_.say(u.line, false, p.part + " already plays here, both sound together (write 'over' to replace)");
        }
        if (!u.loop) checkMetres(u, p);
        // The notes and controllers of each bar of the pattern, in the order they were written.
        std::vector<std::vector<const PatternNote*>> notes(static_cast<std::size_t>(p.bars));
        std::vector<std::vector<const PatternControl*>> controls(static_cast<std::size_t>(p.bars));
        work(p.notes.size() + p.controls.size() + notes.size());
        for (const auto& e : p.notes)
            if (e.bar >= 0 && e.bar < p.bars) notes[static_cast<std::size_t>(e.bar)].push_back(&e);
        for (const auto& c : p.controls)
            if (c.bar >= 0 && c.bar < p.bars) controls[static_cast<std::size_t>(c.bar)].push_back(&c);

        int outside = 0;  // notes outside 0 to 127
        for (const Span& span : spansOf(u, p)) {
            const int bar = barAt(static_cast<double>(span.at));
            if (bar < 0 || u.skip.count(bar)) continue;
            const auto stop = static_cast<double>(u.loop ? end(u.place.last) : end(bar));
            const auto at = static_cast<double>(span.at);
            work(notes[static_cast<std::size_t>(span.patternBar)].size() + controls[static_cast<std::size_t>(span.patternBar)].size() + 1);
            for (const PatternNote* e : notes[static_cast<std::size_t>(span.patternBar)]) outside += placeNote(u, p, *e, at + e->step * kStep, stop) ? 0 : 1;
            for (const PatternControl* c : controls[static_cast<std::size_t>(span.patternBar)])
                if (at + c->step * kStep < stop) control(covered, at + c->step * kStep, *c);
            if (p.pump) pump(covered, at, stop, *p.pump);
        }
        if (outside > 0) sheet_.say(u.line, true, std::to_string(outside) + " notes of " + p.name + " would be outside the range of MIDI");
    }
    // False when the note can't be played because of its height.
    bool placeNote(const Use& u, const Pattern& p, const PatternNote& e, double at, double stop) {
        if (at >= stop - 1 || !inside(at, u.place)) return true;
        const auto from = static_cast<double>(start(u.place.first)), to = static_cast<double>(end(u.place.last));
        const double fade = (u.fadeFrom + (u.fadeTo - u.fadeFrom) * (at - from) / std::max(1.0, to - from)) / 100;
        const int loudness = cutOff((e.loudness + u.vel) * fade, 1, 127);
        if (p.kind == "anvil") {
            for (const auto& h : kHitLayers)
                if (e.voice == h.voice)
                    add({laneIndex(h.lane), at, static_cast<double>(h.length), {h.pitch}, static_cast<int>(h.loudness * loudness / 100.0), ""});
            return true;
        }
        if (p.kind == "drums") {
            for (int q : e.pitches) add({p.part == "KIT" ? drumLaneOfPitch(q) : laneIndex(p.part), at, e.length, {q}, loudness, ""});
            return inRange(e.pitches);
        }
        std::vector<int> pitches = e.pitches;
        for (int& q : pitches) q += u.up;
        if (!inRange(pitches)) return false;
        add({laneIndex(p.part), at, e.length, std::move(pitches), loudness, e.marks});
        return true;
    }
    void add(Placed x) {
        if (x.lane < 0) return;
        placed_.push_back(std::move(x));
        if (placed_.size() > limits_.maxEvents) throw TooMuch{"a section has more than " + std::to_string(limits_.maxEvents) + " notes"};
    }
    // The lane ducks on every beat.
    void pump(const std::vector<int>& where, double at, double stop, int low) {
        const double steps[] = {static_cast<double>(low), low + (127 - low) * .3, low + (127 - low) * .8, 127.0};
        const int length = static_cast<int>(std::floor((stop - at) / kStep));
        for (int beat = 0; beat < length; beat += 4)
            for (int k = 0; k < 4; ++k)
                for (int lane : where) controller(lane, at + (beat + k) * kStep, 11, steps[k]);
    }

    // ------------------------------------------------ derived lanes and silence

    void derive(int first, int last, const Derived& d, int line) {
        auto option = [&](const char* name, double otherwise) {
            const auto it = d.options.find(name);
            return it == d.options.end() ? otherwise : it->second;
        };
        const auto from = static_cast<double>(start(first)), to = static_cast<double>(end(last));
        const std::size_t count = placed_.size();  // what is added here is not a source
        int outside = 0;
        work(count);
        for (std::size_t i = 0; i < count; ++i) {
            if (placed_[i].lane != d.from) continue;
            const Placed x = placed_[i];  // a copy: the list grows below
            if (x.at < from - 1 || x.at >= to - 1 || x.pitches.empty()) continue;
            if (option("min", 0) - .2 > x.length + .2 || x.length > option("max", 999)) continue;
            std::vector<int> pitches = x.pitches;
            if (option("top", 0) != 0) pitches = {*std::max_element(pitches.begin(), pitches.end())};
            if (d.options.count("steps")) {
                work(pitches.size() * 11 * sheet_.scale.size());  // alongScale looks at every note of the scale
                for (int& q : pitches) q = alongScale(q, static_cast<int>(option("steps", 0)));
            }
            for (int& q : pitches) q += static_cast<int>(option("up", 0));
            if (std::string(lanes()[static_cast<std::size_t>(d.to)].code) == "SUB") {  // one note, not below B0
                pitches.resize(1);
                if (pitches[0] < 23) pitches[0] += (23 - pitches[0] + 11) / 12 * 12;
            }
            const double at = x.at + option("later", 0) * kStep;
            if (at >= to - 1) continue;
            if (!inRange(pitches)) {
                ++outside;
                continue;
            }
            add({d.to, at, option("len", x.length), std::move(pitches), cutOff(x.loudness + option("vel", 0), 1, 127), x.marks});
        }
        if (outside > 0) sheet_.say(line, true, std::to_string(outside) + " notes of the derived lane would be outside the range of MIDI");
    }
    // Moves a note by steps of the scale; a note outside the scale moves with the scale note below it.
    int alongScale(int pitch, int steps) const {
        const int size = static_cast<int>(sheet_.scale.size()), top = 11 * size - 1;
        int place = 0;
        for (int i = 0; i <= top; ++i)
            if (i / size * 12 + sheet_.scale[static_cast<std::size_t>(i % size)] <= pitch) place = i;
        place = std::clamp(place + steps, 0, top);
        return place / size * 12 + sheet_.scale[static_cast<std::size_t>(place % size)];
    }

    void mute(const Mute& m) {
        std::vector<int> who;
        bool all = false, ring = false;
        for (const auto& name : m.who) {
            all = all || name == "ALL";
            ring = ring || name == "ring";
            if (isPart(name))
                for (int lane : lanesOf(name))
                    if (!isOneOf(who, lane)) who.push_back(lane);
        }
        for (int bar = m.place.first; bar <= m.place.last; ++bar) {
            const double from = static_cast<double>(start(bar)) + m.place.fromStep * kStep;
            const double to = std::min(static_cast<double>(end(bar)), static_cast<double>(start(bar)) + m.place.toStep * kStep);
            work(placed_.size());
            std::erase_if(placed_, [&](Placed& x) {
                if (!all && !isOneOf(who, x.lane)) return false;
                if (from - 1 <= x.at && x.at < to - 1) return true;
                if (!ring && x.at < from && from < x.at + x.length * kStep) x.length = (from - x.at) / kStep;  // it stops ringing too
                return false;
            });
        }
    }

    void reportEmptyBars() {
        std::vector<char> used(static_cast<std::size_t>(section_->bars), 0);
        for (const auto& x : placed_)
            if (const int bar = barAt(x.at); bar >= 0) used[static_cast<std::size_t>(bar)] = 1;
        std::string empty;
        for (int i = 0; i < section_->bars; ++i)
            if (!used[static_cast<std::size_t>(i)]) empty += " " + std::to_string(i + 1);
        if (!empty.empty()) sheet_.say(0, false, "section \"" + section_->name + "\": no notes start in bar" + empty + " (fine if meant)");
    }

    // ------------------------------------------------ the finished lanes

    // A note can start a few ticks early or late, so the bends go by its real start:
    // - back to 0 at the latest where the next note really starts, and not at all if another gesture has begun by then;
    // - a gesture that starts with a note starts with it, also when the note is early;
    // - where two gestures overlap, the later one counts while it runs.
    // A note that was written to start inside a gesture stays bent: that is music, for example a band that slides down together.
    void writeBends(std::size_t lane) {
        std::vector<Gesture>& gestures = gestures_[lane];
        if (gestures.empty()) return;
        std::vector<Begin>& begins = begins_[lane];
        std::sort(begins.begin(), begins.end(), [](const Begin& a, const Begin& b) { return std::tie(a.written, a.real) < std::tie(b.written, b.real); });
        std::vector<double> firstFrom(begins.size());  // the earliest real start of this note and all that were written after it
        for (std::size_t i = begins.size(); i-- > 0;) firstFrom[i] = i + 1 < begins.size() ? std::min(begins[i].real, firstFrom[i + 1]) : begins[i].real;
        const auto writtenBefore = [](const Begin& b, double tick) { return b.written < tick; };

        work(begins.size() + gestures.size());
        for (Gesture& g : gestures) {
            const double first = g.points.front().at, end = g.points.back().at;
            if (g.points.back().halfSteps == 0) {  // its last point is the way back
                g.points.pop_back();
                g.back = end;
            }
            for (auto b = std::lower_bound(begins.begin(), begins.end(), first - 1, writtenBefore); b != begins.end() && b->written < first + 1; ++b) {
                work(1);
                if (b->written > first - 1) g.points.front().at = std::min(g.points.front().at, b->real);
            }
            const auto next = std::lower_bound(begins.begin(), begins.end(), end - 1, writtenBefore);
            if (next != begins.end()) g.back = std::min(g.back, firstFrom[static_cast<std::size_t>(next - begins.begin())]);
            std::erase_if(g.points, [&](const BendPoint& p) { return p.at >= g.back; });
        }
        std::erase_if(gestures, [](const Gesture& g) { return g.points.empty(); });
        std::stable_sort(gestures.begin(), gestures.end(), [](const Gesture& a, const Gesture& b) { return a.points.front().at < b.points.front().at; });

        std::map<Tick, double> bends;
        for (std::size_t i = 0; i < gestures.size(); ++i) {
            const Gesture& g = gestures[i];
            std::vector<const Gesture*> later;  // those that start while this one runs
            for (std::size_t j = i + 1; j < gestures.size() && gestures[j].points.front().at <= g.back; ++j) {
                work(1);
                if (gestures[j].points.front().at > g.points.front().at) later.push_back(&gestures[j]);
            }
            work(later.size() * (g.points.size() + 1));
            for (const BendPoint& p : g.points)
                if (std::none_of(later.begin(), later.end(), [&](const Gesture* x) { return x->points.front().at <= p.at && p.at < x->back; }))
                    bends[static_cast<Tick>(p.at)] = p.halfSteps;
            if (std::none_of(later.begin(), later.end(), [&](const Gesture* x) { return x->points.front().at <= g.back && g.back <= x->back; }))
                bends[static_cast<Tick>(g.back)] = 0;
        }
        for (const auto& [tick, halfSteps] : bends)
            lanes_[lane].controls.push_back({tick, ControlType::PitchBend, 0, cutOff(8192 + halfSteps * 4096, 0, 16383) - 8192});
    }

    // Two notes of one key never sound together: the first ends before the second starts.
    void finishNotes() {
        const Tick last = now_ + kTail;
        int dropped = 0, cut = 0;
        for (auto& lane : lanes_) {
            std::sort(lane.notes.begin(), lane.notes.end(), [](const Note& a, const Note& b) {
                return std::tie(a.pitch, a.start, a.duration, a.velocity) < std::tie(b.pitch, b.start, b.duration, b.velocity);
            });
            std::vector<Note> kept;
            for (std::size_t i = 0; i < lane.notes.size(); ++i) {
                Note n = lane.notes[i];
                if (i + 1 < lane.notes.size() && lane.notes[i + 1].pitch == n.pitch) n.duration = std::min(n.duration, lane.notes[i + 1].start - n.start - kGap);
                if (n.duration < kLeastLeft || n.start >= last) {
                    ++dropped;
                    continue;
                }
                if (n.end() > last) {
                    n.duration = last - n.start;
                    ++cut;
                }
                kept.push_back(n);
            }
            lane.notes = std::move(kept);
            std::erase_if(lane.controls, [&](const ControlEvent& e) { return e.tick > last; });
        }
        if (dropped > 0) sheet_.say(0, false, std::to_string(dropped) + " notes were left out because the same note starts again at once");
        if (cut > 0) sheet_.say(0, false, std::to_string(cut) + " notes rang on after the end of the song and stop there");
        out_.lanes = std::move(lanes_);
    }

    Sheet& sheet_;
    const Limits& limits_;
    analysis::pyrandom::PyRandom random_;
    std::vector<LaneMusic> lanes_;
    std::vector<std::vector<Begin>> begins_;     // by lane
    std::vector<std::vector<Gesture>> gestures_;  // by lane
    Performance out_;
    const SectionText* section_ = nullptr;
    std::vector<Tick> starts_;  // of the bars of this section, and its end
    std::vector<Placed> placed_;
    Tick now_ = 0;
    std::size_t events_ = 0;
};

}  // namespace

Performance perform(Sheet& sheet, const Limits& limits) { return Player(sheet, limits).play(); }

}  // namespace mg::songtext
