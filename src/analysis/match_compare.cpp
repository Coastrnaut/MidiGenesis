// MG-3676: two event matchers side by side on one step (see match_compare.h).
#include "midigenesis/analysis/match_compare.h"

namespace mg::analysis::match {

Json stepNumbers(const std::vector<midi::NoteEvent>& fin, const std::vector<midi::NoteEvent>& parent,
                 const std::vector<midi::NoteEvent>* original, const sound::Keymap* keymap, const midi::Matcher& m) {
    const auto r = midi::matchEvents(parent, fin, m);
    std::int64_t changed = 0;
    for (const auto& p : r.pairing.pairs)
        if (p.kind != "exact" || p.velocityChanged || p.lengthChanged) ++changed;
    changed += static_cast<std::int64_t>(r.pairing.unresolvedA.size() + r.pairing.unresolvedB.size());
    Json n = Json::object();
    n["pairs"] = static_cast<std::int64_t>(r.pairing.pairs.size());
    n["unresolved_a"] = static_cast<std::int64_t>(r.pairing.unresolvedA.size());
    n["unresolved_b"] = static_cast<std::int64_t>(r.pairing.unresolvedB.size());
    n["ambiguous"] = static_cast<std::int64_t>(r.ambiguousA + r.ambiguousB);
    n["changed_gross"] = changed;
    if (keymap) {
        const Json s = sound::silentNew(*keymap, fin, parent, original, {}, false, {}, m.tolerance, &m);
        for (const char* k : {"silent_new", "unknown_new", "unresolved_new"}) n[k] = s[k];
    }
    return n;
}

Json compareStep(const std::vector<midi::NoteEvent>& fin, const std::vector<midi::NoteEvent>& parent,
                 const std::vector<midi::NoteEvent>* original, const sound::Keymap* keymap,
                 const midi::Matcher& oldMatcher, const midi::Matcher& newMatcher) {
    const Json a = stepNumbers(fin, parent, original, keymap, oldMatcher);
    const Json b = stepNumbers(fin, parent, original, keymap, newMatcher);
    JsonArray changed;  // the objects are std::map based, so the keys come out sorted
    for (const auto& [k, v] : a.asObject())
        if (!(b[k] == v)) changed.push_back(k);
    Json row = Json::object();
    row["old"] = a;
    row["new"] = b;
    row["changed"] = Json(changed);
    return row;
}

}  // namespace mg::analysis::match
