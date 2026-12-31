// See midi/smf_layers.h (MG-3335).
#include "midigenesis/midi/smf_layers.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <numeric>
#include <set>
#include <tuple>

#include "midigenesis/midi/smf_located.h"

namespace mg::midi::doc {
namespace {

enum Layer { kMetadata = 0, kNotation, kNotes, kTiming, kPrograms, kControllers };

std::string utf8FromLatin1(const std::string& raw) {
    std::string out;
    for (unsigned char c : raw) {
        if (c < 0x80) {
            out.push_back(static_cast<char>(c));
        } else {
            out.push_back(static_cast<char>(0xC0 | (c >> 6)));
            out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
        }
    }
    return out;
}

std::string fromHex(const std::string& hex) {
    std::string out;
    const auto nibble = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : 0; };
    for (std::size_t i = 0; i + 1 < hex.size(); i += 2) out.push_back(static_cast<char>(nibble(hex[i]) * 16 + nibble(hex[i + 1])));
    return out;
}

bool startsWith(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }

// The layer of a non-note event; -1 for a note event (compared separately).
int layerOf(const Event& e) {
    switch (e.kind) {
        case Kind::On:
        case Kind::Off: return -1;
        case Kind::Tempo: return kTiming;
        case Kind::Metre: return kNotation;
        case Kind::Meta:
            if (e.a == 0x05 || e.a == 0x06 || e.a == 0x07 || e.a == 0x59) return kNotation;
            if (e.a == 0x01) {
                if (startsWith(fromHex(e.hex), "mg:")) return kNotation;
            }
            return kMetadata;
        case Kind::Ctl: {
            const std::int64_t status = e.a & 0xF0;
            if (status == 0xC0) return kPrograms;
            if (status == 0xB0 && (startsWith(e.hex, "00") || startsWith(e.hex, "20"))) return kPrograms;
            return kControllers;  // other controllers, pitch bend, pressure, SysEx (F0/F7)
        }
    }
    return kMetadata;
}

int channelOf(const Event& e) {
    if (e.kind == Kind::Ctl && e.a >= 0x80 && e.a <= 0xEF) return static_cast<int>(e.a & 0x0F);
    return -1;
}

// The ticks of one file. Two files are compared in a common unit in which both have whole ticks; `shown` is A's tick, rounded down.
struct Scale {
    std::int64_t toCommon = 1;  // common units in one tick of this file
    std::int64_t shown = 1;     // common units in one tick of A
    std::int64_t common(std::int64_t tick) const { return tick * toCommon; }
    std::int64_t inA(std::int64_t tick) const { return common(tick) / shown; }
    bool exact(std::int64_t tick) const { return common(tick) % shown == 0; }
};

struct Item {
    int layer = 0;
    std::string track;
    int channel = -1;
    std::int64_t tick = 0;  // A's PPQ
    bool exact = true;
    std::string key;  // what must be equal (events: everything but the track)
    std::string pair; // events: a lost and an added event with the same pair key are one "changed" (same tick, kind, type)
    Json value;
};

bool isName(const Event& e) { return e.kind == Kind::Meta && e.a == 0x03; }

// Every track name (meta 0x03) of `d` in file order (tracks in order, events in order), so a format 0 file and its
// format 1 copy give the same list.
std::vector<std::string> trackNames(const Doc& d) {
    std::vector<std::string> out;
    for (const Track& t : d.tracks)
        for (const Event& e : t.events)
            if (isName(e)) out.push_back(utf8FromLatin1(fromHex(e.hex)));
    return out;
}

// Every non-note event of `d` except the track names (compared as a list).
std::vector<Item> eventItems(const Doc& d, const Scale& scale) {
    std::vector<Item> out;
    for (const Track& t : d.tracks) {
        for (const Event& e : t.events) {
            const int layer = layerOf(e);
            if (layer < 0 || isName(e)) continue;
            Item it;
            it.layer = layer;
            it.track = utf8FromLatin1(t.name);
            it.channel = channelOf(e);
            it.tick = scale.inA(e.tick);
            it.exact = scale.exact(e.tick);
            Event scaled = e;
            scaled.tick = scale.common(e.tick);
            it.value = eventJson(e);
            it.key = eventJson(scaled).dump();
            it.pair = std::to_string(layer) + "|" + std::to_string(scaled.tick) + "|" + std::to_string(it.channel) + "|" +
                      std::to_string(static_cast<int>(e.kind)) + "|" + (e.kind == Kind::Meta || e.kind == Kind::Ctl ? std::to_string(e.a) : std::string()) +
                      (e.kind == Kind::Ctl && (e.a & 0xF0) == 0xB0 ? "|" + e.hex.substr(0, 2) : std::string());
            out.push_back(std::move(it));
        }
    }
    return out;
}

LayerChange change(const Doc& a, int layer, const char* kind, const Item* x, const Item* y) {
    const Item& at = x ? *x : *y;
    LayerChange c;
    c.layer = kSmfLayerNames[static_cast<std::size_t>(layer)];
    c.kind = kind;
    c.track = at.track;
    c.channel = at.channel;
    c.tick = at.tick;
    c.exact = y ? y->exact : true;
    placeTick(a, c.tick, c.bar, c.beat, c.offset);
    if (x) c.a = x->value;
    if (y) c.b = y->value;
    return c;
}

// ---- the order within one tick (FR-004b) ----

using Sequence = std::vector<const Event*>;  // one track's events of one tick, in file order
struct TickPart {
    std::string track;
    Sequence events;
};
using TickKey = std::pair<std::int64_t, int>;  // common tick, channel

bool isNoteOn(const Event& e) { return e.kind == Kind::On; }

// What two events of one channel and tick must share to be the same event.
std::string eventText(const Event& e) {
    if (e.kind == Kind::On) return "on " + std::to_string(e.a) + "/" + std::to_string(e.b) + "/" + std::to_string(e.c);
    if (e.kind == Kind::Off) return "off " + std::to_string(e.a) + "/" + std::to_string(e.b);
    return std::to_string(e.a) + " " + e.hex;
}

std::map<TickKey, std::vector<TickPart>> tickParts(const Doc& d, const Scale& scale) {
    std::map<TickKey, std::vector<TickPart>> out;
    for (const Track& t : d.tracks) {
        std::map<TickKey, Sequence> own;
        for (const Event& e : t.events) {
            const int channel = e.kind == Kind::On || e.kind == Kind::Off ? static_cast<int>(e.a) : channelOf(e);
            if (channel >= 0) own[{scale.common(e.tick), channel}].push_back(&e);
        }
        for (auto& [key, events] : own) out[key].push_back({utf8FromLatin1(t.name), std::move(events)});
    }
    return out;
}

using Values = std::map<std::string, std::string>;

// The values of one channel, replayed over the events of one tick. What was in force before the tick is not known here and stays
// away ("" for a missing name): it is the same for both files, or an earlier change says so.
class ChannelValues {
public:
    void apply(const Event& e) {
        const std::string data = fromHex(e.hex);
        const auto byte = [&](std::size_t i) { return i < data.size() ? static_cast<int>(static_cast<unsigned char>(data[i])) : 0; };
        const std::string value = std::to_string(byte(1));
        switch (e.a & 0xF0) {
            case 0xA0: now_["key pressure " + std::to_string(byte(0))] = value; break;
            case 0xC0: now_["program"] = std::to_string(byte(0)) + " of bank " + later_["bank 0"] + "/" + later_["bank 32"]; break;
            case 0xD0: now_["pressure"] = std::to_string(byte(0)); break;
            case 0xE0: now_["bend"] = std::to_string(byte(0) + 128 * byte(1)); break;
            case 0xB0: control(byte(0), value); break;
            default: break;
        }
    }
    const Values& atNote() const { return now_; }
    // After the tick also what waits for a later event: the bank for the next program, the parameter for the next data entry.
    Values afterTick() const {
        Values all = now_;
        all.insert(later_.begin(), later_.end());
        return all;
    }

private:
    void control(int number, const std::string& value) {
        const std::string name = "controller " + std::to_string(number);
        if (number == 0 || number == 32) {
            later_["bank " + std::to_string(number)] = value;
        } else if (number >= 98 && number <= 101) {  // the parameter that data entry sets: 98 and 99 NRPN, 100 and 101 RPN
            later_[name] = value;
            later_["parameter"] = number <= 99 ? "NRPN" : "RPN";
        } else if (number == 6 || number == 38) {
            now_[dataName(number)] = value;
        } else if (number == 96 || number == 97) {
            now_[dataName(6)] += number == 96 ? "+" : "-";
        } else if (number == 121) {  // Reset All Controllers leaves volume, pan, bank and program alone (RP-015)
            for (auto& [key, v] : now_)
                if (startsWith(key, "key pressure ")) v = "reset";
            for (const char* key : {"key pressures", "pressure", "bend", "controller 1", "controller 11", "controller 64", "controller 65", "controller 66", "controller 67"})
                now_[key] = "reset";
            for (const int n : {98, 99, 100, 101}) later_["controller " + std::to_string(n)] = "reset";
            later_["parameter"] = "reset";
        } else if (number == 120 || number >= 123) {  // sound off, notes off and the modes, which also end the notes
            now_["notes off"] += "x";
            if (number >= 124) now_[number <= 125 ? "omni" : "mono"] = std::to_string(number) + " " + value;
        } else {
            now_[name] = value;
        }
    }
    std::string dataName(int number) {
        const bool nrpn = later_["parameter"] == "NRPN";
        const std::string which = later_["parameter"] + " " + later_[nrpn ? "controller 99" : "controller 101"] + "/" + later_[nrpn ? "controller 98" : "controller 100"];
        return "data " + std::to_string(number) + " of " + which;
    }
    Values now_, later_;
};

// The values in force at every note-on, controllers 64 and 66 at every note-off (equal events numbered), under "keys" the order in
// which each key starts and ends, and under "" the values after the tick.
using Heard = std::map<std::pair<std::string, std::string>, std::string>;  // place, name -> value

Heard valuesInForce(const std::vector<const Sequence*>& tracks) {
    Heard out;
    std::map<std::string, int> seen;
    ChannelValues values;
    for (const Sequence* events : tracks)
        for (const Event* e : *events) {
            if (e->kind == Kind::Ctl) {
                values.apply(*e);
                continue;
            }
            const std::string place = eventText(*e) + "#" + std::to_string(seen[eventText(*e)]++);
            for (const auto& [name, value] : values.atNote())
                if (isNoteOn(*e) || name == "controller 64" || name == "controller 66") out[{place, name}] = value;
            out[{"keys", std::to_string(e->b)}] += isNoteOn(*e) ? "+" : "-";
        }
    for (const auto& [name, value] : values.afterTick()) out[{"", name}] = value;
    return out;
}

// The layers in which two results differ.
std::set<int> differingLayers(const Heard& a, const Heard& b) {
    std::set<int> out;
    for (const Heard* names : {&a, &b})
        for (const auto& [name, value] : *names) {
            const auto i = a.find(name), j = b.find(name);
            if ((i == a.end() ? std::string() : i->second) == (j == b.end() ? std::string() : j->second)) continue;
            if (name.first == "keys") out.insert(kNotes);
            else out.insert(startsWith(name.second, "program") || startsWith(name.second, "bank ") ? kPrograms : kControllers);
        }
    return out;
}

// What one track does on one tick and channel, for the conflict test (FR-004b).
struct Uses {
    std::map<std::string, std::set<int>> sets;  // value name -> the values it sets
    std::set<std::string> reads;                // value names an event reads before this track sets them
    bool readsAll = false;                      // a note-on: every value that is not in setBeforeNotes
    std::set<std::string> setBeforeNotes;       // what every note-on of this track finds set by the track itself
    std::map<std::int64_t, std::set<std::string>> keys;  // pitch -> its note-ons ("off" for a note-off)
    bool endsOrSteps = false;                   // controller 96, 97 or 120 to 127
};

Uses usesOf(const Sequence& events) {
    Uses u;
    const auto read = [&](const std::string& name) {
        if (!u.sets.count(name)) u.reads.insert(name);
    };
    for (const Event* e : events) {
        if (e->kind != Kind::Ctl) {
            u.keys[e->b].insert(isNoteOn(*e) ? eventText(*e) : "off");
            if (!isNoteOn(*e)) {
                read("controller 64");
                read("controller 66");
            } else if (!u.readsAll) {  // the first note-on finds the least set
                u.readsAll = true;
                for (const auto& [name, values] : u.sets) u.setBeforeNotes.insert(name);
            }
            continue;
        }
        const std::string data = fromHex(e->hex);
        const auto byte = [&](std::size_t i) { return i < data.size() ? static_cast<int>(static_cast<unsigned char>(data[i])) : 0; };
        const std::string controller = "controller " + std::to_string(byte(0));
        switch (e->a & 0xF0) {
            case 0xA0: u.sets["key pressure " + std::to_string(byte(0))].insert(byte(1)); break;
            case 0xC0:
                read("controller 0");
                read("controller 32");
                u.sets["program"].insert(byte(0));
                break;
            case 0xD0: u.sets["pressure"].insert(byte(0)); break;
            case 0xE0: u.sets["bend"].insert(byte(0) + 128 * byte(1)); break;
            case 0xB0:
                if (byte(0) == 96 || byte(0) == 97 || byte(0) >= 120) u.endsOrSteps = true;
                if (byte(0) == 6 || byte(0) == 38)
                    for (const char* name : {"parameter", "controller 98", "controller 99", "controller 100", "controller 101"}) read(name);
                if (byte(0) >= 98 && byte(0) <= 101) u.sets["parameter"].insert(byte(0) <= 99 ? 1 : 2);  // NRPN or RPN
                u.sets[controller].insert(byte(1));
                break;
            default: break;
        }
    }
    return u;
}

// Whether the order of two tracks on one tick and channel can be heard (research ruling 453, points a to d).
bool conflict(const Uses& x, const Uses& y) {
    if (x.endsOrSteps || y.endsOrSteps) return true;
    for (const auto& [name, values] : x.sets)
        if (const auto other = y.sets.find(name); other != y.sets.end() && (values.size() > 1 || values != other->second)) return true;
    const auto readsFrom = [](const Uses& reader, const Uses& setter) {
        return std::any_of(setter.sets.begin(), setter.sets.end(),
                           [&](const auto& set) { return reader.reads.count(set.first) > 0 || (reader.readsAll && !reader.setBeforeNotes.count(set.first)); });
    };
    if (readsFrom(x, y) || readsFrom(y, x)) return true;
    for (const auto& [pitch, events] : x.keys)
        if (const auto other = y.keys.find(pitch); other != y.keys.end() && (events.size() > 1 || events != other->second)) return true;
    return false;
}

bool anyConflict(const std::vector<TickPart>& parts) {
    std::vector<Uses> uses;
    for (const TickPart& p : parts) {
        uses.push_back(usesOf(p.events));
        for (std::size_t i = 0; i + 1 < uses.size(); ++i)
            if (conflict(uses[i], uses.back())) return true;
    }
    return false;
}

// The result in the order of the tracks, which is any order when no two of them conflict.
Heard replay(const std::vector<TickPart>& parts) {
    std::vector<const Sequence*> tracks;
    for (const TickPart& p : parts) tracks.push_back(&p.events);
    return valuesInForce(tracks);
}

using Texts = std::vector<std::vector<std::string>>;

Texts partTexts(const std::vector<TickPart>& parts) {
    Texts out;
    for (const auto& p : parts) {
        out.emplace_back();
        for (const Event* e : p.events) out.back().push_back(eventText(*e));
    }
    return out;
}

// Leaves the events that both files have at this place: an event that only one file has is listed as itself.
void keepCommon(std::vector<TickPart>& a, std::vector<TickPart>& b) {
    const auto counted = [](const std::vector<TickPart>& parts) {
        std::map<std::string, int> n;
        for (const auto& p : parts)
            for (const Event* e : p.events) ++n[eventText(*e)];
        return n;
    };
    const auto keep = [](std::vector<TickPart>& parts, std::map<std::string, int> left) {
        for (auto& p : parts)
            p.events.erase(std::remove_if(p.events.begin(), p.events.end(), [&](const Event* e) { return left[eventText(*e)]-- <= 0; }), p.events.end());
        parts.erase(std::remove_if(parts.begin(), parts.end(), [](const TickPart& p) { return p.events.empty(); }), parts.end());
    };
    const auto inA = counted(a), inB = counted(b);
    keep(a, inB);
    keep(b, inA);
}

Json partsJson(const std::vector<TickPart>& parts) {
    Json out = Json::array();
    for (const auto& p : parts)
        for (const Event* e : p.events) out.push(eventJson(*e));
    return out;
}

using Places = std::set<std::pair<std::int64_t, int>>;  // common tick, channel (-1: SysEx)

void compareOrder(const Doc& a, const Doc& b, const Scale& sa, const Scale& sb, std::vector<LayerChange>& all, Places& unknown) {
    auto pa = tickParts(a, sa), pb = tickParts(b, sb);
    for (auto& [key, inA] : pa) {
        const auto found = pb.find(key);
        if (found == pb.end()) continue;
        std::vector<TickPart>& inB = found->second;
        keepCommon(inA, inB);
        const Texts ta = partTexts(inA), tb = partTexts(inB);
        if (ta == tb) continue;
        if (anyConflict(inA) || anyConflict(inB)) {
            unknown.insert(key);
            continue;
        }
        const std::set<int> layers = differingLayers(replay(inA), replay(inB));
        if (layers.empty()) continue;
        std::size_t at = 0;  // the first track of A whose events stand in another order
        while (at + 1 < inA.size() && std::find(tb.begin(), tb.end(), ta[at]) != tb.end()) ++at;
        for (const int layer : layers) {
            Item ia, ib;
            ia.track = inA[at].track;
            ia.channel = key.second;
            ia.tick = key.first / sa.shown;
            ia.value = partsJson(inA);
            ib.exact = key.first % sb.shown == 0;
            ib.value = partsJson(inB);
            all.push_back(change(a, layer, "changed", &ia, &ib));
        }
    }
}

// FR-004e: per tick with SysEx, each track's SysEx and channel events in file order.
bool isSysEx(const Event& e) { return e.kind == Kind::Ctl && e.a >= 0xF0; }

std::map<std::int64_t, std::vector<TickPart>> sysexParts(const Doc& d, const Scale& scale) {
    std::map<std::int64_t, std::vector<TickPart>> out;
    std::set<std::int64_t> ticks;
    for (const Track& t : d.tracks)
        for (const Event& e : t.events)
            if (isSysEx(e)) ticks.insert(e.tick);
    if (ticks.empty()) return out;
    for (const Track& t : d.tracks) {
        std::map<std::int64_t, Sequence> own;
        for (const Event& e : t.events)
            if (ticks.count(e.tick) && (e.kind == Kind::On || e.kind == Kind::Off || e.kind == Kind::Ctl)) own[scale.common(e.tick)].push_back(&e);
        for (auto& [tick, events] : own) out[tick].push_back({utf8FromLatin1(t.name), std::move(events)});
    }
    return out;
}

// One track's events of a tick, cut at every SysEx: the SysEx in order, the events between two of them in any order.
std::vector<std::multiset<std::string>> cutAtSysEx(const Sequence& events) {
    std::vector<std::multiset<std::string>> out(1);
    for (const Event* e : events) {
        if (isSysEx(*e)) {
            out.push_back({eventText(*e)});
            out.emplace_back();
        } else {
            out.back().insert(eventText(*e));
        }
    }
    return out;
}

void compareSysExOrder(const Doc& a, const Doc& b, const Scale& sa, const Scale& sb, Places& unknown) {
    auto pa = sysexParts(a, sa), pb = sysexParts(b, sb);
    for (auto& [tick, inA] : pa) {
        const auto found = pb.find(tick);
        if (found == pb.end()) continue;
        std::vector<TickPart>& inB = found->second;
        keepCommon(inA, inB);
        const bool sysex = std::any_of(inA.begin(), inA.end(), [](const TickPart& p) {
            return std::any_of(p.events.begin(), p.events.end(), [](const Event* e) { return isSysEx(*e); });
        });
        if (!sysex || partTexts(inA) == partTexts(inB)) continue;
        // A SysEx conflicts with every event of another track (ruling 453, point 2); within one track only its own place counts.
        if (inA.size() > 1 || inB.size() > 1 || cutAtSysEx(inA[0].events) != cutAtSysEx(inB[0].events)) unknown.insert({tick, -1});
    }
}

constexpr std::int64_t kNeverEnds = -1;

// notes() and after them the notes that never end, with the length kNeverEnds. notes() pairs the first note-on of a track,
// channel and pitch with the first note-off, so the last note-ons are the ones left over.
std::vector<Note> notesAndHanging(const Doc& d) {
    std::vector<Note> out = notes(d);
    std::map<std::tuple<std::int64_t, std::int64_t, std::int64_t>, std::size_t> ended;  // track, channel, pitch
    for (const Note& n : out) ++ended[{n[0], n[5], n[2]}];
    for (std::size_t t = 0; t < d.tracks.size(); ++t) {
        const auto track = static_cast<std::int64_t>(t);
        for (const Event& e : d.tracks[t].events) {
            if (!isNoteOn(e)) continue;
            auto& left = ended[{track, e.a, e.b}];
            if (left > 0) --left;
            else out.push_back(Note{track, e.tick, e.b, kNeverEnds, e.c, e.a});
        }
    }
    return out;
}

}  // namespace

