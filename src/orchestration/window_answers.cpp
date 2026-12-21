// The record of a window's answers (MG-3818, MG-3819). Contracts: specs/3818-*/contracts/repair-record.md and
// specs/3819-*/contracts/note-origins.md.
#include "midigenesis/orchestration/window_answers.h"

#include <algorithm>
#include <cstdlib>
#include <limits>
#include <set>
#include <utility>

#include "midigenesis/ai/sent_names.h"

namespace mg::orch {

namespace {

constexpr std::array<const char*, 5> kAddFields = {"track", "start", "duration", "pitch", "velocity"};
constexpr std::array<const char*, 4> kModifyFields = {"start", "duration", "pitch", "velocity"};

// The entries of one list of an answer's patch; empty when the answer has no such list.
JsonArray entriesOf(const Json& answer, const char* list) {
    const Json& entries = answer["patch"][list];
    return entries.isArray() ? entries.asArray() : JsonArray{};
}

struct AddedNote {
    std::array<std::string, 5> fields;  // in the order of kAddFields
    std::int64_t start = 0, pitch = 0;
};
AddedNote addedNote(const Json& entry, const ai::SentTrackNames& names) {
    AddedNote n;
    for (std::size_t f = 0; f < kAddFields.size(); ++f) n.fields[f] = entry[kAddFields[f]].dump();
    if (entry["track"].isString())
        if (const auto found = names.tracksNamed(entry["track"].asString()); found.size() == 1) n.fields[0] = std::to_string(found.front());
    n.start = entry["start"].asInt();
    n.pitch = entry["pitch"].asInt();
    return n;
}

// The numbers of the entries of one list that some issue names.
std::set<std::size_t> namedEntries(const std::vector<IngestIssue>& issues, const char* prefix) {
    std::set<std::size_t> named;
    for (const auto& i : issues)
        if (const auto number = issueEntryNumber(i.path, prefix)) named.insert(*number);
    return named;
}

void compareAdded(const ai::SentTrackNames& names, const Json& rejected, const std::vector<IngestIssue>& issues, const Json& repaired, RepairComparison& out) {
    std::vector<AddedNote> before, after;
    for (const Json& e : entriesOf(rejected, "add")) before.push_back(addedNote(e, names));
    for (const Json& e : entriesOf(repaired, "add")) after.push_back(addedNote(e, names));
    const std::set<std::size_t> named = namedEntries(issues, "/patch/add/");
    constexpr std::size_t kNone = std::numeric_limits<std::size_t>::max();
    std::vector<std::size_t> match(before.size(), kNone);
    std::vector<bool> used(after.size(), false);
    // One pass over the entries that have no match yet: the unused note of the repair that `distance` puts nearest (< 0 = not
    // a match). The lower number goes first, on both sides.
    const auto pass = [&](const auto& distance) {
        for (std::size_t i = 0; i < before.size(); ++i) {
            if (named.count(i) || match[i] != kNone) continue;
            std::int64_t best = -1;
            for (std::size_t k = 0; k < after.size(); ++k) {
                const std::int64_t d = used[k] ? -1 : distance(before[i], after[k]);
                if (d >= 0 && (best < 0 || d < best)) {
                    best = d;
                    match[i] = k;
                }
            }
            if (match[i] != kNone) used[match[i]] = true;
        }
    };
    pass([](const AddedNote& a, const AddedNote& b) -> std::int64_t { return a.fields == b.fields ? 0 : -1; });
    pass([](const AddedNote& a, const AddedNote& b) -> std::int64_t {
        return a.fields[0] == b.fields[0] && a.fields[1] == b.fields[1] ? std::abs(a.pitch - b.pitch) : -1;
    });
    pass([](const AddedNote& a, const AddedNote& b) -> std::int64_t {
        return a.fields[0] == b.fields[0] && a.fields[3] == b.fields[3] ? std::abs(a.start - b.start) : -1;
    });
    for (std::size_t i = 0; i < before.size(); ++i) {
        if (named.count(i)) continue;
        AnswerEntry entry{"added note", i, {}};
        if (match[i] == kNone) {
            out.removed.push_back(std::move(entry));
            continue;
        }
        for (std::size_t f = 0; f < kAddFields.size(); ++f)
            if (before[i].fields[f] != after[match[i]].fields[f]) entry.fields.push_back(kAddFields[f]);
        (entry.fields.empty() ? out.unchanged : out.changed).push_back(std::move(entry));
    }
}

}  // namespace

RepairComparison compareRepair(const Composition& song, const Json& rejected, const std::vector<IngestIssue>& issues, const Json& repaired) {
    RepairComparison out;
    out.issuesCut = std::any_of(issues.begin(), issues.end(), [](const IngestIssue& i) { return i.code == "ingest.truncated"; });
    compareAdded(ai::SentTrackNames(song), rejected, issues, repaired, out);

    // removed notes: the note id is the whole entry
    const JsonArray removedBefore = entriesOf(rejected, "remove"), removedAfter = entriesOf(repaired, "remove");
    const std::set<std::size_t> namedRemoved = namedEntries(issues, "/patch/remove/");
    for (std::size_t i = 0; i < removedBefore.size(); ++i) {
        if (namedRemoved.count(i)) continue;
        const bool kept = std::find(removedAfter.begin(), removedAfter.end(), removedBefore[i]) != removedAfter.end();
        (kept ? out.unchanged : out.removed).push_back({"removed note", i, {}});
    }

    // changed notes: found again by the note id
    const JsonArray changedBefore = entriesOf(rejected, "modify"), changedAfter = entriesOf(repaired, "modify");
    const std::set<std::size_t> namedChanged = namedEntries(issues, "/patch/modify/");
    for (std::size_t i = 0; i < changedBefore.size(); ++i) {
        if (namedChanged.count(i)) continue;
        const Json& before = changedBefore[i];
        const auto after = std::find_if(changedAfter.begin(), changedAfter.end(), [&](const Json& e) { return e["id"] == before["id"]; });
        AnswerEntry entry{"changed note", i, {}};
        if (after == changedAfter.end()) {
            out.removed.push_back(std::move(entry));
            continue;
        }
        for (const char* field : kModifyFields)
            if (!(before[field] == (*after)[field])) entry.fields.push_back(field);
        (entry.fields.empty() ? out.unchanged : out.changed).push_back(std::move(entry));
    }
    return out;
}

void WindowToolNotes::read(const Json& value, const Origin& origin, int depth) {
    if (depth > 8) return;
    if (value.isString()) {  // JSON given as text, for example a draft
        const std::string text = value.asString();
        if (text.empty() || (text.front() != '{' && text.front() != '[')) return;
        if (const auto parsed = Json::parse(text); parsed.ok()) read(parsed.value(), origin, depth + 1);
        return;
    }
    if (value.isArray()) {
        for (const Json& item : value.asArray()) read(item, origin, depth + 1);
        return;
    }
    if (!value.isObject() || value.contains("patch")) return;
    if (value["start"].isInt() && value["duration"].isInt() && value["pitch"].isInt() && value["velocity"].isInt()) {
        seen_.try_emplace(NoteKey{value["start"].asInt(), value["duration"].asInt(), value["pitch"].asInt(), value["velocity"].asInt()}, origin);
        return;
    }
    for (const auto& [name, item] : value.asObject()) read(item, origin, depth + 1);
}

void WindowToolNotes::call(const std::string& tool, const Json& input, const ai::ToolOutcome& result) {
    std::lock_guard<std::mutex> lock(m_);
    ++calls_;
    read(input, {false, tool}, 0);
    if (!result.ok) return;
    const auto parsed = Json::parse(result.content);
    if (!parsed.ok()) return;
    const Json& answer = parsed.value();
    const bool generatorRun = answer.isObject() && answer["notes"].isArray() && answer["provenance"].isObject();
    read(generatorRun ? answer["notes"] : answer, {generatorRun, tool}, 0);
}

int WindowToolNotes::calls() const {
    std::lock_guard<std::mutex> lock(m_);
    return calls_;
}

NoteOrigins WindowToolNotes::originsOf(const std::vector<NoteAdd>& added, bool allToolCallsSeen) const {
    std::lock_guard<std::mutex> lock(m_);
    NoteOrigins out;
    out.allToolCallsSeen = allToolCallsSeen;
    std::set<std::string> generators, selections;
    for (std::size_t i = 0; i < added.size(); ++i) {
        const NoteAdd& n = added[i];
        const auto found = seen_.find(NoteKey{n.start, n.duration, n.pitch, n.velocity});
        if (found == seen_.end()) {
            out.answer.push_back(i);
        } else if (found->second.generator) {
            out.generator.push_back(i);
            generators.insert(found->second.tool);
        } else {
            out.toolSelection.push_back(i);
            selections.insert(found->second.tool);
        }
    }
    out.generatorTools.assign(generators.begin(), generators.end());
    out.selectionTools.assign(selections.begin(), selections.end());
    return out;
}

NoteOrigins nativeOrigins(std::size_t notes) {
    NoteOrigins out;
    for (std::size_t i = 0; i < notes; ++i) out.generator.push_back(i);
    if (notes > 0) out.generatorTools = {"native engine"};
    return out;
}

}  // namespace mg::orch
