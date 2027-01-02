// MG-3338: `studio album reprise` - the passages that the person means to return in a later song of the album. Without
// --mark or --unmark it lists the marks (read-only). `--mark --from TRACK:PART:A-B --to TRACK:PART:A-B [--note TEXT]
// --base TOKEN` adds one and `--unmark N --base TOKEN` removes one, each as one album revision through
// ws::AlbumService::commit (stale base and assistants are refused there). The base is required: with the head taken
// silently, `--unmark 1` could remove another mark than the one the person saw. A mark never lifts a flag by itself:
// `studio album duplicates` checks it against the notes. Offline: no provider, no network, no process launch. Contract:
// specs/3338-mg-3338-full-review-group-draft-07b/contracts/album-reprise.md. Qt-free.
#include <algorithm>
#include <charconv>
#include <optional>
#include <string>
#include <utility>

#include "studio_album_common.h"
#include "studio_core.h"

#include "midigenesis/composer/album.h"
#include "midigenesis/workspace/album_store.h"
#include "midigenesis/workspace/commands.h"

namespace mg::studio {

namespace {

using JsonResult = Result<Json>;

Error usage(std::string message) { return Error{"studio.usage.argument", std::move(message)}; }

std::optional<int> wholeNumber(std::string_view text) {
    int v = 0;
    const auto r = std::from_chars(text.data(), text.data() + text.size(), v);
    if (text.empty() || r.ec != std::errc() || r.ptr != text.data() + text.size()) return std::nullopt;
    return v;
}

struct PassageText {
    std::string track, part;
    int bar = 1, barLast = 1;
};

// TRACK:PART:A-B. A part name may hold colons: the track ends at the first one and the bars start after the last one.
std::optional<PassageText> readPassage(const std::string& text) {
    const auto first = text.find(':'), last = text.rfind(':');
    if (first == std::string::npos || first == last) return std::nullopt;
    const std::string bars = text.substr(last + 1);
    const auto dash = bars.find('-');
    const auto lo = wholeNumber(std::string_view(bars).substr(0, dash));
    const auto hi = dash == std::string::npos ? lo : wholeNumber(std::string_view(bars).substr(dash + 1));
    if (!lo || !hi) return std::nullopt;
    return PassageText{text.substr(0, first), text.substr(first + 1, last - first - 1), *lo, *hi};
}

// The mark names one part of a song: an album track that is there, and a part name that its song uses once. A part or
// bars that the song does not have may be marked; the guard then says so.
Status checkSide(const album::Album& a, const std::vector<ws::AlbumTrackSource>& sources, const PassageText& side) {
    const auto fail = [](std::string why) { return Status(Error{"ws.album.reprise.field", std::move(why)}); };
    if (side.part.empty()) return fail("the passage needs the name of a part");
    for (std::size_t i = 0; i < a.tracks.size(); ++i) {
        if (a.tracks[i].id != side.track) continue;
        if (i >= sources.size() || !sources[i].snapshot) return okStatus();
        const auto& parts = sources[i].snapshot->envelope.score.tracks;
        if (std::count_if(parts.begin(), parts.end(), [&](const Track& t) { return t.name == side.part; }) > 1)
            return fail(side.track + " has more than one part named " + side.part + "; rename one of them first");
        return okStatus();
    }
    return fail("the album has no track " + side.track);
}

Json marksJson(const album::Album& a) {
    Json list = Json::array();
    for (std::size_t i = 0; i < a.repriseMarks.size(); ++i) {
        Json e = album::repriseMarkToJson(a.repriseMarks[i]);
        e["number"] = static_cast<std::int64_t>(i + 1);
        list.push(std::move(e));
    }
    return list;
}

JsonResult answer(const char* outcome, const ws::AlbumRevision& r) {
    Json j = Json::object();
    j["outcome"] = outcome;
    j["album"] = albumcmd::revisionJson(r);
    j["marks"] = marksJson(r.album);
    return j;
}

JsonResult cmdAlbumReprise(Invocation& inv) {
    ws::AlbumService albums(inv.service);
    auto head = albums.head();
    if (!head.ok()) return JsonResult(head.error());
    if (!head.value())
        return JsonResult::fail("ws.album.none", "the workspace has no album yet; create one with `studio album create`");
    const ws::AlbumRevision& now = *head.value();
    const bool mark = inv.params["mark"].asBool();
    const std::string unmark = albumcmd::strParam(inv.params, "unmark"), base = albumcmd::strParam(inv.params, "base");
    const std::string from = albumcmd::strParam(inv.params, "from"), to = albumcmd::strParam(inv.params, "to");
    const std::string note = albumcmd::strParam(inv.params, "note");
    if (mark && !unmark.empty()) return JsonResult(usage("give either --mark or --unmark, not both"));
    if (!mark && (!from.empty() || !to.empty() || !note.empty())) return JsonResult(usage("--from, --to and --note belong to --mark"));
    if (!mark && unmark.empty()) return answer("listed", now);
    if (base.empty())
        return JsonResult(usage("give --base with the album token that you read the marks from (now " + now.token() + "); nothing was changed"));

    album::Album next = now.album;
    if (mark) {
        const auto a = readPassage(from), b = readPassage(to);
        if (!a || !b) return JsonResult(usage("--mark needs --from and --to, each as TRACK:PART:FIRSTBAR-LASTBAR"));
        auto sources = albums.trackSources(now.album);
        if (!sources.ok()) return JsonResult(sources.error());
        for (const auto& side : {*a, *b})
            if (auto s = checkSide(now.album, sources.value(), side); !s.ok()) return JsonResult(s.error());
        next.repriseMarks.push_back({a->track, a->part, a->bar, a->barLast, b->track, b->part, b->bar, b->barLast, note});
    } else {
        // A stale base is refused before the number is read: it may name another mark now.
        const auto n = wholeNumber(unmark);
        if (base == now.token() && (!n || *n < 1 || *n > static_cast<int>(next.repriseMarks.size())))
            return JsonResult(usage("the album has no reprise mark " + unmark));
        if (base == now.token()) next.repriseMarks.erase(next.repriseMarks.begin() + (*n - 1));
    }
    auto stored = albums.commit(next, base, mark ? "reprise mark" : "reprise unmark", ws::hostActor(ws::Host::Cli));
    if (!stored.ok()) return JsonResult(stored.error());
    return answer(mark ? "marked" : "unmarked", stored.value());
}

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

}  // namespace

void addAlbumRepriseCommand(Registry& r) {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "mark": {"type": "boolean", "description": "add a mark; needs from, to and base"},
        "from": {"type": "string", "minLength": 1, "maxLength": 256, "description": "one passage: TRACK:PART:FIRSTBAR-LASTBAR (album track id, part name in that song, bars from 1)"},
        "to": {"type": "string", "minLength": 1, "maxLength": 256, "description": "the passage that repeats it, in another song of the album, in the same form"},
        "note": {"type": "string", "minLength": 1, "maxLength": 200, "description": "a note kept with the mark"},
        "unmark": {"type": "string", "minLength": 1, "maxLength": 3, "pattern": "^[0-9]+$", "description": "remove the mark with this number; needs base"},
        "base": {"type": "string", "minLength": 1, "maxLength": 128, "description": "album token the change is prepared against; required with mark and unmark"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["outcome", "album", "marks"], "properties": {
        "outcome": {"type": "string", "enum": ["listed", "marked", "unmarked"]}, "album": {"type": "object"},
        "marks": {"type": "array", "items": {"type": "object", "required": ["number", "from", "from_part", "from_bars", "to", "to_part", "to_bars"], "properties": {
            "number": {"type": "integer", "minimum": 1}, "from": {"type": "string"}, "from_part": {"type": "string"},
            "from_bars": {"type": "array", "items": {"type": "integer", "minimum": 1}}, "to": {"type": "string"}, "to_part": {"type": "string"},
            "to_bars": {"type": "array", "items": {"type": "integer", "minimum": 1}}, "note": {"type": "string"}}}}}})js");
    c.outcomes = {"listed", "marked", "unmarked"};
    c.sideEffect = "write";
    c.examples = {{{"studio", "album", "reprise", "--project", "{project}", "--json"}, 7, "without an album there are no marks"}};
    CommandRow row{"album reprise",
                   "Mark an intended reprise: list, add (--mark --from --to) or remove (--unmark N) the passages that return in a later song on "
                   "purpose; album duplicates checks each mark against the notes",
                   [](const Json& p) { return p["mark"].asBool() || p["unmark"].isString(); }, true, {0, 1, 2, 3, 4, 5, 6, 7}, cmdAlbumReprise};
    row.flags = {"mark"};
    row.valueOptions = {"note", "unmark"};
    row.catalog = std::move(c);
    r.add(std::move(row));
}

}  // namespace mg::studio