const LayerSummary& LayerReport::layer(const std::string& name) const {
    for (std::size_t i = 0; i < kSmfLayerNames.size(); ++i)
        if (name == kSmfLayerNames[i]) return layers[i];
    return layers[0];
}

LayerReport layers(const Doc& a, const Doc& b, bool bytesIdentical) {
    LayerReport r;
    r.bytesIdentical = bytesIdentical;
    for (std::size_t i = 0; i < r.layers.size(); ++i) r.layers[i].heard = i >= static_cast<std::size_t>(kNotes);
    const std::int64_t ppqA = a.ppq > 0 ? a.ppq : 480, ppqB = b.ppq > 0 ? b.ppq : 480, shared = std::gcd(ppqA, ppqB);
    const Scale scaleA{ppqB / shared, ppqB / shared}, scaleB{ppqA / shared, ppqB / shared};
    std::vector<LayerChange> all;

    // Events as multisets by their whole value (tick in the common unit), whatever track holds them.
    std::map<std::string, std::vector<Item>> ea, eb;
    for (auto& it : eventItems(a, scaleA)) ea[it.key].push_back(it);
    for (auto& it : eventItems(b, scaleB)) eb[it.key].push_back(it);
    std::map<std::string, std::vector<const Item*>> lostByPair, addedByPair;
    for (const auto& [key, va] : ea) {
        const auto ib = eb.find(key);
        const std::size_t nb = ib == eb.end() ? 0 : ib->second.size();
        for (std::size_t i = nb; i < va.size(); ++i) lostByPair[va[i].pair].push_back(&va[i]);
    }
    for (const auto& [key, vb] : eb) {
        const auto ia = ea.find(key);
        const std::size_t na = ia == ea.end() ? 0 : ia->second.size();
        for (std::size_t i = na; i < vb.size(); ++i) addedByPair[vb[i].pair].push_back(&vb[i]);
    }
    for (const auto& [pair, lost] : lostByPair) {
        const auto ad = addedByPair.find(pair);
        const std::size_t both = ad == addedByPair.end() ? 0 : std::min(lost.size(), ad->second.size());
        for (std::size_t i = 0; i < both; ++i) all.push_back(change(a, lost[i]->layer, "changed", lost[i], ad->second[i]));
        for (std::size_t i = both; i < lost.size(); ++i) all.push_back(change(a, lost[i]->layer, "lost", lost[i], nullptr));
    }
    for (const auto& [pair, added] : addedByPair) {
        const auto lo = lostByPair.find(pair);
        const std::size_t both = lo == lostByPair.end() ? 0 : std::min(added.size(), lo->second.size());
        for (std::size_t i = both; i < added.size(); ++i) all.push_back(change(a, added[i]->layer, "added", nullptr, added[i]));
    }

    Places unknown;
    compareOrder(a, b, scaleA, scaleB, all, unknown);
    compareSysExOrder(a, b, scaleA, scaleB, unknown);
    for (const auto& [tick, channel] : unknown) {
        LayerPlace p;
        p.channel = channel;
        p.tick = tick / scaleA.shown;
        placeTick(a, p.tick, p.bar, p.beat, p.offset);
        r.orderUnknown.push_back(p);
    }

    // Notes by (channel, pitch, start); the same key with another length or velocity is "changed".
    using NoteKey = std::tuple<std::int64_t, std::int64_t, std::int64_t>;  // channel, pitch, onset
    std::map<NoteKey, std::vector<Item>> na, nb;
    const auto noteItems = [](const Doc& d, const Scale& scale, std::map<NoteKey, std::vector<Item>>& into) {
        for (const Note& x : notesAndHanging(d)) {
            Item it;
            it.layer = kNotes;
            it.track = x[0] >= 0 && x[0] < static_cast<std::int64_t>(d.tracks.size()) ? utf8FromLatin1(d.tracks[static_cast<std::size_t>(x[0])].name) : std::string();
            it.channel = static_cast<int>(x[5]);
            const bool ends = x[3] != kNeverEnds;
            it.tick = scale.inA(x[1]);
            it.exact = scale.exact(x[1]) && (!ends || scale.exact(x[3]));
            it.key = (ends ? std::to_string(scale.common(x[3])) : std::string("never")) + "/" + std::to_string(x[4]);
            Json v = Json::array();  // channel, pitch, start, length, velocity
            for (std::int64_t f : {x[5], x[2], it.tick}) v.push(Json(f));
            v.push(ends ? Json(scale.inA(x[3])) : Json());
            v.push(Json(x[4]));
            it.value = v;
            into[{x[5], x[2], scale.common(x[1])}].push_back(std::move(it));
        }
        for (auto& [k, v] : into) std::stable_sort(v.begin(), v.end(), [](const Item& p, const Item& q) { return p.key < q.key; });
    };
    noteItems(a, scaleA, na);
    noteItems(b, scaleB, nb);
    std::vector<NoteKey> keys;
    for (const auto& [k, v] : na) keys.push_back(k);
    for (const auto& [k, v] : nb) keys.push_back(k);
    std::stable_sort(keys.begin(), keys.end());  // equal keys are the same key (unique below)
    keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
    static const std::vector<Item> none;
    for (const NoteKey& k : keys) {
        const auto ia = na.find(k);
        const auto ib = nb.find(k);
        const auto& va = ia == na.end() ? none : ia->second;
        const auto& vb = ib == nb.end() ? none : ib->second;
        std::vector<const Item*> ra, rb;  // left after the exact matches (by length and velocity)
        std::size_t i = 0, j = 0;
        while (i < va.size() || j < vb.size()) {
            if (j == vb.size() || (i < va.size() && va[i].key < vb[j].key)) ra.push_back(&va[i++]);
            else if (i == va.size() || vb[j].key < va[i].key) rb.push_back(&vb[j++]);
            else { ++i; ++j; }
        }
        const std::size_t pairs = std::min(ra.size(), rb.size());
        for (std::size_t p = 0; p < pairs; ++p) all.push_back(change(a, kNotes, "changed", ra[p], rb[p]));
        for (std::size_t p = pairs; p < ra.size(); ++p) all.push_back(change(a, kNotes, "lost", ra[p], nullptr));
        for (std::size_t p = pairs; p < rb.size(); ++p) all.push_back(change(a, kNotes, "added", nullptr, rb[p]));
    }

    // Track names (scope file): names only in one file are lost or added; the order of the names both have is one change.
    const std::vector<std::string> namesA = trackNames(a), namesB = trackNames(b);
    // A name only in A and a name only in B, taken in file order, are one rename ("changed"); the rest are lost or added.
    // The order is one change when A's names, with the renames applied, are not in B's order.
    const auto only = [](const std::vector<std::string>& order, std::vector<std::string> other) {
        std::vector<std::string> out;
        for (const auto& n : order) {
            auto at = std::find(other.begin(), other.end(), n);
            if (at == other.end()) out.push_back(n);
            else other.erase(at);
        }
        return out;
    };
    const auto onlyA = only(namesA, namesB), onlyB = only(namesB, namesA);
    const auto fileChange = [&](const char* kind, Json va, Json vb) {
        LayerChange c;
        c.layer = kSmfLayerNames[kMetadata];
        c.kind = kind;
        c.a = std::move(va);
        c.b = std::move(vb);
        all.push_back(std::move(c));
    };
    const std::size_t renames = std::min(onlyA.size(), onlyB.size());
    for (std::size_t i = 0; i < renames; ++i) fileChange("changed", Json("track name " + onlyA[i]), Json("track name " + onlyB[i]));
    for (std::size_t i = renames; i < onlyA.size(); ++i) fileChange("lost", Json("track name " + onlyA[i]), Json());
    for (std::size_t i = renames; i < onlyB.size(); ++i) fileChange("added", Json(), Json("track name " + onlyB[i]));
    std::vector<std::string> mappedA, keptB;
    std::size_t nextA = 0;
    for (const auto& n : namesA) {
        if (nextA < onlyA.size() && n == onlyA[nextA]) {
            if (nextA < renames) mappedA.push_back(onlyB[nextA]);
            ++nextA;
        } else {
            mappedA.push_back(n);
        }
    }
    std::size_t nextB = 0;
    for (const auto& n : namesB) {
        if (nextB < onlyB.size() && n == onlyB[nextB]) {
            if (nextB < renames) keptB.push_back(n);
            ++nextB;
        } else {
            keptB.push_back(n);
        }
    }
    if (mappedA != keptB) {
        Json va = Json::array(), vb = Json::array();
        for (const auto& n : mappedA) va.push(n);
        for (const auto& n : keptB) vb.push(n);
        fileChange("changed", va, vb);
    }

    std::stable_sort(all.begin(), all.end(), [](const LayerChange& x, const LayerChange& y) {
        return std::tie(x.tick, x.track, x.channel, x.kind) < std::tie(y.tick, y.track, y.channel, y.kind);
    });
    for (auto& c : all)
        for (std::size_t i = 0; i < kSmfLayerNames.size(); ++i)
            if (c.layer == kSmfLayerNames[i]) r.layers[i].changes.push_back(c);
    bool heard = false;
    for (std::size_t i = static_cast<std::size_t>(kNotes); i < r.layers.size(); ++i) heard = heard || !r.layers[i].changes.empty();
    r.layerOutcome = heard ? "sounding" : !r.orderUnknown.empty() ? "order_unknown" : !r.layers[kNotation].changes.empty() ? "structure_only" : !r.layers[kMetadata].changes.empty() ? "metadata_only" : "identical";
    return r;
}

