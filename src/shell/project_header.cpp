// Studio 2.0 global project header (MG-397). See include/midigenesis/shell/project_header.h.
#include "midigenesis/shell/project_header.h"

#include <algorithm>
#include <charconv>
#include <map>
#include <tuple>

#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/orchestration/routing.h"
#include "midigenesis/workspace/disk_fault.h"

namespace mg::shell {

std::string_view headerSaveLabel(HeaderSave s) {
    switch (s) {
        case HeaderSave::NoChanges: return "No changes";
        case HeaderSave::NotSaved: return "Not saved";
        case HeaderSave::Saving: return "Saving...";
        case HeaderSave::Saved: return "Saved";
        case HeaderSave::SaveFailed: return "Save failed";
        case HeaderSave::ReadOnly: return "Read-only";
        case HeaderSave::SavedToFile: return "Saved to file";
    }
    return "No changes";
}

std::string_view headerSaveId(HeaderSave s) {
    switch (s) {
        case HeaderSave::NoChanges: return "no_changes";
        case HeaderSave::NotSaved: return "not_saved";
        case HeaderSave::Saving: return "saving";
        case HeaderSave::Saved: return "saved";
        case HeaderSave::SaveFailed: return "save_failed";
        case HeaderSave::ReadOnly: return "read_only";
        case HeaderSave::SavedToFile: return "saved_to_file";
    }
    return "no_changes";
}

std::string_view providerBadgeLabel(ProviderBadge b) {
    switch (b) {
        case ProviderBadge::Offline: return "Offline";
        case ProviderBadge::Claude: return "Claude";
        case ProviderBadge::LocalModel: return "Local model";
        case ProviderBadge::Other: return "Other provider";
        case ProviderBadge::Unknown: return "Unknown provider";
    }
    return "Unknown provider";
}

namespace {

ProviderBadge badgeOf(const ai::ProviderProfile& p) {
    switch (p.kind) {
        case ai::ProviderKind::Offline: return ProviderBadge::Offline;
        case ai::ProviderKind::Claude: return ProviderBadge::Claude;
        case ai::ProviderKind::LocalCompatible:
            return isLoopbackEndpoint(p.origin) ? ProviderBadge::LocalModel : ProviderBadge::Other;
        case ai::ProviderKind::Mock: return ProviderBadge::Other;
    }
    return ProviderBadge::Unknown;
}

std::string utcClock(ws::UtcTime t) {
    // formatUtc gives "YYYY-MM-DDTHH:MM:SS.mmmZ"; the header shows the time of day.
    const std::string full = ws::formatUtc(t);
    return full.size() >= 19 ? full.substr(11, 8) : full;
}

HeaderElement element(std::string text, std::string tooltip, std::string spoken) {
    return HeaderElement{std::move(text), std::move(tooltip), std::move(spoken)};
}

}  // namespace

bool isLoopbackEndpoint(std::string_view url) {
    const auto hostStart = url.find("://");
    if (hostStart == std::string_view::npos) return false;
    std::string_view host = url.substr(hostStart + 3);
    if (host.starts_with("[::1]")) return true;
    host = host.substr(0, host.find_first_of(":/"));
    return host == "localhost" || host == "127.0.0.1";
}

void mergeProvider(std::vector<HeaderProvider>& list, HeaderProvider p) {
    if (p.badge == ProviderBadge::Offline) return;
    for (HeaderProvider& h : list)
        if (h.badge == p.badge && h.label == p.label) {
            h.routes += p.routes;
            return;
        }
    list.push_back(std::move(p));
    std::sort(list.begin(), list.end(), [](const HeaderProvider& a, const HeaderProvider& b) {
        return std::tie(a.badge, a.label) < std::tie(b.badge, b.label);
    });
}

std::vector<HeaderProvider> providerBadges(const orch::RoutingTable& routing, const ai::ProviderProfileRegistry& profiles) {
    std::map<std::string, std::size_t> uses;  // profile id -> routes
    auto count = [&](const orch::RouteTarget& t) {
        if (!t.offline && !t.profileId.empty()) ++uses[t.profileId];
    };
    count(routing.defaultTarget());
    for (const auto& [role, t] : routing.roles()) count(t);
    for (const auto& [task, t] : routing.tasks()) count(t);

    std::vector<HeaderProvider> out;
    for (const auto& [id, n] : uses) {
        HeaderProvider h;
        h.routes = n;
        if (const ai::ProviderProfile* p = profiles.find(id)) {
            h.badge = badgeOf(*p);
            if (h.badge == ProviderBadge::Offline) continue;
            h.label = std::string(providerBadgeLabel(h.badge));
            if (!p->label.empty()) h.label += " (" + p->label + ")";
        } else {
            h.badge = ProviderBadge::Unknown;
            h.label = std::string(providerBadgeLabel(h.badge));
        }
        out.push_back(std::move(h));
    }
    std::sort(out.begin(), out.end(), [](const HeaderProvider& a, const HeaderProvider& b) {
        return std::tie(a.badge, a.label) < std::tie(b.badge, b.label);
    });
    // Merge entries that ended with the same visible label (e.g. two unknown profiles).
    std::vector<HeaderProvider> merged;
    for (auto& h : out) {
        if (!merged.empty() && merged.back().badge == h.badge && merged.back().label == h.label) merged.back().routes += h.routes;
        else merged.push_back(std::move(h));
    }
    return merged;
}

std::optional<std::uint64_t> committedSequence(std::string_view token) {
    if (!token.starts_with("w1-")) return std::nullopt;
    const std::string_view rest = token.substr(3);
    const auto dash = rest.find('-');
    if (dash == std::string_view::npos || dash == 0) return std::nullopt;
    std::uint64_t v = 0;
    const auto [ptr, ec] = std::from_chars(rest.data(), rest.data() + dash, v);
    if (ec != std::errc() || ptr != rest.data() + dash) return std::nullopt;
    return v;
}

std::string elide(std::string_view text, std::size_t max) {
    // Count UTF-8 code points (continuation bytes 10xxxxxx are not counted).
    std::vector<std::size_t> starts;
    for (std::size_t i = 0; i < text.size(); ++i)
        if ((static_cast<unsigned char>(text[i]) & 0xC0) != 0x80) starts.push_back(i);
    if (starts.size() <= max) return std::string(text);
    const std::size_t keep = max >= 3 ? max - 3 : 0;
    const std::size_t cut = keep < starts.size() ? starts[keep] : text.size();
    return std::string(text.substr(0, cut)) + "...";
}

HeaderView buildProjectHeader(const HeaderInput& in) {
    HeaderView v;
    const std::string title = in.songTitle.empty() ? std::string("Untitled song") : in.songTitle;
    v.song = element(elide(title), "Song: " + title, "Song " + title);

    v.draft = !in.branchIsMain;
    const std::string status = in.branchIsMain ? "accepted" : "draft";
    v.branch = element(elide(in.branch) + " (" + status + ")",
                       "Branch " + in.branch + ": " +
                           (in.branchIsMain ? "the accepted music of this song"
                                            : "a draft; it changes the accepted music only when you promote it"),
                       "Branch " + in.branch + ", " + status);

    // Head: the committed revision the document observed (never an in-memory state).
    std::optional<std::uint64_t> head;
    if (in.mode != StorageMode::Legacy) {
        head = committedSequence(in.revisionToken);
        if (head && *head == 0) head.reset();
    }
    auto revisionText = [](std::optional<std::uint64_t> r) {
        return r ? "Revision " + std::to_string(*r) : std::string("No saved revision yet");
    };

    std::string saveText, saveTip;
    switch (in.mode) {
        case StorageMode::Legacy:
            v.save = in.legacyDirty ? HeaderSave::NotSaved
                                    : (in.legacyHasPath ? HeaderSave::SavedToFile : HeaderSave::NoChanges);
            v.revision = element("No revisions (file mode)",
                                 "This song is a single file, not a project folder; it has no saved revisions.",
                                 "No revisions, file mode");
            saveText = std::string(headerSaveLabel(v.save));
            saveTip = v.save == HeaderSave::NotSaved ? "Changes are not written to the file yet. Use File > Save."
                      : v.save == HeaderSave::SavedToFile ? "The song file matches what you see."
                                                          : "Nothing to save yet.";
            break;
        case StorageMode::ReadOnly:
            v.save = HeaderSave::ReadOnly;
            v.revision = element(revisionText(head), "The stored revision shown read-only.", revisionText(head));
            saveText = "Read-only";
            saveTip = "This song is open in another window, so this window cannot change it. Nothing here is unsaved.";
            break;
        case StorageMode::Attached: {
            std::optional<std::uint64_t> shown = head;
            switch (in.save.state) {
                case ws::SaveState::Clean:
                    v.save = HeaderSave::NoChanges;
                    saveText = "No changes";
                    saveTip = head ? revisionText(head) + " is saved in the project folder." : "Nothing is saved yet.";
                    break;
                case ws::SaveState::Pending:
                case ws::SaveState::Saving:
                    v.save = in.save.state == ws::SaveState::Pending ? HeaderSave::NotSaved : HeaderSave::Saving;
                    v.safeRevision = head;
                    saveText = std::string(headerSaveLabel(v.save));
                    if (v.save == HeaderSave::NotSaved && head)
                        saveText += " - revision " + std::to_string(*head) + " is safe";
                    saveTip = v.save == HeaderSave::NotSaved ? "Your latest change is not written yet."
                                                             : "Writing your latest change now; it is not safe yet.";
                    if (head) saveTip += " " + revisionText(head) + " and everything before it are safe.";
                    break;
                case ws::SaveState::Saved: {
                    const std::optional<std::uint64_t> committed =
                        in.save.token && in.save.token->sequence > 0 ? std::optional<std::uint64_t>(in.save.token->sequence)
                                                                      : head;
                    if (committed) {
                        v.save = HeaderSave::Saved;
                        v.savedRevision = committed;
                        shown = committed;
                        saveText = "Saved - revision " + std::to_string(*committed);
                        saveTip = revisionText(committed) + " is written to the project folder and survives a restart.";
                    } else {  // never a bare "Saved"
                        v.save = HeaderSave::NoChanges;
                        saveText = "No changes";
                        saveTip = "Nothing is saved yet.";
                    }
                    break;
                }
                case ws::SaveState::Failed:
                    v.save = HeaderSave::SaveFailed;
                    v.retryOffered = true;
                    v.safeRevision = head;
                    saveText = "Save failed";
                    if (head) saveText += " - revision " + std::to_string(*head) + " is safe";
                    if (in.save.saving) saveText += " (retrying)";
                    saveTip = "Save failed: " + (in.save.error ? ws::personFaultText(*in.save.error) : std::string("unknown error")) +
                              ". Your change is kept in memory and paid requests are paused until saving works.";
                    if (head) saveTip += " " + revisionText(head) + " and everything before it are safe.";
                    saveTip += " Use Edit > Retry save.";
                    break;
            }
            v.revision = element(revisionText(shown),
                                 shown ? "The latest revision written to the project folder."
                                       : "No revision has been written yet.",
                                 revisionText(shown));
            break;
        }
    }
    v.saveState = element(saveText, saveTip, "Save state: " + saveText);

    // Draft checkpoints (MG-343): drafts only, never a saved revision.
    std::string draftsText = "No drafts", draftsTip = "No unsaved drafts (plan text, session notes) are waiting.";
    if (in.checkpoint) {
        const ws::CheckpointView& cv = *in.checkpoint;
        if (cv.error) {
            draftsText = "Draft checkpoint failed: " + ws::personFaultText(*cv.error);
            draftsTip = "Drafts could not be kept; they stay in memory and a later checkpoint retries.";
        } else if (cv.dirty) {
            draftsText = "Drafts not kept yet";
            draftsTip = "Draft changes are kept by the next periodic checkpoint.";
        } else if (cv.last) {
            draftsText = "Drafts kept " + utcClock(cv.last->createdAt) + " UTC";
            draftsTip = "Drafts were last kept at " + ws::formatUtc(cv.last->createdAt) +
                        ". Drafts are not versions of the song.";
        }
    }
    v.drafts = element(draftsText, draftsTip, draftsText);

    // Providers: kinds only, never an origin, key or path.
    std::string provText, provTip;
    if (in.providers.empty()) {
        provText = "Offline";
        provTip = "Every role uses the built-in algorithms; nothing is sent to a provider.";
    } else {
        for (const HeaderProvider& p : in.providers) {
            if (!provText.empty()) provText += ", ";
            provText += p.label;
            provTip += p.label + ": " + std::to_string(p.routes) + (p.routes == 1 ? " route" : " routes") + ". ";
        }
        provTip += "Nothing is sent without your consent.";
    }
    if (in.runningProviderJobs > 0)
        provText += "; " + std::to_string(in.runningProviderJobs) +
                    (in.runningProviderJobs == 1 ? " provider job running" : " provider jobs running");
    v.providers = element(provText, provTip, "Providers: " + provText);
    return v;
}

}  // namespace mg::shell
