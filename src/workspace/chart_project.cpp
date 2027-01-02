// MG-3573: MG Chart versions, byte-preserving placement edits and the AI-written notes protection.
#include "midigenesis/core/private_marks.h"
#include "midigenesis/workspace/chart_project.h"

#include <algorithm>
#include <map>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart_text.h"

namespace mg::ws::chartproj {

namespace {

using chart::Dialect;

struct TextLine {
    std::string body, end;  // end: "\n", "\r\n", "\r" or "" (last line)
};

std::vector<TextLine> splitKeep(std::string_view t) {
    std::vector<TextLine> out;
    std::size_t i = 0, start = 0;
    while (i < t.size()) {
        if (t[i] == '\n' || t[i] == '\r') {
            const std::size_t len = (t[i] == '\r' && i + 1 < t.size() && t[i + 1] == '\n') ? 2 : 1;
            out.push_back({std::string(t.substr(start, i - start)), std::string(t.substr(i, len))});
            i += len;
            start = i;
        } else {
            ++i;
        }
    }
    if (start < t.size()) out.push_back({std::string(t.substr(start)), ""});
    return out;
}

std::string join(const std::vector<TextLine>& lines) {
    std::string s;
    for (const auto& l : lines) s += l.body + l.end;
    return s;
}

struct Located {
    chart::ChartDocument doc;
    std::vector<TextLine> lines;
    const chart::Use* use = nullptr;
    std::size_t lineIndex = 0;          // 0-based
    std::size_t itemBegin = 0, itemEnd = 0;  // byte offsets of the placement inside the line (trimmed)
    std::size_t wordEnd = 0;             // end of the pattern word
};

Result<Located> locate(std::string_view text, Dialect dialect, std::string_view placementId) {
    using R = Result<Located>;
    Located L;
    L.doc = chart::readChart(text, dialect);
    L.lines = splitKeep(text);
    if (L.lines.size() != L.doc.lines.size())
        return R::fail("chart.project.unsupported_text", "the text has line breaks other than LF, CRLF or CR; edit it as text");
    for (const auto& s : L.doc.sections)
        for (const auto& u : s.uses)
            if (u.id == placementId) L.use = &u;
    if (!L.use) return R::fail("chart.project.no_occurrence", "no placement " + std::string(placementId));
    L.lineIndex = static_cast<std::size_t>(L.use->line - 1);
    const std::string& raw = L.lines[L.lineIndex].body;
    if (raw != L.doc.lines[L.lineIndex])
        return R::fail("chart.project.unsupported_text", "line " + std::to_string(L.use->line) + " is not plain UTF-8; edit it as text");
    const auto sp = chart::statementSpan(L.doc, L.use->line);
    const std::size_t codeBegin = static_cast<std::size_t>(sp.col - 1), codeEnd = static_cast<std::size_t>(sp.endCol - 1);
    // word = up to the first ' ' (str.partition), rest = the stripped remainder
    std::size_t p = raw.find(' ', codeBegin);
    if (p == std::string::npos || p >= codeEnd) return R::fail("chart.project.no_occurrence", "placement line has no pattern");
    std::size_t restBegin = p + 1;
    while (restBegin < codeEnd && chart::py::spaceAt(raw, restBegin)) restBegin += chart::py::spaceAt(raw, restBegin);
    // the reader's split: a comma followed by spaces and a letter or '_'
    std::vector<std::pair<std::size_t, std::size_t>> items;
    std::size_t start = restBegin;
    for (std::size_t i = restBegin; i < codeEnd; ++i) {
        if (raw[i] != ',') continue;
        std::size_t k = i + 1;
        while (k < codeEnd && chart::py::spaceAt(raw, k)) k += chart::py::spaceAt(raw, k);
        const char c = k < codeEnd ? raw[k] : '\0';
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_') {
            items.push_back({start, i});
            start = k;
            i = k - 1;
        }
    }
    items.push_back({start, codeEnd});
    const std::size_t dot = placementId.rfind(".p");
    const int position = dot == std::string_view::npos ? 1 : std::stoi(std::string(placementId.substr(dot + 2)));
    if (position < 1 || static_cast<std::size_t>(position) > items.size())
        return R::fail("chart.project.no_occurrence", "placement " + std::string(placementId) + " is not on its line");
    auto [b, e] = items[static_cast<std::size_t>(position - 1)];
    while (b < e && chart::py::spaceAt(raw, b)) b += chart::py::spaceAt(raw, b);
    while (e > b && (raw[e - 1] == ' ' || raw[e - 1] == '\t')) --e;
    std::size_t w = b;
    while (w < e && !chart::py::spaceAt(raw, w)) ++w;
    if (raw.substr(b, w - b) != L.use->pattern)
        return R::fail("chart.project.no_occurrence", "placement " + std::string(placementId) + " does not start with its pattern name");
    L.itemBegin = b;
    L.itemEnd = e;
    L.wordEnd = w;
    return L;
}

std::string metaOf(const Composition& c, const char* key) {
    auto it = c.metadata.find(key);
    return it == c.metadata.end() ? std::string() : it->second;
}

}  // namespace

