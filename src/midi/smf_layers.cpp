// See midi/smf_layers.h (MG-3335).
#include "midigenesis/midi/smf_layers.h"

#include <algorithm>
#include <iterator>
#include <map>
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
                const std::string text = fromHex(e.hex);
                if (startsWith(text, "mg:chord ") || startsWith(text, "mg:role ") || startsWith(text, "mg:key ")) return kNotation;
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

struct Item {
    int layer = 0;
    std::string track;
    int channel = -1;
    std::int64_t tick = 0;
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

// Every non-note event of `d` except the track names (compared as a list) with its tick scaled by num / den.
std::vector<Item> eventItems(const Doc& d, std::int64_t num, std::int64_t den) {
    std::vector<Item> out;
    for (const Track& t : d.tracks) {
        for (const Event& e : t.events) {
            const int layer = layerOf(e);
            if (layer < 0 || isName(e)) continue;
            Item it;
            it.layer = layer;
            it.track = utf8FromLatin1(t.name);
            it.channel = channelOf(e);
            it.tick = e.tick * num / den;
            it.exact = (e.tick * num) % den == 0;
            Event scaled = e;
            scaled.tick = it.tick;
            it.value = eventJson(e);
            it.key = eventJson(scaled).dump();
            it.pair = std::to_string(layer) + "|" + std::to_string(it.tick) + "|" + std::to_string(it.channel) + "|" +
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
    const std::int64_t num = a.ppq > 0 ? a.ppq : 480, den = b.ppq > 0 ? b.ppq : 480;
    std::vector<LayerChange> all;

    // Events as multisets by their whole value (tick at A's PPQ), whatever track holds them.
    std::map<std::string, std::vector<Item>> ea, eb;
    for (auto& it : eventItems(a, 1, 1)) ea[it.key].push_back(it);
    for (auto& it : eventItems(b, num, den)) eb[it.key].push_back(it);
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

    // Notes by (channel, pitch, start); the same key with another length or velocity is "changed".
    using NoteKey = std::tuple<std::int64_t, std::int64_t, std::int64_t>;  // channel, pitch, onset
    std::map<NoteKey, std::vector<Item>> na, nb;
    const auto noteItems = [](const Doc& d, std::int64_t n, std::int64_t m, std::map<NoteKey, std::vector<Item>>& into) {
        for (const Note& x : notes(d)) {
            Item it;
            it.layer = kNotes;
            it.track = x[0] >= 0 && x[0] < static_cast<std::int64_t>(d.tracks.size()) ? utf8FromLatin1(d.tracks[static_cast<std::size_t>(x[0])].name) : std::string();
            it.channel = static_cast<int>(x[5]);
            it.tick = x[1] * n / m;
            it.exact = (x[1] * n) % m == 0;
            const std::int64_t length = x[3] * n / m;
            it.key = std::to_string(length) + "/" + std::to_string(x[4]);
            Json v = Json::array();
            for (std::int64_t f : {x[5], x[2], it.tick, length, x[4]}) v.push(Json(f));  // channel, pitch, start, length, velocity
            it.value = v;
            into[{x[5], x[2], it.tick}].push_back(std::move(it));
        }
        for (auto& [k, v] : into) std::stable_sort(v.begin(), v.end(), [](const Item& p, const Item& q) { return p.key < q.key; });
    };
    noteItems(a, 1, 1, na);
    noteItems(b, num, den, nb);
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
    r.layerOutcome = heard ? "sounding" : !r.layers[kNotation].changes.empty() ? "structure_only" : !r.layers[kMetadata].changes.empty() ? "metadata_only" : "identical";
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
    return j;
}

}  // namespace mg::midi::doc
