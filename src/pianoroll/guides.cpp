// Layered piano roll scale and chord guides (MG-425). Qt-free.
#include "midigenesis/pianoroll/guides.h"

#include <algorithm>

#include "midigenesis/pianoroll/scene.h"
#include "midigenesis/theory/theory.h"

namespace mg::roll {

namespace {

std::vector<int> normalised(std::vector<int> pcs) {
    for (int& p : pcs) p = ((p % 12) + 12) % 12;
    std::sort(pcs.begin(), pcs.end());
    pcs.erase(std::unique(pcs.begin(), pcs.end()), pcs.end());
    return pcs;
}

GuideRegion scaleRegion(const KeySignature& k, Tick start, Tick end) {
    GuideRegion r;
    r.kind = GuideKind::Scale;
    r.start = start;
    r.end = end;
    const int tonic = ((k.tonic % 12) + 12) % 12;
    r.label = theory::spellPitchClass(tonic, theory::keyPrefersFlats(tonic, k.scale)) + " " + k.scale;
    auto s = theory::findScale(k.scale);
    if (s.ok()) {
        r.pitchClasses = normalised(theory::scalePitchClasses(tonic, s.value()));
        r.emphasis = tonic;
    } else {
        r.known = false;
    }
    return r;
}

}  // namespace

std::vector<GuideRegion> harmonyRegions(const Composition& song) {
    std::vector<GuideRegion> out;
    // Key regions.
    std::vector<KeyChange> changes = song.keyChanges;
    std::stable_sort(changes.begin(), changes.end(), [](const KeyChange& a, const KeyChange& b) { return a.bar < b.bar; });
    std::vector<std::pair<Tick, KeySignature>> keys{{0, song.key}};
    for (const auto& kc : changes) {
        if (kc.bar < 0) continue;
        const Tick t = song.timeMap.barToTick(kc.bar);
        while (!keys.empty() && keys.back().first >= t) keys.pop_back();  // later change at the same position wins
        keys.push_back({t, kc.key});
    }
    for (std::size_t i = 0; i < keys.size(); ++i) {
        const Tick end = i + 1 < keys.size() ? keys[i + 1].first : kMaxTick;
        if (end > keys[i].first) out.push_back(scaleRegion(keys[i].second, keys[i].first, end));
    }
    // Chord regions.
    std::vector<const ChordEvent*> chords;
    for (const auto& c : song.chords)
        if (c.duration > 0) chords.push_back(&c);
    std::stable_sort(chords.begin(), chords.end(), [](const ChordEvent* a, const ChordEvent* b) { return a->start < b->start; });
    for (std::size_t i = 0; i < chords.size(); ++i) {
        const ChordEvent& c = *chords[i];
        Tick end = c.start + c.duration;
        if (i + 1 < chords.size()) end = std::min(end, chords[i + 1]->start);
        if (end <= c.start) continue;
        GuideRegion r;
        r.kind = GuideKind::Chord;
        r.start = c.start;
        r.end = end;
        std::vector<int> pcs = c.pitchClasses;
        pcs.push_back(c.root);
        r.pitchClasses = normalised(pcs);
        r.emphasis = ((c.root % 12) + 12) % 12;
        r.label = c.symbol.empty() ? theory::spellPitchClass(r.emphasis, false) : c.symbol;
        out.push_back(std::move(r));
    }
    return out;
}

DrawList guideLayer(const std::vector<GuideRegion>& regions, const GuideSettings& settings, const Viewport& vp,
                    const RenderTheme& theme) {
    DrawList dl;
    dl.width = int(vp.width);
    dl.height = int(vp.height);
    if (!settings.any()) return dl;
    Rgba scaleInk = theme.gridBeat;
    scaleInk.a = 160;
    Rgba chordInk = theme.selection;
    chordInk.a = 90;
    // Style order: scale fill, scale emphasis, chord fill, chord emphasis, labels.
    dl.styles = {{scaleInk, scaleInk, FillPattern::Dots, Outline::None},
                 {{0, 0, 0, 0}, theme.gridBar, FillPattern::Dots, Outline::Thick},
                 {chordInk, chordInk, FillPattern::Diagonal, Outline::None},
                 {{0, 0, 0, 0}, theme.selection, FillPattern::Diagonal, Outline::Thick},
                 {theme.text, theme.text, FillPattern::Solid, Outline::None}};
    DrawBatch fill[2], emph[2], text;
    for (int k = 0; k < 2; ++k) {
        fill[k].layer = emph[k].layer = DrawLayer::Background;
        fill[k].kind = emph[k].kind = CmdKind::Rects;
        fill[k].style = std::uint32_t(2 * k);
        emph[k].style = std::uint32_t(2 * k + 1);
    }
    text.layer = DrawLayer::Label;
    text.kind = CmdKind::Texts;
    text.style = 4;
    // Visible rows.
    int topPitch = kMaxPitch, bottomPitch = kMinPitch;
    for (int p = kMinPitch; p <= kMaxPitch; ++p) {
        const std::int64_t y = vp.yOfPitch(p);
        if (y + vp.rowHeight > 0 && y < vp.height) {
            topPitch = std::min(topPitch, p);
            bottomPitch = std::max(bottomPitch, p);
        }
    }
    for (const GuideRegion& r : regions) {
        const int k = r.kind == GuideKind::Scale ? 0 : 1;
        if ((k == 0 && !settings.scale) || (k == 1 && !settings.chord)) continue;
        const std::int64_t x0 = std::max<std::int64_t>(0, vp.xOfTick(r.start));
        const std::int64_t x1 = r.end >= kMaxTick ? vp.width : std::min<std::int64_t>(vp.width, vp.xOfTick(r.end));
        if (x1 <= x0) continue;  // not visible (bounded work: nothing outside the view)
        text.texts.push_back({std::int32_t(x0 + 2), k == 0 ? 0 : 12, k == 0 ? "Key: " + r.label : r.label});
        if (topPitch > bottomPitch) continue;
        for (int p = topPitch; p <= bottomPitch; ++p) {
            const int pc = p % 12;
            if (!std::binary_search(r.pitchClasses.begin(), r.pitchClasses.end(), pc)) continue;
            const std::int64_t y = vp.yOfPitch(p);
            const std::int64_t y0 = std::max<std::int64_t>(0, y), y1 = std::min<std::int64_t>(vp.height, y + vp.rowHeight);
            if (y1 <= y0) continue;
            const RectCmd rc{std::int32_t(x0), std::int32_t(y0), std::int32_t(x1 - x0), std::int32_t(y1 - y0), 0};
            fill[k].rects.push_back(rc);
            if (pc == r.emphasis) emph[k].rects.push_back(rc);
        }
    }
    for (int k = 0; k < 2; ++k) {
        if (!fill[k].rects.empty()) dl.batches.push_back(std::move(fill[k]));
        if (!emph[k].rects.empty()) dl.batches.push_back(std::move(emph[k]));
    }
    if (!text.texts.empty()) dl.batches.push_back(std::move(text));
    return dl;
}

DrawList withGuides(const DrawList& base, const DrawList& guides) {
    if (guides.batches.empty()) return base;
    DrawList out = base;
    const std::uint32_t offset = std::uint32_t(out.styles.size());
    out.styles.insert(out.styles.end(), guides.styles.begin(), guides.styles.end());
    // Insert point: after the leading Background batches of the base.
    auto it = out.batches.begin();
    while (it != out.batches.end() && it->layer == DrawLayer::Background) ++it;
    std::vector<DrawBatch> rects, texts;
    for (DrawBatch b : guides.batches) {
        b.style += offset;
        (b.kind == CmdKind::Texts ? texts : rects).push_back(std::move(b));
    }
    it = out.batches.insert(it, rects.begin(), rects.end());
    out.batches.insert(out.batches.end(), texts.begin(), texts.end());
    return out;
}

std::string describeGuides(const std::vector<GuideRegion>& regions, const GuideSettings& settings, Tick at) {
    if (!settings.any()) return "Guides off.";
    const GuideRegion* key = nullptr;
    const GuideRegion* ch = nullptr;
    for (const auto& r : regions)
        if (at >= r.start && at < r.end) (r.kind == GuideKind::Scale ? key : ch) = &r;
    std::string s = "Guides:";
    bool first = true;
    auto part = [&](const std::string& p) {
        s += (first ? " " : "; ") + p;
        first = false;
    };
    if (settings.scale) part(key ? "key " + key->label + (key->known ? "" : " (unknown scale)") : std::string("no key"));
    if (settings.chord) {
        if (!ch) {
            part("no chord");
        } else {
            std::string tones;
            for (int pc : ch->pitchClasses) tones += (tones.empty() ? "" : " ") + theory::spellPitchClass(pc, false);
            part("chord " + ch->label + " (" + tones + ")");
        }
    }
    return s + ".";
}

}  // namespace mg::roll