Json layersJson(const LayerReport& r) {
    Json j = Json::object();
    j["schema"] = kSmfLayersSchema;
    j["layer_outcome"] = r.layerOutcome;
    j["bytes_identical"] = r.bytesIdentical;
    Json ls = Json::object();
    for (std::size_t i = 0; i < kSmfLayerNames.size(); ++i) {
        const LayerSummary& s = r.layers[i];
        Json l = Json::object();
        l["heard"] = s.heard;
        l["count"] = static_cast<std::int64_t>(s.changes.size());
        Json changes = Json::array();
        for (const LayerChange& c : s.changes) {
            Json x = Json::object();
            x["kind"] = c.kind;
            x["track"] = c.track;
            x["channel"] = c.channel;
            x["tick"] = Json(c.tick);
            x["bar"] = c.bar;
            x["beat"] = c.beat;
            x["offset"] = Json(c.offset);
            x["exact"] = c.exact;
            if (c.bar == 0) x["scope"] = "file";
            x["a"] = c.a;
            x["b"] = c.b;
            changes.push(x);
        }
        l["changes"] = changes;
        ls[kSmfLayerNames[i]] = l;
    }
    j["layers"] = ls;
    Json unknown = Json::array();
    for (const LayerPlace& p : r.orderUnknown) {
        Json x = Json::object();
        x["channel"] = p.channel;
        x["tick"] = Json(p.tick);
        x["bar"] = p.bar;
        x["beat"] = p.beat;
        x["offset"] = Json(p.offset);
        unknown.push(x);
    }
    j["order_unknown"] = unknown;
    Json notCompared = Json::array();
    for (const char* code : kSmfNotCompared) notCompared.push(Json(code));
    j["not_compared"] = notCompared;
    return j;
}

}  // namespace mg::midi::doc
