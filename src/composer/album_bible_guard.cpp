// MG-1984: album bible guard (see the header).
#include "midigenesis/composer/album_bible_guard.h"

#include <algorithm>
#include <cctype>
#include <set>

#include "midigenesis/theory/theory.h"

namespace mg::album {

namespace {

std::string lower(std::string s) {
    for (auto& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}

std::string canonicalMode(std::string m) {
    m = lower(std::move(m));
    if (m == "ionian") return "major";
    if (m == "aeolian") return "minor";
    return m;
}

// Keys compared as keys, not as text: tonic pitch class (A# = Bb) and mode (major = ionian, minor = aeolian).
bool sameKeyText(const std::string& a, const std::string& b) {
    auto ka = parseAlbumKey(a), kb = parseAlbumKey(b);
    if (!ka.ok() || !kb.ok()) return a == b;
    return ka->tonic == kb->tonic && canonicalMode(ka->mode) == canonicalMode(kb->mode);
}

bool pitched(const mg::Track& t) {
    return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel;
}

const char* kChecks[] = {"key", "motif", "register", "name"};
int checkRank(const std::string& c) {
    for (int i = 0; i < 4; ++i)
        if (c == kChecks[i]) return i;
    return 4;
}

}  // namespace

std::vector<BibleFinding> checkBible(const BibleCandidate& c) {
    const Album& a = c.album;
    std::set<std::string> motifs, parts;
    for (const auto& m : a.bible.motifs) motifs.insert(m.name);
    for (const auto& p : a.bible.palette) parts.insert(lower(p.part));
    std::vector<std::pair<std::size_t, BibleFinding>> out;  // track position, finding
    for (std::size_t i = 0; i < a.tracks.size(); ++i) {
        const auto& t = a.tracks[i];
        const auto add = [&](const char* check, std::string item, std::string message) {
            out.push_back({i, {check, t.id, std::move(item), std::move(message)}});
        };
        // keys
        if (std::none_of(a.bible.keys.begin(), a.bible.keys.end(), [&](const std::string& k) { return sameKeyText(k, t.key); }))
            add("key", t.key, "track key '" + t.key + "' is not a bible key");
        const std::optional<Composition>* song = i < c.songs.size() ? &c.songs[i] : nullptr;
        if (song && *song) {
            auto k = parseAlbumKey(t.key);
            const KeySignature& sk = (*song)->key;
            if (!k.ok() || k->tonic != sk.tonic || canonicalMode(k->mode) != canonicalMode(sk.scale))
                add("key", t.key, "the song's key is not the track key '" + t.key + "'");
        }
        // motifs
        if (t.motif && !motifs.count(*t.motif)) add("motif", *t.motif, "motif '" + *t.motif + "' is not a bible motif");
        if (song && *song) {
            // registers
            for (const auto& part : (*song)->tracks) {
                if (!pitched(part)) continue;
                const auto inst = theory::instrumentForTrack(part.role, part.program);
                if (!inst.profile) continue;
                int outside = 0;
                for (const auto& n : part.notes)
                    if (n.pitch < inst.profile->low || n.pitch > inst.profile->high) ++outside;
                if (outside > 0)
                    add("register", part.name, std::to_string(outside) + " note(s) of part '" + part.name + "' lie outside " +
                                                   theory::midiPitchName(inst.profile->low) + ".." + theory::midiPitchName(inst.profile->high));
            }
            // names: song parts
            if (!parts.empty())
                for (const auto& part : (*song)->tracks)
                    if (!parts.count(lower(part.name))) add("name", part.name, "part '" + part.name + "' is not a palette part");
        }
        // names: referenced motif names
        if (t.motif && !motifs.count(*t.motif)) add("name", *t.motif, "the referenced motif name '" + *t.motif + "' does not exist in the bible");
    }
    std::stable_sort(out.begin(), out.end(), [](const auto& x, const auto& y) {
        if (x.first != y.first) return x.first < y.first;
        const int cx = checkRank(x.second.check), cy = checkRank(y.second.check);
        if (cx != cy) return cx < cy;
        return x.second.item < y.second.item;
    });
    std::vector<BibleFinding> f;
    for (auto& [pos, x] : out) f.push_back(std::move(x));
    return f;
}

BibleGuardResult guardBible(const BibleCandidate& c, const BibleRepair& repair) {
    BibleGuardResult r;
    r.candidate = c;
    r.firstFindings = checkBible(c);
    r.findings = r.firstFindings;
    if (r.firstFindings.empty()) {
        r.outcome = "passed";
        return r;
    }
    // Exactly one repair turn (kBibleGuardRepairTurns): one call, one recheck, no second call.
    std::optional<BibleCandidate> repaired;
    if (repair) {
        r.repairTurns = kBibleGuardRepairTurns;
        repaired = repair(c, r.firstFindings);
    }
    if (repaired) {
        r.candidate = std::move(*repaired);
        r.findings = checkBible(r.candidate);
    }
    r.outcome = repaired && r.findings.empty() ? "repaired" : "failed_after_repair";
    return r;
}

Json bibleFindingsJson(const std::vector<BibleFinding>& f) {
    Json a = Json::array();
    for (const auto& x : f) {
        Json o = Json::object();
        o["check"] = x.check;
        o["track"] = x.track;
        o["item"] = x.item;
        o["message"] = x.message;
        a.push(o);
    }
    return a;
}

Json bibleGuardJson(const BibleGuardResult& r) {
    Json j = Json::object();
    j["schema"] = kBibleGuardSchema;
    j["outcome"] = r.outcome;
    j["repair_turns"] = Json(r.repairTurns);
    j["first_findings"] = bibleFindingsJson(r.firstFindings);
    j["findings"] = bibleFindingsJson(r.findings);
    j["statement"] = "The album plan and its songs checked against the album bible (keys, motifs, registers, names), "
                     "with at most one repair turn.";
    return j;
}

}  // namespace mg::album