Result<RevisionEnvelope> chartEnvelope(std::string_view text, Dialect dialect, const std::string& writer, const chart::ExpandOptions& options) {
    using R = Result<RevisionEnvelope>;
    if (writer.empty()) return R::fail("chart.project.writer", "name the AI that wrote the chart (its writer label)");
    chart::ExpandOptions withWriter = options;
    if (withWriter.model.empty()) withWriter.model = writer;  // the credit names the AI that wrote the chart (MG-3571 FR-013)
    // MG-4340: in the song its own marks say that the text is private.
    const bool isPrivate = isPrivateText(text);
    const std::string kept = isPrivate ? withoutPrivateLine(text) : std::string();
    if (isPrivate) text = kept;
    auto built = chart::compileChart(text, dialect, withWriter);
    if (!built.ok()) return built.error();
    const auto out = std::move(built).take();
    Composition score = chart::toComposition(out.song, out.doc);
    score.metadata[kSourceKey] = std::string(text);
    score.metadata[kSourceShaKey] = sha256Hex(std::string(text));
    score.metadata[kDialectKey] = chart::dialectName(dialect);
    score.metadata[kTimingKey] = chart::kTimingRules;
    score.metadata[kWriterKey] = writer;
    score.metadata[kBuildDateKey] = options.buildDate;
    if (isPrivate) markWholeSongPrivate(score);
    return envelopeFromScore(std::move(score));
}

Result<CommitResult> importChart(WorkspaceService& service, std::string_view branch, std::string_view text, Dialect dialect,
                                 const std::string& writer, const Actor& caller, const chart::ExpandOptions& options,
                                 const std::optional<ProviderRef>& provider, const std::string& baseToken) {
    auto env = chartEnvelope(text, dialect, writer, options);
    if (!env.ok()) return env.error();
    auto head = service.snapshot(branch);
    if (!head.ok()) return head.error();
    ChangeRequest req;
    req.branch = std::string(branch);
    req.baseToken = baseToken.empty() ? head.value().token.str() : baseToken;
    req.proposed = std::move(env).take();
    req.kind = ChangeKind::ManualEdit;
    req.reason = "MG Chart import";
    req.scope = "song";
    if (provider) {  // MG-4146: the person approves the model's chart; the model is named as its author
        req.kind = ChangeKind::Approval;
        req.provider = provider;
        req.decision = DecisionInput{DecisionKind::Approve, std::nullopt, "the person applied the model's new song"};
    }
    return service.commit(req, caller);
}

Result<std::string> chartSourceOf(const Composition& score) {
    auto it = score.metadata.find(kSourceKey);
    if (it == score.metadata.end()) return Result<std::string>::fail("chart.project.no_source", "this version has no MG Chart text");
    return it->second;
}

Result<std::string> setPlacementOption(std::string_view text, Dialect dialect, std::string_view placementId, std::string_view key, int value) {
    using R = Result<std::string>;
    if (key != "up" && key != "vel") return R::fail("chart.project.option", "a placement edit sets up or vel");
    auto L = locate(text, dialect, placementId);
    if (!L.ok()) return L.error();
    const auto& loc = L.value();
    std::string raw = loc.lines[loc.lineIndex].body;
    const std::string want = std::string(key) + "=";
    const std::string val = std::to_string(value);
    // existing key= word inside the placement
    std::size_t i = loc.wordEnd;
    bool replaced = false;
    while (i < loc.itemEnd) {
        while (i < loc.itemEnd && chart::py::spaceAt(raw, i)) i += chart::py::spaceAt(raw, i);
        std::size_t j = i;
        while (j < loc.itemEnd && !chart::py::spaceAt(raw, j)) ++j;
        if (j > i && raw.compare(i, want.size(), want) == 0) {
            raw.replace(i + want.size(), j - i - want.size(), val);
            replaced = true;
            break;
        }
        i = j;
    }
    if (!replaced) raw.insert(loc.itemEnd, " " + want + val);
    auto lines = loc.lines;
    lines[loc.lineIndex].body = raw;
    return join(lines);
}

