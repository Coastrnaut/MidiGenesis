// Quick-start flow (MG-448). Contract: specs/448-mg-448-quick-start-flow/contracts/quickstart.md.
#include "midigenesis/composer/quickstart.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <set>

#include "midigenesis/core/file_names.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/workspace/plan_bridge.h"

namespace mg::composer {

namespace {

Error err(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

bool sameRef(const ai::ProfileReference& a, const ai::ProfileReference& b) {
    return a.id == b.id && a.kind == b.kind && a.origin == b.origin && a.model == b.model;
}

bool reservedChar(unsigned char c) {
    return c < 0x20 || c == 0x7F || c == '<' || c == '>' || c == ':' || c == '"' || c == '/' || c == '\\' || c == '|' ||
           c == '?' || c == '*';
}

// Truncates to at most `chars` UTF-8 code points.
std::string truncateChars(const std::string& s, std::size_t chars) {
    std::size_t n = 0, i = 0;
    while (i < s.size()) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        const std::size_t len = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : 4;
        if (n == chars) break;
        i += len;
        ++n;
    }
    return s.substr(0, std::min(i, s.size()));
}

std::string trimNameEnds(std::string s) {
    while (!s.empty() && (s.back() == ' ' || s.back() == '.')) s.pop_back();
    std::size_t b = 0;
    while (b < s.size() && s[b] == ' ') ++b;
    return s.substr(b);
}

}  // namespace

bool QuickStartDraft::operator==(const QuickStartDraft& o) const {
    return title == o.title && brief == o.brief && sameRef(provider, o.provider) && parent == o.parent && planNow == o.planNow;
}

std::string quickStartKeyIssue(const QuickStartDraft& d) {
    if (looksLikeKey(d.title)) return keyIssueText("title");
    if (looksLikeKey(d.parent)) return keyIssueText("location");
    return briefKeyIssue(d.brief);
}

bool quickStartHoldsKey(const QuickStartDraft& d) { return !quickStartKeyIssue(d).empty(); }

QuickStartDraft withoutKeys(QuickStartDraft d) {
    d.title = mg::withoutKeys(d.title);
    d.parent = mg::withoutKeys(d.parent);
    SongBrief& b = d.brief;
    b.prompt = mg::withoutKeys(b.prompt);
    if (b.genre && looksLikeKey(*b.genre)) b.genre.reset();  // a genre is a name of the program's list, so nothing of it is left
    for (auto* text : {&b.mood, &b.lyrics})
        if (*text) *text = mg::withoutKeys(**text);
    for (auto* list : {&b.instruments, &b.constraints})
        for (auto& item : *list) item = mg::withoutKeys(item);
    return d;
}

bool unreadableDraftHoldsKey(std::string_view text) { return unreadableDraftWithoutKeys(text) != text; }

std::string unreadableDraftWithoutKeys(std::string_view text) { return jsonTextWithoutKeys(text); }

std::string quickStartToText(const QuickStartDraft& d) {
    Json j = Json::object();
    j["schema"] = kQuickStartSchema;
    j["title"] = d.title;
    j["brief"] = briefToJson(d.brief);
    j["provider"] = ai::referenceToJson(d.provider);
    j["parent"] = d.parent;
    j["plan_now"] = d.planNow;
    return j.dump();
}

namespace {
// parseQuickStart (over == nullptr) and parseKeptQuickStart (MG-4932): one list of fields for both.
Result<QuickStartDraft> readQuickStart(std::string_view text, std::vector<Error>* over) {
    Json::Limits lim;
    if (!over) lim.maxBytes = 256u * 1024u;
    lim.maxDepth = 8;
    auto parsed = Json::parse(text, lim);
    if (!parsed.ok() || !parsed.value().isObject()) return err("composer.quickstart.json", "the kept new-song draft is not readable");
    const Json& j = parsed.value();
    if (!j["schema"].isString() || j["schema"].asString() != kQuickStartSchema)
        return err("composer.quickstart.schema", std::string("not a new-song draft of schema ") + kQuickStartSchema);
    static const std::set<std::string, std::less<>> known = {"schema", "title", "brief", "provider", "parent", "plan_now"};
    for (const auto& [k, v] : j.asObject()) {
        (void)v;
        if (!known.count(k)) return err("composer.quickstart.unknown", "unknown draft field '" + k.substr(0, 64) + "'");
    }
    if (!j["title"].isString() || !j["parent"].isString() || !j["plan_now"].isBool() || !j["brief"].isObject() || !j["provider"].isObject())
        return err("composer.quickstart.field", "the new-song draft has a missing or mistyped field");
    QuickStartDraft d;
    d.title = j["title"].asString();
    d.parent = j["parent"].asString();
    const bool validText = mgl::isValidUtf8(d.title) && mgl::isValidUtf8(d.parent);
    if (d.title.size() > kMaxTitleBytes || d.parent.size() > kMaxParentBytes || !validText) {
        Error e = err("composer.quickstart.limit", "the title or folder of the new-song draft is too long or not valid text");
        if (!over || !validText) return e;
        over->push_back(std::move(e));
    }
    d.planNow = j["plan_now"].asBool();
    auto b = over ? parseKeptBrief(j["brief"].dump(), *over) : parseBrief(j["brief"].dump());
    if (!b.ok()) return b.error();
    d.brief = std::move(b).take();
    auto r = ai::referenceFromJson(j["provider"]);
    if (!r.ok()) return r.error();
    d.provider = std::move(r).take();
    return d;
}
}  // namespace

Result<QuickStartDraft> parseQuickStart(std::string_view text) { return readQuickStart(text, nullptr); }
Result<QuickStartDraft> parseKeptQuickStart(std::string_view text, std::vector<Error>& overLimit) { return readQuickStart(text, &overLimit); }

std::string proposeFolderName(std::string_view title) {
    std::string s;
    for (unsigned char c : title) s.push_back(reservedChar(c) ? '-' : static_cast<char>(c));
    if (!mgl::isValidUtf8(s)) s.clear();
    s = trimNameEnds(s);
    s = trimNameEnds(truncateChars(s, kMaxFolderChars));
    s = trimNameEnds(mg::cutUtf8(s, kMaxFolderBytes));  // MG-1615: at most 128 bytes, cut at a whole character
    if (s.empty()) return kUntitledFolder;
    if (mg::isReservedDeviceName(s)) {
        const auto dot = s.find('.');
        const std::string stem = dot == std::string::npos ? s : s.substr(0, dot);
        const std::string ext = dot == std::string::npos ? std::string() : s.substr(dot);
        s = truncateChars(stem + " song" + ext, kMaxFolderChars);
        s = trimNameEnds(mg::cutUtf8(s, kMaxFolderBytes));  // MG-1615 FR-003: " song" may push it past the byte limit
    }
    return s;
}

LocationCheck checkLocation(std::string_view parent, std::string_view folder, const LocationFacts& facts) {
    LocationCheck c;
    c.folder = std::string(folder);
    std::string p(parent);
    const bool unc = p.size() >= 2 && (p[0] == '\\' || p[0] == '/') && (p[1] == '\\' || p[1] == '/');
    const bool drive = p.size() >= 3 && std::isalpha(static_cast<unsigned char>(p[0])) && p[1] == ':' && (p[2] == '\\' || p[2] == '/');
    // docs/lab/macos.md MAC-RUN-013: off Windows a parent that starts with exactly one '/' is absolute and the folder is
    // joined with '/'. Windows keeps its drive and share rules and the backslash join byte for byte (platform::kWindows).
    bool posixAbsolute = false;
    if constexpr (!platform::kWindows) posixAbsolute = !unc && !p.empty() && p[0] == '/';
    while (p.size() > (drive ? 3u : (posixAbsolute ? 1u : 0u)) && (p.back() == '\\' || p.back() == '/')) p.pop_back();
    const char* join = posixAbsolute ? "/" : "\\";
    c.path = p.empty() ? c.folder : ((p.back() == '\\' || p.back() == '/') ? p + c.folder : p + join + c.folder);
    auto problem = [&](const char* code, std::string msg) { c.problems.push_back({code, std::move(msg)}); };
    auto warning = [&](const char* code, std::string msg) { c.warnings.push_back({code, std::move(msg)}); };
    const auto comps = pathComponents(p);
    bool dotted = false;
    for (const auto& comp : comps)
        if (comp == "." || comp == "..") dotted = true;
    if ((!unc && !drive && !posixAbsolute) || dotted || (unc && comps.size() < 2))
        problem("composer.location.relative", platform::kWindows ? "Choose a full folder location (a drive such as C:\\ or a network share)."
                                                                 : "Choose a full folder location (a path that starts with /).");
    if (c.folder.empty()) problem("composer.location.empty", "The song folder needs a name.");
    else {
        bool bad = !mgl::isValidUtf8(c.folder);
        for (unsigned char ch : c.folder) bad = bad || reservedChar(ch);
        if (bad || c.folder.back() == ' ' || c.folder.back() == '.')
            problem("composer.location.chars", "The folder name contains characters Windows cannot use, or ends with a space or a period.");
        else if (mg::isReservedDeviceName(c.folder))
            problem("composer.location.reserved", "'" + c.folder + "' is a name Windows reserves for devices.");
    }
    for (std::size_t i = drive ? 1 : (unc ? 0 : 0); i < comps.size(); ++i) {
        if (drive && i == 0) continue;
        if (mg::isReservedDeviceName(comps[i]) && comps[i] != "." && comps[i] != "..") {
            problem("composer.location.reserved", "The location contains '" + comps[i] + "', a name Windows reserves for devices.");
            break;
        }
    }
    if (c.path.size() > kMaxWorkspacePathBytes)
        problem("composer.location.too_long", "The song folder path is longer than " + std::to_string(kMaxWorkspacePathBytes) +
                                                  " characters; choose a shorter location or name.");
    if (facts.targetIsWorkspace)
        problem("composer.location.workspace_exists", "That folder already holds a song; open it instead or choose another name.");
    else if (facts.targetExists && facts.targetNonEmpty)
        problem("composer.location.occupied", "That folder already exists and is not empty; nothing is ever mixed into it. Choose another name.");
    if (unc)
        warning("composer.location.network_share", "This is a network share: the live song database is safest on a local disk; use archive export to move songs.");
    for (const auto& comp : comps)
        if (isSyncFolderName(comp)) {
            warning("composer.location.sync_folder", "'" + comp + "' is a synchronised folder: syncing a live song database can damage it; prefer a local folder and archive export.");
            break;
        }
    return c;
}

std::vector<ProviderOption> providerOptions(const ai::ProviderProfileRegistry& reg) {
    std::vector<ProviderOption> out;
    const auto& off = ai::offlineProviderProfile();
    out.push_back({off.id, "Offline (native algorithms)", ai::providerKindName(off.kind), "", false, true});
    for (const auto& p : reg.all()) {
        if (p.id == off.id) continue;
        ProviderOption o;
        o.id = p.id;
        o.label = p.label.empty() ? ai::providerKindName(p.kind) : p.label;
        o.kind = ai::providerKindName(p.kind);
        o.model = p.model;
        o.remote = p.caps.remote || p.kind == ai::ProviderKind::Claude;
        out.push_back(std::move(o));
    }
    return out;
}

Result<ai::ProviderProfile> resolveProvider(const ai::ProfileReference& ref, const ai::ProviderProfileRegistry& reg) {
    if (auto v = ai::validateProfileReference(ref); !v.ok()) return err("composer.provider.reference", v.error().message);
    const ai::ProviderProfile* p = reg.find(ref.id);
    if (!p) return err("composer.provider.missing", ai::describeMissingProfile(ref));
    return *p;
}

std::string providerChoiceText(const ai::ProfileReference& ref) {
    Json j = Json::object();
    j["schema"] = kProviderChoiceSchema;
    j["reference"] = ai::referenceToJson(ref);
    return j.dump();
}

Result<ai::ProfileReference> parseProviderChoice(std::string_view text) {
    Json::Limits lim;
    lim.maxBytes = 16u * 1024u;
    lim.maxDepth = 6;
    auto parsed = Json::parse(text, lim);
    if (!parsed.ok() || !parsed.value().isObject()) return err("composer.provider.json", "the stored provider choice is not readable");
    const Json& j = parsed.value();
    if (!j["schema"].isString() || j["schema"].asString() != kProviderChoiceSchema)
        return err("composer.provider.schema", std::string("not a provider choice of schema ") + kProviderChoiceSchema);
    auto r = ai::referenceFromJson(j["reference"]);
    if (!r.ok()) return err("composer.provider.reference", r.error().message);
    return std::move(r).take();
}

std::string_view quickStartStepName(QuickStartStep s) {
    switch (s) {
        case QuickStartStep::Brief: return "brief";
        case QuickStartStep::Provider: return "provider";
        case QuickStartStep::Location: return "location";
        case QuickStartStep::Review: return "review";
    }
    return "brief";
}

Status QuickStartFlow::next(const QuickStartDraft& d, const ai::ProviderProfileRegistry& reg, const LocationFacts& facts) {
    if (state_ != QuickStartState::Editing || step_ == QuickStartStep::Review)
        return Status::fail("composer.quickstart.state", "there is no further step");
    switch (step_) {
        case QuickStartStep::Brief: {
            bool badTitle = d.title.size() > kMaxTitleBytes || !mgl::isValidUtf8(d.title);
            for (unsigned char c : d.title) badTitle = badTitle || c < 0x20 || c == 0x7F;
            if (badTitle) return Status::fail("composer.quickstart.title", "The title must be at most 128 characters without control characters.");
            if (looksLikeKey(d.title))  // MG-4498: the title also becomes the name of the song's folder
                return Status::fail("composer.quickstart.title_key", keyIssueText("title"));
            if (briefIsEmpty(d.brief)) return Status::fail("composer.brief.empty", "Describe the song or set at least one musical field first.");
            if (auto st = validateBrief(d.brief); !st.ok()) return st;
            step_ = QuickStartStep::Provider;
            return okStatus();
        }
        case QuickStartStep::Provider: {
            auto r = resolveProvider(d.provider, reg);
            if (!r.ok()) return r.error();
            step_ = QuickStartStep::Location;
            return okStatus();
        }
        case QuickStartStep::Location: {
            if (looksLikeKey(d.parent)) return Status::fail("composer.quickstart.location_key", keyIssueText("location"));  // MG-4498
            const auto c = checkLocation(d.parent, proposeFolderName(d.title), facts);
            if (!c.ok()) return Status::fail(c.problems.front().code, c.problems.front().message);
            step_ = QuickStartStep::Review;
            return okStatus();
        }
        case QuickStartStep::Review: break;
    }
    return Status::fail("composer.quickstart.state", "there is no further step");
}

void QuickStartFlow::back() {
    if (state_ != QuickStartState::Editing) return;
    if (step_ == QuickStartStep::Review) step_ = QuickStartStep::Location;
    else if (step_ == QuickStartStep::Location) step_ = QuickStartStep::Provider;
    else if (step_ == QuickStartStep::Provider) step_ = QuickStartStep::Brief;
}

void QuickStartFlow::cancel() {
    if (state_ == QuickStartState::Editing) state_ = QuickStartState::Cancelled;
}

void QuickStartFlow::created() { state_ = QuickStartState::Created; }

Result<ws::CheckpointRecord> storeNewSongDrafts(const QuickStartDraft& d, const DraftBundleSaver& save) {
    if (auto st = validateBrief(d.brief); !st.ok()) return st.error();
    std::vector<std::pair<std::string, std::string>> kv = {{kBriefDraftKey, canonicalBriefText(d.brief)},
                                                           {kProviderDraftKey, providerChoiceText(d.provider)}};
    auto r = save(kv);
    if (!r.ok())
        return err("composer.quickstart.save", "The new song's brief and provider choice were not saved (" + r.error().code + ": " +
                                                   r.error().message + "); nothing was started.");
    return r;
}

Result<ws::CheckpointRecord> storeNewSongDrafts(ws::WorkspaceService& service, std::string_view branch, const QuickStartDraft& d) {
    const std::string br(branch);
    auto saver = [&](const std::vector<std::pair<std::string, std::string>>& kv) -> Result<ws::CheckpointRecord> {
        auto bundle = ws::draftsToExtend(service, br);
        if (!bundle.ok()) return bundle.error();
        ws::DraftBundle b = std::move(bundle).take();
        for (const auto& [k, v] : kv)
            if (auto st = b.set(k, v); !st.ok()) return st.error();
        return service.checkpoint(br, ws::CheckpointReason::Manual, b.dump(), ws::Actor::user());
    };
    return storeNewSongDrafts(d, saver);
}

// ---------------- MG-4128 ----------------
std::string_view songProviderStateName(SongProviderState s) {
    switch (s) {
        case SongProviderState::None: return "none";
        case SongProviderState::SetUp: return "set_up";
        case SongProviderState::Missing: return "missing";
        case SongProviderState::Recorded: return "recorded";
        case SongProviderState::Unreadable: return "unreadable";
    }
    return "none";
}

SongProviderNotice songProviderNotice(const std::optional<std::string>& stored, const ai::ProviderProfileRegistry* profiles) {
    SongProviderNotice n;
    if (!stored) return n;
    auto ref = parseProviderChoice(*stored);
    if (!ref.ok()) {
        n.state = SongProviderState::Unreadable;
        n.code = ref.error().code;
        n.message = "The song's recorded provider choice cannot be read (" + n.code +
                    "). The song opens as usual and nothing was contacted. Choose a provider for the song's roles again.";
        return n;
    }
    const ai::ProfileReference& r = ref.value();
    if (r.kind == ai::ProviderKind::Offline) return n;
    n.reference = r;
    if (!profiles) {
        n.state = SongProviderState::Recorded;
        n.message = "Recorded provider: " + ai::providerKindName(r.kind) + (r.origin.empty() ? std::string() : " at " + r.origin) +
                    ", model " + r.model + " (" + r.id +
                    "). This command does not read this computer's provider settings; the studio says when it is not set up here.";
        return n;
    }
    if (profiles->find(r.id)) {
        n.state = SongProviderState::SetUp;
        return n;
    }
    n.state = SongProviderState::Missing;
    n.message = ai::describeMissingProfile(r) + " The song opens as usual; nothing was contacted and the connected provider is unchanged.";
    return n;
}

SongProviderNotice songProviderNotice(ws::WorkspaceService& service, std::string_view branch, const ai::ProviderProfileRegistry* profiles) {
    auto drafts = ws::latestDrafts(service, branch);
    if (!drafts.ok()) return {};
    auto stored = drafts.value().get(kProviderDraftKey);
    if (!stored && branch != "main")  // drafts belong to one branch, and New Song writes its choice on main
        if (auto main = ws::latestDrafts(service, "main"); main.ok()) stored = main.value().get(kProviderDraftKey);
    return songProviderNotice(stored, profiles);
}

Json songProviderNoticeJson(const SongProviderNotice& n) {
    if (n.state == SongProviderState::None) return Json();
    Json j = Json::object();
    j["state"] = std::string(songProviderStateName(n.state));
    j["kind"] = n.reference ? ai::providerKindName(n.reference->kind) : std::string();
    j["origin"] = n.reference ? n.reference->origin : std::string();
    j["model"] = n.reference ? n.reference->model : std::string();
    j["id"] = n.reference ? n.reference->id : std::string();
    j["code"] = n.code;
    j["message"] = n.message;
    return j;
}

}  // namespace mg::composer
