// MG-1609 idea clips into a song form. See midigenesis/arrange/clip_form.h.
#include "midigenesis/arrange/clip_form.h"

#include <algorithm>
#include <cctype>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/core/provenance_rights.h"

namespace mg::arrange {
namespace {

Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

Result<ws::Snapshot> readVersion(ws::WorkspaceService& s, const std::string& version) {
    if (version.rfind("rev_", 0) == 0) return s.snapshotAt(version);
    if (s.findVersionName(version).ok()) return s.snapshotNamed(version);
    return s.snapshot(version);
}

std::string defaultLabel(const std::string& type, int n) {
    std::string t = type;
    if (!t.empty()) t[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(t[0])));
    return t + " " + std::to_string(n);
}

bool sameMeter(const MeterChange& a, const MeterChange& b) { return a.numerator == b.numerator && a.denominator == b.denominator; }

}  // namespace

Result<std::vector<ClipSource>> resolveClips(ws::WorkspaceService& service, const std::vector<IdeaClip>& clips) {
    std::vector<ClipSource> out;
    std::set<std::string> ids;
    for (const auto& c : clips) {
        if (c.id.empty() || c.id.size() > kMaxClipIdBytes || !ids.insert(c.id).second)
            return fail("arrange.clip_unknown", "clip ids must be 1..64 bytes and unique ('" + c.id + "')");
        auto snap = readVersion(service, c.version);
        if (!snap) {
            if (snap.error().code.rfind("ws.blob.", 0) == 0 || snap.error().code.rfind("ws.envelope.", 0) == 0) return snap.error();
            return fail("arrange.clip_unknown", "clip '" + c.id + "': no version, named version or branch '" + c.version + "'");
        }
        const Composition& song = snap->envelope.score;
        if (c.startBar < 0 || c.bars < 1 || c.bars > kMaxClipBars || c.startBar + c.bars > std::max(song.totalBars(), 1))
            return fail("arrange.clip_range", "clip '" + c.id + "': bars " + std::to_string(c.startBar + 1) + ".." +
                                                  std::to_string(c.startBar + c.bars) + " are not inside its version (" +
                                                  std::to_string(song.totalBars()) + " bars; a clip has 1..64 bars)");
        out.push_back(ClipSource{c.id, song, c.startBar, c.bars});
    }
    return out;
}

Result<ClipArrangement> arrangeClips(const Composition& head, const std::vector<ClipSource>& clips, const std::vector<FormSlot>& form) {
    if (form.empty()) return fail("arrange.form_empty", "the form has no section");
    if (form.size() > kMaxFormSlots) return fail("arrange.form_limit", "a form has at most 64 sections");
    if (head.timeMap.meters().size() > 1) return fail("arrange.clip_meter", "the song changes metre; arranging needs one metre");
    const MeterChange meter = head.timeMap.meterAtBar(0);
    const Tick barTicks = head.timeMap.ticksPerBar(0);
    std::map<std::string, const ClipSource*> byId;
    for (const auto& c : clips) byId[c.id] = &c;
    int total = 0;
    for (const auto& slot : form) {
        auto it = byId.find(slot.clip);
        if (it == byId.end()) return fail("arrange.clip_unknown", "the form names clip '" + slot.clip + "', which was not collected");
        if (slot.type.empty() || slot.type.size() > kMaxSectionTypeBytes || slot.name.size() > kMaxSectionNameBytes)
            return fail("arrange.form_limit", "a section type has 1..32 bytes and a section name at most 64");
        total += it->second->bars;
    }
    if (total > kMaxFormBars) return fail("arrange.form_limit", "the form has " + std::to_string(total) + " bars; at most 1,024");
    for (const auto& c : clips) {
        if (c.song.timeMap.ppq() != head.timeMap.ppq())
            return fail("arrange.clip_meter", "clip '" + c.id + "' uses another time resolution than the song");
        for (int b = c.startBar; b < c.startBar + c.bars; ++b)
            if (!sameMeter(c.song.timeMap.meterAtBar(b), meter))
                return fail("arrange.clip_meter", "clip '" + c.id + "' bar " + std::to_string(b + 1) + " is in " +
                                                      std::to_string(c.song.timeMap.meterAtBar(b).numerator) + "/" +
                                                      std::to_string(c.song.timeMap.meterAtBar(b).denominator) + "; the song is in " +
                                                      std::to_string(meter.numerator) + "/" + std::to_string(meter.denominator));
    }

    ClipArrangement a;
    a.song = head;
    for (auto& t : a.song.tracks) t.notes.clear();
    a.song.chords.clear();
    a.song.sections.clear();
    std::map<std::string, char> letters;
    std::map<std::string, int> typeCount;
    int bar = 0;
    for (const auto& slot : form) {
        const ClipSource& c = *byId.at(slot.clip);
        keepImportOrigin(a.song, c.song);  // MG-4036
        if (!letters.count(c.id)) {
            letters[c.id] = static_cast<char>('A' + static_cast<int>(letters.size() % 26));
            a.clips.push_back(c.id);
        }
        a.form += letters[c.id];
        const Tick cs = c.song.timeMap.barToTick(c.startBar), ce = c.song.timeMap.barToTick(c.startBar + c.bars);
        const Tick shift = static_cast<Tick>(bar) * barTicks - cs;
        for (const auto& ct : c.song.tracks) {
            Track* t = a.song.findTrack(ct.id);
            if (!t) {
                Track nt = ct;
                nt.notes.clear();
                nt.controls.clear();
                nt.locked = false;
                a.song.tracks.push_back(nt);
                if (a.song.nextId <= ct.id) a.song.nextId = ct.id + 1;
                t = &a.song.tracks.back();
            }
            for (const auto& n : ct.notes) {
                if (n.start < cs || n.start >= ce) continue;
                Note m = n;
                if (m.end() > ce) { m.duration = ce - m.start; ++a.shortened; }
                m.start += shift;
                m.locked = false;
                m.id = a.song.allocateId();
                t->notes.push_back(m);
            }
        }
        for (const auto& ch : c.song.chords) {
            if (ch.start < cs || ch.start >= ce) continue;
            ChordEvent m = ch;
            if (m.start + m.duration > ce) { m.duration = ce - m.start; ++a.shortened; }
            m.start += shift;
            m.locked = false;
            a.song.chords.push_back(m);
        }
        Section s;
        s.type = slot.type;
        s.label = slot.name.empty() ? defaultLabel(slot.type, ++typeCount[slot.type]) : slot.name;
        s.startBar = bar;
        s.bars = c.bars;
        a.song.sections.push_back(s);
        bar += c.bars;
    }
    for (auto& t : a.song.tracks) t.sortEvents();
    std::stable_sort(a.song.chords.begin(), a.song.chords.end(), [](const ChordEvent& x, const ChordEvent& y) { return x.start < y.start; });
    return a;
}

Result<ws::CommitResult> storeClipArrangement(ws::DocumentBridge& bridge, std::string_view baseToken, const ClipArrangement& a) {
    const std::string reason = "arrange clips: form " + a.form;
    auto env = ws::envelopeWithScore(bridge.head().envelope, a.song, reason);
    if (!env) return env.error();
    return bridge.commitEnvelope(std::move(env).take(), ws::ChangeKind::ManualEdit, baseToken, reason, bridge.branchId());
}

}  // namespace mg::arrange