Result<PatternCopy> copyPatternForPlacement(std::string_view text, Dialect dialect, std::string_view placementId) {
    using R = Result<PatternCopy>;
    auto L = locate(text, dialect, placementId);
    if (!L.ok()) return L.error();
    const auto& loc = L.value();
    const chart::Pattern* pat = loc.doc.pattern(loc.use->pattern);
    if (!pat) return R::fail("chart.project.no_occurrence", "placement names no defined pattern");
    // the definition block: PAT line up to the next statement that starts something else
    std::size_t endLine = loc.lines.size() + 1;  // 1-based exclusive
    auto consider = [&](int line) {
        if (line > pat->line && static_cast<std::size_t>(line) < endLine) endLine = static_cast<std::size_t>(line);
    };
    for (const auto& p : loc.doc.patterns) consider(p.line);
    for (const auto& s : loc.doc.sections) consider(s.line);
    for (const auto& l : loc.doc.layers) consider(l.line);
    for (std::size_t k = 0; k < loc.doc.lines.size(); ++k)
        if (chart::py::strip(chart::py::cutComment(loc.doc.lines[k])) == "END OF SONG") consider(static_cast<int>(k + 1));
    std::string name;
    for (int n = 2;; ++n) {
        name = pat->name + "_" + std::to_string(n);
        if (!loc.doc.pattern(name)) break;
    }
    auto lines = loc.lines;
    std::vector<TextLine> block(lines.begin() + (pat->line - 1), lines.begin() + static_cast<std::ptrdiff_t>(endLine - 1));
    // rename the definition's name word (the word after PAT)
    std::string& head = block.front().body;
    const std::size_t at = head.find("PAT");
    std::size_t s = at == std::string::npos ? 0 : at + 3;
    while (s < head.size() && chart::py::spaceAt(head, s)) s += chart::py::spaceAt(head, s);
    if (head.compare(s, pat->name.size(), pat->name) != 0) return R::fail("chart.project.unsupported_text", "the pattern line does not name its pattern after PAT");
    head.replace(s, pat->name.size(), name);
    // the line before the copy must end with a break
    TextLine& last = lines[endLine - 2];
    const std::string br = lines.front().end.empty() ? "\n" : lines.front().end;
    if (last.end.empty()) last.end = br;
    if (block.back().end.empty()) block.back().end = br;
    // rename the placement's pattern word first (its line may sit after the block; indices shift after insertion)
    lines[loc.lineIndex].body.replace(loc.itemBegin, loc.wordEnd - loc.itemBegin, name);
    lines.insert(lines.begin() + static_cast<std::ptrdiff_t>(endLine - 1), block.begin(), block.end());
    return PatternCopy{join(lines), name};
}

Result<CommitResult> commitChartEdit(WorkspaceService& service, std::string_view branch, std::string_view newText, const Actor& caller, std::string reason) {
    using R = Result<CommitResult>;
    auto head = service.snapshot(branch);
    if (!head.ok()) return head.error();
    const Composition& base = head.value().envelope.score;
    auto old = chartSourceOf(base);
    if (!old.ok()) return old.error();
    const auto dialect = chart::dialectFromName(metaOf(base, kDialectKey));
    if (!dialect) return R::fail("chart.project.no_source", "the version names no MG Chart dialect");
    const auto before = chart::readChart(old.value(), *dialect);
    const auto after = chart::readChart(newText, *dialect);
    if (after.problems.size() > before.problems.size())
        return R::fail("chart.project.problems", "the edited text reads with a new problem: " + after.problems.back().text() + "; nothing was saved");
    chart::ExpandOptions opt;
    if (!metaOf(base, kBuildDateKey).empty()) opt.buildDate = metaOf(base, kBuildDateKey);
    // MG-4340: the text of a song that has its marks already gets no further mark.
    const std::string edited = hasPrivateMarks(base) ? withoutPrivateLine(newText) : std::string(newText);
    auto env = chartEnvelope(edited, *dialect, metaOf(base, kWriterKey), opt);
    if (!env.ok()) return env.error();
    ChangeRequest req;
    req.branch = std::string(branch);
    req.baseToken = head.value().token.str();
    req.proposed = std::move(env).take();
    req.kind = ChangeKind::ManualEdit;
    req.reason = std::move(reason);
    req.scope = "song";
    return service.commit(req, caller);
}

bool holdsAiNotes(const Composition& song) { return song.metadata.count(kWriterKey) > 0; }

Status checkAiChartNotes(const Composition& base, const Composition& proposed, ChangeKind kind, const Actor& caller, bool ownRunsFirstSong,
                         bool personAccepts) {
    if (!holdsAiNotes(base)) return okStatus();
    // MG-4378: after an accepted plan the song names its writer but has no chart text, so no note names a chart line.
    const bool chartLines = base.metadata.count(kSourceKey) > 0;
    std::map<StableId, std::pair<StableId, const Note*>> next;  // note id -> (track id, note)
    for (const auto& t : proposed.tracks)
        for (const auto& n : t.notes) next[n.id] = {t.id, &n};
    std::size_t altered = 0, aiNotes = 0;
    std::string first;
    for (const auto& t : base.tracks)
        for (const auto& n : t.notes) {
            const bool ofChart = n.motifId.rfind("chart:", 0) == 0;
            if (chartLines && !ofChart) continue;
            ++aiNotes;
            auto it = next.find(n.id);
            const Note* q = it == next.end() ? nullptr : it->second.second;
            const bool same = q && it->second.first == t.id && q->start == n.start && q->duration == n.duration && q->pitch == n.pitch &&
                              q->velocity == n.velocity && q->motifId == n.motifId;  // a note moved to another track is altered
            if (same) continue;
            if (altered++ == 0) first = ofChart ? n.motifId.substr(6) : "note " + std::to_string(n.id);
        }
    // Removing or changing the writer provenance would leave the notes unprotected for the next change: it alters them all.
    const auto keptWriter = proposed.metadata.find(kWriterKey);
    if (keptWriter == proposed.metadata.end() || keptWriter->second != base.metadata.at(kWriterKey)) {
        if (altered == 0) first = "the writer provenance (" + std::string(kWriterKey) + ")";
        altered = std::max(altered, std::max<std::size_t>(aiNotes, 1));
    }
    if (altered == 0) return okStatus();
    const bool person = caller.kind == ActorKind::User;
    if (person && (kind == ChangeKind::Approval || kind == ChangeKind::Merge || kind == ChangeKind::Undo || kind == ChangeKind::Redo ||
                   kind == ChangeKind::Restore))
        return okStatus();
    const auto keep = proposed.metadata.find(kWriterKey);
    const auto oldSha = base.metadata.find(kSourceShaKey);
    const auto newSha = proposed.metadata.find(kSourceShaKey);
    if (person && kind == ChangeKind::ManualEdit && keep != proposed.metadata.end() && keep->second == base.metadata.at(kWriterKey) && newSha != proposed.metadata.end() &&
        (oldSha == base.metadata.end() || oldSha->second != newSha->second))
        return okStatus();  // the person's chart edit: re-expanded edited text, provenance kept
    if (person && !caller.nonInteractive && (kind == ChangeKind::ManualEdit || kind == ChangeKind::LockChange)) return okStatus();
    // MG-4378: the person pressed Apply MGL plan. The writer's name stays, so the notes are protected again afterwards.
    if (personAccepts && person && !caller.nonInteractive && !caller.fileImport && kind == ChangeKind::MglCompile && keep != proposed.metadata.end() &&
        keep->second == base.metadata.at(kWriterKey))
        return okStatus();
    // MG-4447: the run's own draft line is the proposal for the person to accept; the main line changes only at Apply.
    if (ownRunsFirstSong && kind == ChangeKind::AgentPatch && caller.kind == ActorKind::Agent) return okStatus();
    return Status::fail(kProtectedCode, "change would overwrite " + std::to_string(altered) + " AI-written note(s) (first: " + first +
                                            "); propose it for the person to accept; nothing was stored");
}

}  // namespace mg::ws::chartproj
