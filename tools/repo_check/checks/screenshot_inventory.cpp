// screenshot-inventory (CTest governance.screenshot_inventory, governance.screenshot_inventory_selftest and, through
// tests/repo_check/r6-271/screenshot_driver.cmake, ux.screenshot_inventory_plan; MG-847): MG-302 /
// MG-431 / MG-609 native on-screen screenshot inventory, the display-free part. Port of the former
// scripts/screenshot_inventory.py (build, check, plan-check, self-test) with the same rules, lines and exit codes; the
// process-starting modes (capture, plan-run) live in the CMake driver because this program starts no process.
//   mg_repo_check screenshot-inventory build --raw DIR --evidence DIR [--feature MG-302|MG-609] [--budget-bytes N]
//       Writes DIR/manifest.json (every capture with name, size, SHA-256, window/state, theme, DPI; the cross-check
//       against tools/repo_check/data/ux/inventory.json with a recorded reason for each uncaptured item;
//       for MG-609 also the cross-check against resources/ux/ia-catalogue.json and the 18
//       AI-first surfaces) and copies the PNGs that fit the budget. MG-609 also writes a README.md template.
//   mg_repo_check screenshot-inventory check [--manifest PATH] [--feature MG-302|MG-609]
//       The latest MG-302 manifest and, when present, the latest MG-609 manifest under .autonomy/evidence/<F>/native-*/
//       (completeness, hashes and sizes of committed PNGs, budget, labels, no absolute or user-profile paths, README
//       statements, owner review pending). No MG-609 manifest yet: reported as pending. Needs no display.
//   mg_repo_check screenshot-inventory plan-check --plan PATH
//       The dry-run plan covers the 18 AI-first surfaces, every Panels group, Settings section, guided tour step and
//       Review section, and every Studio 2.0 catalogue page/tab/panel/dock; no image was written; no path leaks.
//   mg_repo_check screenshot-inventory self-test [--plant DIR]
//       Synthetic raw captures -> MG-609 manifest -> check passes; each injected defect fails. --plant writes the
//       synthetic capture, the built manifest, every defect variant and the plans to DIR (for the parity record).
// Exit 0 OK, 1 defects, 2 usage errors. No network, no process start.
#include <algorithm>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <regex>
#include <set>

#include "repo_check.h"
#include "midigenesis/core/platform.h"
#include "shot_util.h"
#include "ux_json.h"

namespace mg::repo_check::ux {
namespace {

const char* kInventory = "tools/repo_check/data/ux/inventory.json";
const char* kCatalogue = "resources/ux/ia-catalogue.json";
constexpr std::int64_t kBudget = 5'000'000;
const std::set<std::string> kThemes = {"dark", "high-contrast", "light"};  // sorted like Python sorted()

std::string review(const std::string& f) { return f == "MG-302" ? "owner-pending (MG-431)" : "owner-pending (MG-609)"; }

const std::vector<std::string> kR4Surfaces = {
    "start_screen", "connect_claude", "local_offer", "connection_status", "ai_song_flow", "context_ai_actions",
    "ai_activity", "page_create", "page_edit", "page_arrange", "page_review", "panels_tab",
    "command_palette", "settings_window", "level_switch", "guided_tour", "composer_tools", "roles_cost_note"};
const std::vector<std::string> kR4Themed = {"start_screen", "connect_claude", "local_offer", "connection_status",
                                            "page_create", "page_edit", "page_arrange", "page_review", "panels_tab",
                                            "command_palette", "settings_window", "guided_tour"};
const std::vector<std::string> kR4Kinds = {"page", "tab", "panel", "dock", "dialog"};

// Recorded reasons for inventoried dialogs a single unattended capture run cannot reach (keyed by inventory id).
const std::vector<std::pair<std::string, std::string>> kReasons = {
    {"dialog:QMessageBox:Recover", "startup-only prompt shown when a recovery journal from an interrupted session exists; the run starts clean"},
    {"dialog:QMessageBox:Unsaved changes", "shown on close with unsaved edits; the run closes with the discard decider so nothing is kept"},
    {"dialog:QMessageBox", "untitled confirmation boxes (export replace, track removal) need an existing export folder or a track selected for removal; not created to avoid changing data"},
    {"dialog:QFileDialog:New song workspace folder", "second picker of Import archive / Restore backup, reached only after a real archive or backup folder is chosen in the first picker (rejected here)"},
    {"dialog:QFileDialog:Export into", "opened from inside the export assistant after choosing an export; the assistant itself is captured"},
    {"dialog:QFileDialog:Export song", "opened by the classic export path after a song exists; the run has no song"},
    {"dialog:QFileDialog:Folder for the new song", "opened from the quick start wizard's folder button; the wizard is not shown on a clean start in this run"},
    {"dialog:QFileDialog:Save alternative as new song", "arrangement template panel action that needs a song with sections; the panel is not hosted in a window on main"},
    {"dialog:QInputDialog:Generate with extension", "needs an installed extension generator; the run uses an empty temporary extension folder"},
    {"dialog:QInputDialog:Promote candidate", "needs at least one assistant candidate revision in the song workspace"},
    {"dialog:QInputDialog:Restore version", "needs more than one version in the song workspace; the run's workspace is new"},
    {"dialog:QInputDialog:Switch branch", "needs a second branch in the song workspace; the run's workspace has only main"},
    {"dialog:QMessageBox:Cancel run", "session controls confirmation; needs a running composer session"},
    {"dialog:QMessageBox:Promote draft", "session controls confirmation; needs an autonomous or collaborative session with a draft"},
    {"dialog:QMessageBox:Delete composition", "library panel confirmation; needs a saved composition in the library"},
    {"dialog:QMessageBox:Delete this request?", "prompt history confirmation; needs a saved request"},
    {"dialog:QMessageBox:Delete transcripts", "transcript controls confirmation; needs stored transcripts"},
    {"dialog:QMessageBox:Import portable archive", "shown after a real archive is chosen in the first picker (rejected here)"},
    {"dialog:QMessageBox:Promote candidate", "needs an assistant candidate revision"},
    {"dialog:QMessageBox:Remove candidates", "storage dialog confirmation; needs removable candidates"},
    {"dialog:QMessageBox:Replace the brief?", "template panel confirmation; needs a non-empty brief"},
    {"dialog:QMessageBox:Reset choices", "preference feedback panel confirmation; the panel is not hosted in a window on main"},
    {"dialog:QMessageBox:Restore backup", "shown after a real backup folder is chosen in the first picker (rejected here)"},
    {"dialog:QMessageBox:Restore version", "needs more than one version in the song workspace"},
    {"dialog:QMessageBox:Send again", "revision request panel confirmation; the panel is not hosted in a window on main"},
    {"dialog:QMessageBox:Start a new composer session", "composer session confirmation; needs an existing session"},
    {"dialog:QFileDialog:Export evaluation", "the evaluation export buttons are disabled until a song is evaluated; the run has no song"},
    {"dialog:QFileDialog:Export preview as MIDI", "generator export is disabled until a preview exists; the run makes no preview"},
    {"dialog:QFileDialog:Export portable archive", "needs an open song workspace in the classic shell; the classic run is unattached (Studio 2.0 run shows its own result)"},
    {"dialog:HistorySearchDialog", "needs an attached song workspace with history"},
    {"dialog:MergeDialog", "needs a second branch to merge from"},
    {"dialog:StorageDialog", "needs an attached song workspace"},
    {"dialog:RegisterPlannerDialog", "added by MG-638 after the latest native capture run; recorded at the next native re-capture"},
    {"dialog:TranscriptControlsDialog", "Tools > Transcripts was triggered in both shells; the transcript store was not connected in this run (status message: no workspace project is open), so the dialog did not open"},
};
// MG-609: recorded reasons for catalogue items one capture run cannot reach (keyed by catalogue id).
const std::vector<std::pair<std::string, std::string>> kR4Reasons = {
    {"dialog:QuickStartWizard", "File > New song opens only in a window without an attached song workspace; every capture window opens a temporary song workspace"},
    {"dialog:TakeReviewDialog", "shown by Stop after a MIDI recording; the run opens mock MIDI ports and records nothing"},
    {"dialog:ProviderHandoffDialog", "built (MG-461) but not opened from any menu (catalogue: not reachable today)"},
    {"dialog:QMessageBox:Consent needed", "role settings confirmation shown only when a provider is chosen for a role without recorded consent; nothing is chosen or accepted in the run"},
};
// Visualization and candidate panels that exist on main but are not hosted in any studio window.
const std::vector<std::string> kUnhosted = {
    "RoleCatalogPanel", "RoleTaskCardsPanel", "ProgressMapPanel", "TaskEventStrip", "ProvenanceBadgeLabel",
    "CompareMetricsPanel", "CandidateAnnotationPanel", "PreferenceFeedbackPanel", "RevisionRequestPanel",
    "VariantRankingPanel", "CandidateBrowserPanel", "CandidateDiffPanel", "SideBySideRollPanel", "TimelineComparePanel",
    "AgentOverlayPanel", "AgentFindingsPanel", "AgentHandoffPanel", "StageHistoryPanel", "TaskConflictPanel",
    "ResultSummaryPanel", "ArrangementTemplatePanel", "RegionLockPanel", "AbAuditionPanel"};

std::vector<std::string> readmePhrases(const std::string& f) {
    if (f == "MG-302") return {"remote desktop", "native", "owner-pending", "mg-431", "dpi"};
    return {"remote desktop", "native", "owner-pending", "mg-609", "dpi", "mock"};
}

// The README template of the former script; it names the CMake capture driver that replaced the script command (see
// docs/lab/engineering/rounds/round4/screenshots.md).
const char* kReadme609 = R"(# MG-609 native screenshots (Round 4)

Actual captures of the live studio on the native Windows platform (not offscreen), taken by
`tests/tools/screenshot_inventory` started through `tests/repo_check/r6-271/screenshot_driver.cmake` (`-DMODE=capture`)
by the lead with the owner's agreement. The run may have used Remote Desktop; the screen, DPI and `remote_session`
fields of `manifest.json` say what the capture saw. Shot themes are the studio's own three themes; the Windows contrast
state during the run is recorded separately in `os_contrast`.

- Round 4 pass: start screen, guided tour, Connect Claude, announced offline fallback, connection status, local model
  offer, the four Studio pages in both levels and three themes, Review sections, every Panels tab anchor, command
  palette, Settings window sections, AI activity, contextual AI actions, AI song flow, composer session and Roles role
  settings. Providers were mock only (scripted model list that refuses, scripted local detection, fake key held in
  memory); nothing was contacted.
- The MG-302 passes (classic and Studio 2.0 windows, docks and reachable dialogs) ran in the same capture.
- Every shot: name, size, SHA-256, window/state, theme and DPI in `manifest.json`; PNGs within the 5 MB budget are
  committed here, the rest are identified by hash only. Coverage against tools/repo_check/data/ux/inventory.json and
  resources/ux/ia-catalogue.json gives a reason for everything not captured.
- Owner visual review: owner-pending (MG-609). No human or owner result is recorded here.
)";

const std::string* lookup(const std::vector<std::pair<std::string, std::string>>& t, const std::string& k) {
    for (const auto& [key, v] : t)
        if (key == k) return &v;
    return nullptr;
}

// ---- small Python-like helpers -------------------------------------------------------------------------------------

const PJ& val(const PJ& o, std::string_view k) {  // o.get(k) by reference; a shared null when missing
    static const PJ none;
    const PJ* p = o.get(k);
    return p ? *p : none;
}
bool truthy(const PJ& o, std::string_view k) {
    const PJ* p = o.get(k);
    return p && p->truthy();
}
std::string sval(const PJ& o, std::string_view k) {  // str(o.get(k)) for strings, "" for missing or non-string
    const PJ* p = o.get(k);
    return p && p->isStr() ? p->s : std::string();
}
bool eqStr(const PJ& o, std::string_view k, std::string_view v) {
    const PJ* p = o.get(k);
    return p && p->isStr() && p->s == v;
}
std::int64_t toInt(const PJ* p) {  // int(x)
    if (!p) return 0;
    if (p->t == PJ::T::Int) return p->i;
    if (p->t == PJ::T::Float) return static_cast<std::int64_t>(p->d);
    if (p->t == PJ::T::Bool) return p->b ? 1 : 0;
    if (p->isStr()) {
        try {
            return std::stoll(pyStrip(p->s));
        } catch (...) {
            return 0;
        }
    }
    return 0;
}
std::string fileOf(const PJ& s) { return pyStr(val(s, "file")); }  // str(s.get("file"))

std::string reprSorted(std::set<std::string> v) { return pyReprList({v.begin(), v.end()}); }

// PATH_LEAK = (?<![A-Za-z])[A-Za-z]:[\\/]|\\Users\\|/Users/|AppData (re.IGNORECASE)
bool pathLeak(const std::string& t) {
    const std::string low = pyLower(t);
    if (low.find("\\users\\") != std::string::npos || low.find("/users/") != std::string::npos ||
        low.find("appdata") != std::string::npos)
        return true;
    for (std::size_t k = 0; k + 2 < t.size(); ++k)
        if (isAlpha(t[k]) && !(static_cast<unsigned char>(t[k]) & 0x80) && t[k + 1] == ':' && (t[k + 2] == '\\' || t[k + 2] == '/') &&
            (k == 0 || !(isAlpha(t[k - 1]) && !(static_cast<unsigned char>(t[k - 1]) & 0x80))))
            return true;
    return false;
}

std::optional<PJ> loadJson(const fs::path& p) {
    const auto text = readUniversal(p);
    if (!text) return std::nullopt;
    auto parsed = parse(*text);
    return parsed.value;
}

bool isPng(const std::string& name) {
    // Path.glob("*.png") is case-insensitive on Windows
    return endsWith(mg::platform::kCaseInsensitiveFileNames ? pyLower(name) : name, ".png");
}

std::vector<std::string> pngNames(const fs::path& d) {
    std::vector<std::string> out;
    for (const auto& p : listDir(d, &isPng)) out.push_back(utf8(p.filename()));
    return out;
}

// ---- coverage ------------------------------------------------------------------------------------------------------

std::pair<PJ, std::vector<std::string>> coverage(const PJ& capture, const PJ& inv) {
    const auto& shots = val(capture, "shots").list();
    std::set<std::string> capturedIds, rowIds;
    for (const auto& s : shots)
        if (truthy(s, "inventory_id")) capturedIds.insert(pyStr(val(s, "inventory_id")));
    PJ rows = PJ::arr();
    auto filesOf = [&](const std::string& cid) {
        std::vector<std::string> files;
        for (const auto& s : shots)
            if (eqStr(s, "inventory_id", cid)) files.push_back(sval(s, "file"));
        std::sort(files.begin(), files.end());
        return files;
    };
    for (const char* kind : {"docks", "dialogs"}) {
        for (const auto& d : val(inv, kind).list()) {
            const std::string cid = sval(d, "id");
            const auto files = filesOf(cid);
            PJ r = PJ::obj();
            r.set("id", PJ::string(cid));
            r.set("kind", PJ::string(std::string(kind) == "docks" ? "dock" : "dialog"));
            r.set("captured", PJ::boolean(!files.empty()));
            r.set("files", PJ::strList(files));
            PJ reason;
            if (files.empty()) {
                if (std::string(kind) == "docks") reason = PJ::string("dock not found in the classic run");
                else if (const auto* why = lookup(kReasons, cid)) reason = PJ::string(*why);
                else reason = PJ::string("no entry point reachable without choosing data or accepting a prompt");
            }
            r.set("reason", reason);
            rows.push(r);
            rowIds.insert(cid);
        }
    }
    std::vector<std::string> extra;
    for (const auto& id : capturedIds)
        if (!rowIds.count(id)) extra.push_back(id);
    return {rows, extra};
}

std::vector<const PJ*> catalogueItems(const PJ& cat) {
    std::vector<const PJ*> out;
    for (const auto& it : val(cat, "items").list()) {
        const std::string kind = sval(it, "kind");
        if (std::find(kR4Kinds.begin(), kR4Kinds.end(), kind) == kR4Kinds.end()) continue;
        bool studio2 = false;
        for (const auto& sh : val(it, "shells").list()) studio2 = studio2 || (sh.isStr() && sh.s == "studio2");
        if (!studio2) continue;
        const PJ home = val(it, "home");
        if (home.isObj() && eqStr(home, "type", "retire")) continue;
        out.push_back(&it);
    }
    return out;
}

std::set<std::string> shotCatalogueIds(const PJ& s) {
    std::set<std::string> ids;
    for (const char* k : {"catalogue_id", "inventory_id"})
        if (truthy(s, k)) ids.insert(pyStr(val(s, k)));
    const std::string subj = sval(s, "subject");
    static const std::regex dockTab(R"(dock:([^/]+)/tab:([\s\S]+))");
    std::smatch m;
    if (std::regex_match(subj, m, dockTab)) ids.insert("tab:" + m[1].str() + "/" + m[2].str());
    if (eqStr(s, "kind", "window") && startsWith(subj, "page:")) ids.insert(subj);
    return ids;
}

PJ r4Reason(const PJ& it) {
    const std::string cid = sval(it, "id");
    if (const auto* r = lookup(kR4Reasons, cid)) return PJ::string(*r);
    if (const auto* r = lookup(kReasons, cid)) return PJ::string(*r);
    const PJ* reach = it.get("reachable_today");
    if (reach && !reach->truthy()) {
        const PJ cur = val(it, "current");
        return PJ::string("catalogue: not reachable today (" + (cur.truthy() ? pyStr(cur) : std::string("no entry point")) + ")");
    }
    if (eqStr(it, "kind", "dialog")) return PJ::string("no entry point reachable without choosing data or accepting a prompt");
    return PJ();
}

PJ round4Coverage(const std::vector<PJ>& shots, const PJ& cat, bool generic) {
    std::map<std::string, std::set<std::string>> byId;
    for (const auto& s : shots)
        for (const auto& cid : shotCatalogueIds(s)) byId[cid].insert(sval(s, "file"));
    PJ rows = PJ::arr();
    for (const PJ* it : catalogueItems(cat)) {
        const std::string cid = sval(*it, "id");
        std::vector<std::string> files;
        if (byId.count(cid)) files.assign(byId[cid].begin(), byId[cid].end());
        PJ reason;
        if (files.empty()) {
            reason = r4Reason(*it);
            if (reason.isNull() && generic)
                reason = PJ::string(sval(*it, "kind") + " not reached by the Panels tab anchors or the page captures in this run");
        }
        PJ r = PJ::obj();
        r.set("id", PJ::string(cid));
        r.set("kind", val(*it, "kind"));
        r.set("captured", PJ::boolean(!files.empty()));
        r.set("files", PJ::strList(files));
        r.set("reason", reason);
        rows.push(r);
    }
    return rows;
}

PJ catalogueSummary(const PJ& cat) {
    PJ out = PJ::obj();
    const std::vector<std::pair<std::string, std::string>> kinds = {
        {"menu", "menus are part of every window capture (menu bar); menus are not opened (no input)"},
        {"area", "areas (header, page tabs, transport, level switch, task strip) are part of the window and page captures"},
        {"action", "actions are commands, not screenshot subjects; their menus and dialogs are covered above"}};
    for (const auto& [kind, why] : kinds) {
        std::int64_t n = 0;
        for (const auto& it : val(cat, "items").list()) {
            if (!eqStr(it, "kind", kind)) continue;
            for (const auto& sh : val(it, "shells").list())
                if (sh.isStr() && sh.s == "studio2") {
                    ++n;
                    break;
                }
        }
        PJ e = PJ::obj();
        e.set("items", PJ::integer(n));
        e.set("reason", PJ::string(why));
        out.set(kind, e);
    }
    return out;
}

PJ r4SurfaceFiles(const std::vector<PJ>& shots) {
    PJ out = PJ::obj();
    for (const auto& sid : kR4Surfaces) {
        std::vector<std::string> files;
        for (const auto& s : shots)
            if (eqStr(s, "r4_surface", sid)) files.push_back(sval(s, "file"));
        std::sort(files.begin(), files.end());
        out.set(sid, PJ::strList(files));
    }
    return out;
}

// ---- build ---------------------------------------------------------------------------------------------------------

std::set<std::string> representative(const std::vector<PJ>& shots, std::int64_t budget, const std::string& feature) {
    std::set<std::string> commit;
    std::int64_t used = 0;
    auto kindIn = [](const PJ& s, std::initializer_list<const char*> ks) {
        for (const char* k : ks)
            if (eqStr(s, "kind", k)) return true;
        return false;
    };
    std::vector<std::function<bool(const PJ&)>> tiers;
    if (feature == "MG-609") {
        tiers = {
            [&](const PJ& s) { return kindIn(s, {"r4-dialog"}); },
            [&](const PJ& s) { return kindIn(s, {"r4-page"}) && eqStr(s, "theme", "light"); },
            [&](const PJ& s) { return kindIn(s, {"r4-indicator", "r4-menu", "r4-window", "r4-panels-group"}); },
            [&](const PJ& s) { return kindIn(s, {"r4-panel"}) && !truthy(s, "panels_group"); },
            [&](const PJ& s) { return kindIn(s, {"r4-section", "r4-step"}); },
            [&](const PJ& s) { return kindIn(s, {"r4-page"}); },
            [&](const PJ& s) { return kindIn(s, {"r4-panel"}); },
            [&](const PJ& s) { return kindIn(s, {"dialog"}); },
            [&](const PJ& s) { return kindIn(s, {"window"}) && eqStr(s, "shell", "classic"); },
            [&](const PJ& s) { return kindIn(s, {"dock", "dock-tab"}); },
        };
    }
    std::vector<std::vector<const PJ*>> lists;
    if (feature == "MG-609") {
        for (const auto& t : tiers) {
            std::vector<const PJ*> l;
            for (const auto& s : shots)
                if (t(s)) l.push_back(&s);
            lists.push_back(l);
        }
    } else {  // MG-302: one window per shell and theme, the edit page, compose page, and the first dialogs
        std::vector<const PJ*> l;
        for (const auto& s : shots) {
            const std::string subj = sval(s, "subject");
            if (eqStr(s, "kind", "window") && (eqStr(s, "shell", "classic") || subj.find("edit") != std::string::npos ||
                                               subj.find("compose") != std::string::npos))
                l.push_back(&s);
        }
        for (const auto& s : shots)
            if (eqStr(s, "kind", "dialog")) l.push_back(&s);
        for (const auto& s : shots)
            if (eqStr(s, "kind", "dock") && eqStr(s, "shell", "classic")) l.push_back(&s);
        lists.push_back(l);
    }
    for (const auto& tier : lists) {
        std::vector<const PJ*> l;
        for (const PJ* s : tier)
            if (!truthy(*s, "blank")) l.push_back(s);
        std::stable_sort(l.begin(), l.end(), [](const PJ* a, const PJ* b) { return toInt(a->get("bytes")) < toInt(b->get("bytes")); });
        for (const PJ* s : l) {
            const std::string f = sval(*s, "file");
            const std::int64_t b = toInt(s->get("bytes"));
            if (!commit.count(f) && used + b <= budget) {
                commit.insert(f);
                used += b;
            }
        }
    }
    return commit;
}

int fail(const std::string& msg) {  // Python sys.exit(msg): message on stderr, exit 1
    std::cerr << msg << "\n";
    return kExitDefects;
}

int cmdBuild(const fs::path& root, const fs::path& raw, const fs::path& ev, const std::string& feature, std::int64_t budget) {
    const auto captureOpt = loadJson(raw / "capture.json");
    if (!captureOpt) return fail("cannot read " + utf8(raw / "capture.json"));
    PJ capture = *captureOpt;
    std::error_code ec;
    PJ run = PJ::obj();
    if (fs::exists(raw / "capture-run.json", ec))
        if (auto r = loadJson(raw / "capture-run.json")) run = *r;
    const auto invOpt = loadJson(root / pathFromUtf8(kInventory));
    if (!invOpt) return fail(std::string("cannot read ") + kInventory);
    const PJ& inv = *invOpt;
    PJ* shotsPj = capture.get("shots");
    if (!shotsPj || !shotsPj->isArr()) return fail("capture.json has no shots");
    std::vector<PJ>& shots = shotsPj->a;
    bool planned = eqStr(capture, "mode", "dry-run");
    for (const auto& s : shots) planned = planned || truthy(s, "planned");
    if (planned) return fail("a dry-run plan is not a capture; refusing to build a manifest from it");
    for (const auto& s : shots) {
        const fs::path p = raw / pathFromUtf8(sval(s, "file"));
        const auto h = shot::sha256File(p);
        if (!h || *h != sval(s, "sha256") || static_cast<std::int64_t>(fs::file_size(p, ec)) != toInt(s.get("bytes")))
            return fail("hash/size mismatch for " + sval(s, "file"));
    }
    std::int64_t total = 0, okBytes = 0;
    for (const auto& s : shots) {
        total += toInt(s.get("bytes"));
        if (!truthy(s, "blank")) okBytes += toInt(s.get("bytes"));
    }
    std::set<std::string> commit;
    if (okBytes <= budget) {
        for (const auto& s : shots)
            if (!truthy(s, "blank")) commit.insert(sval(s, "file"));
    } else {
        commit = representative(shots, budget, feature);
    }
    fs::create_directories(ev, ec);
    for (const auto& name : pngNames(ev)) fs::remove(ev / pathFromUtf8(name), ec);
    for (auto& s : shots) {
        const bool c = commit.count(sval(s, "file")) != 0;
        s.set("committed", PJ::boolean(c));
        if (c) fs::copy_file(raw / pathFromUtf8(sval(s, "file")), ev / pathFromUtf8(sval(s, "file")),
                             fs::copy_options::overwrite_existing, ec);
    }
    auto [rows, extra] = coverage(capture, inv);
    std::int64_t committedN = 0, committedBytes = 0, blankN = 0, invCaptured = 0;
    for (const auto& s : shots) {
        if (truthy(s, "committed")) ++committedN, committedBytes += toInt(s.get("bytes"));
        if (truthy(s, "blank")) ++blankN;
    }
    for (const auto& r : rows.a)
        if (truthy(r, "captured")) ++invCaptured;
    const auto nRows = static_cast<std::int64_t>(rows.a.size());

    PJ m = PJ::obj();
    m.set("schema_version", PJ::integer(1));
    m.set("feature", PJ::string(feature));
    m.set("related", feature == "MG-302" ? PJ::strList({"MG-431"}) : PJ::strList({"MG-302", "MG-431", "MG-608"}));
    m.set("label", PJ::string("actual native on-screen captures"));
    m.set("generator", PJ::string(pyStr(val(capture, "generator")) + " + mg_repo_check screenshot-inventory"));
    for (const char* k : {"captured_at_utc", "platform", "qt_version", "style", "system_color_scheme", "remote_session",
                          "screen", "screens", "renderer"})
        m.set(k, val(capture, k));
    // MG-3443: the themes that the studio applied and, apart from them, the contrast theme of Windows during the run.
    m.set("studio_themes", capture.has("studio_themes") ? val(capture, "studio_themes") : PJ::strList({kThemes.begin(), kThemes.end()}));
    PJ contrast = PJ::obj();
    contrast.set("observed", PJ::boolean(false));
    contrast.set("on", PJ());
    contrast.set("scheme", PJ());
    contrast.set("source", PJ::string("unavailable"));
    contrast.set("reason", PJ::string("not recorded by this capture"));
    m.set("os_contrast", capture.has("os_contrast") ? val(capture, "os_contrast") : contrast);
    m.set("isolation", PJ::string(
        "temporary INI settings for every QSettings, temporary journal/library/extensions/song workspace, empty "
        "in-memory credential store, no audio device, mock MIDI ports, no network object, no provider call; no mouse "
        "or keyboard input"));
    m.set("registry_changed_and_restored", run.has("registry_changed_and_restored") ? val(run, "registry_changed_and_restored") : PJ::arr());
    m.set("capture_exit", val(run, "exit"));
    m.set("human_visual_review", PJ::string(review(feature)));
    PJ storage = PJ::obj();
    storage.set("committed_png_budget_bytes", PJ::integer(budget));
    storage.set("all_png_bytes", PJ::integer(total));
    storage.set("committed_png_bytes", PJ::integer(committedBytes));
    storage.set("uncommitted", PJ::string("kept outside git on the capturing computer; identified here by SHA-256"));
    m.set("storage", storage);
    PJ counts = PJ::obj();
    counts.set("shots", PJ::integer(static_cast<std::int64_t>(shots.size())));
    counts.set("blank", PJ::integer(blankN));
    counts.set("committed", PJ::integer(committedN));
    counts.set("inventory_items", PJ::integer(nRows));
    counts.set("inventory_captured", PJ::integer(invCaptured));
    counts.set("inventory_missing_with_reason", PJ::integer(nRows - invCaptured));
    m.set("counts", counts);
    m.set("shots", *shotsPj);
    m.set("inventory_coverage", rows);
    m.set("captured_outside_inventory", PJ::strList(extra));
    PJ unhosted = PJ::arr();
    for (const auto& p : kUnhosted) {
        PJ e = PJ::obj();
        e.set("panel", PJ::string(p));
        e.set("reason", PJ::string("exists on main but no studio window hosts it (no window state to capture); covered by its own offscreen GUI test"));
        unhosted.push(e);
    }
    m.set("unhosted_panels", unhosted);
    m.set("run_notes", capture.has("notes") ? val(capture, "notes") : PJ::arr());
    m.set("errors", capture.has("errors") ? val(capture, "errors") : PJ::arr());
    std::string r4Line;
    if (feature == "MG-609") {
        const auto catOpt = loadJson(root / pathFromUtf8(kCatalogue));
        if (!catOpt) return fail(std::string("cannot read ") + kCatalogue);
        const PJ r4rows = round4Coverage(shots, *catOpt, true);
        m.set("isolation", PJ::string(sval(m, "isolation") +
            "; Round 4 pass: in-memory credential store holding a fake key, scripted mock Claude model list that "
            "refuses the connection, scripted mock local detection (found / no server); no socket"));
        const PJ surfaces = r4SurfaceFiles(shots);
        m.set("round4_surfaces", surfaces);
        m.set("round4_coverage", r4rows);
        m.set("catalogue_summary", catalogueSummary(*catOpt));
        std::int64_t r4c = 0, surf = 0;
        for (const auto& r : r4rows.a)
            if (truthy(r, "captured")) ++r4c;
        for (const auto& [k, v] : surfaces.o)
            if (v.truthy()) ++surf;
        const auto n4 = static_cast<std::int64_t>(r4rows.a.size());
        PJ* c = m.get("counts");
        c->set("round4_items", PJ::integer(n4));
        c->set("round4_captured", PJ::integer(r4c));
        c->set("round4_missing_with_reason", PJ::integer(n4 - r4c));
        c->set("round4_surfaces_captured", PJ::integer(surf));
        if (!fs::exists(ev / "README.md", ec)) writeLf(ev / "README.md", kReadme609);
        r4Line = " round4=" + std::to_string(r4c) + "/" + std::to_string(n4);
    }
    writeLf(ev / "manifest.json", dumps(m, 2) + "\n");
    std::cout << "built " << feature << " manifest: shots=" << shots.size() << " committed=" << committedN
              << " inventory=" << invCaptured << "/" << nRows << r4Line << "\n";
    return kExitOk;
}

// ---- check ---------------------------------------------------------------------------------------------------------

std::optional<fs::path> latestManifest(const fs::path& root, const std::string& feature) {
    const fs::path base = root / ".autonomy" / "evidence" / feature;
    std::vector<std::pair<std::string, fs::path>> found;
    std::error_code ec;
    for (fs::directory_iterator it(base, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = utf8(it->path().filename());
        if (!startsWith(name, "native-")) continue;
        const fs::path m = it->path() / "manifest.json";
        if (fs::is_regular_file(m, ec))
            found.emplace_back(mg::platform::kCaseInsensitiveFileNames ? pyLower(name) : name, m);
    }
    if (found.empty()) return std::nullopt;
    std::sort(found.begin(), found.end());
    return found.back().second;
}

std::vector<std::string> checkRound4(const fs::path& root, const PJ& m, const std::set<std::string>& names) {
    std::vector<std::string> errs;
    const auto& shots = val(m, "shots").list();
    const auto cat = loadJson(root / pathFromUtf8(kCatalogue)).value_or(PJ::obj());
    const PJ surfaces = truthy(m, "round4_surfaces") ? val(m, "round4_surfaces") : PJ::obj();
    for (const auto& sid : kR4Surfaces) {
        std::vector<std::string> listed;
        const PJ* l = surfaces.get(sid);
        if (l && l->truthy())
            for (const auto& f : l->list()) listed.push_back(pyStr(f));
        std::vector<std::string> actual;
        for (const auto& s : shots)
            if (eqStr(s, "r4_surface", sid)) actual.push_back(sval(s, "file"));
        if (actual.empty()) errs.push_back("Round 4 surface " + sid + " has no shot");
        auto a = listed, b = actual;
        std::sort(a.begin(), a.end());
        std::sort(b.begin(), b.end());
        bool missing = false;
        for (const auto& f : listed) missing = missing || !names.count(f);
        if (a != b || missing) errs.push_back("round4_surfaces entry for " + sid + " does not match the shots");
    }
    for (const auto& sid : kR4Themed) {
        std::set<std::string> got;
        for (const auto& s : shots)
            if (eqStr(s, "r4_surface", sid)) got.insert(pyStr(val(s, "theme")));
        if (!got.empty() && got != kThemes) {
            std::set<std::string> diff;
            for (const auto& t : kThemes)
                if (!got.count(t)) diff.insert(t);
            errs.push_back("Round 4 surface " + sid + " lacks themes " + reprSorted(diff));
        }
    }
    std::vector<std::string> rowOrder;
    std::map<std::string, const PJ*> rows;
    for (const auto& r : val(m, "round4_coverage").list()) {
        const std::string id = pyStr(val(r, "id"));
        if (!rows.count(id)) rowOrder.push_back(id);
        rows[id] = &r;
    }
    std::set<std::string> expected;
    for (const PJ* it : catalogueItems(cat)) expected.insert(sval(*it, "id"));
    for (const auto& cid : expected) {
        const auto f = rows.find(cid);
        if (f == rows.end()) {
            errs.push_back("catalogue item without Round 4 coverage row: " + cid);
            continue;
        }
        const PJ& r = *f->second;
        if (truthy(r, "captured")) {
            const auto& files = val(r, "files").list();
            bool bad = files.empty();
            for (const auto& x : files) bad = bad || !names.count(pyStr(x));
            if (bad) errs.push_back(cid + " marked captured without listed shots");
        } else if (pyStrip(truthy(r, "reason") ? pyStr(val(r, "reason")) : std::string()).empty()) {
            errs.push_back(cid + " not captured and no reason recorded");
        }
    }
    for (const auto& cid : rowOrder)
        if (!expected.count(cid)) errs.push_back("Round 4 coverage row for an id not in the catalogue: " + cid);
    const PJ counts = val(m, "counts");
    if (!pyEqual(val(counts, "round4_items"), PJ::integer(static_cast<std::int64_t>(rows.size()))))
        errs.push_back("Round 4 counts do not match the coverage rows");
    if (!val(m, "catalogue_summary").isObj()) errs.push_back("catalogue_summary missing");
    return errs;
}

// MG-3443: the studio's theme list and the observed contrast theme of Windows, both or neither (neither: recorded before).
void checkContrastFields(const PJ& m, std::vector<std::string>& errs) {
    const bool themes = m.has("studio_themes"), contrast = m.has("os_contrast");
    if (themes != contrast) errs.push_back("manifest has studio_themes or os_contrast without the other");
    if (themes && dumps(val(m, "studio_themes"), -1) != dumps(PJ::strList({kThemes.begin(), kThemes.end()}), -1))
        errs.push_back("studio_themes must be exactly dark, high-contrast, light");
    if (!contrast) return;
    const auto malformed = [&](const std::string& what) { errs.push_back("os_contrast is malformed: " + what); };
    const PJ c = val(m, "os_contrast");
    if (!c.isObj()) return malformed("not an object");
    const PJ observed = val(c, "observed"), on = val(c, "on"), scheme = val(c, "scheme"), reason = val(c, "reason");
    if (!eqStr(c, "source", "SPI_GETHIGHCONTRAST") && !eqStr(c, "source", "unavailable")) malformed("unknown source " + pyStr(val(c, "source")));
    if (!observed.isBool()) return malformed("observed is not yes or no");
    if (observed.b) {
        if (!on.isBool()) malformed("on is not yes or no");
        if (!scheme.isStr() && !scheme.isNull()) malformed("scheme is neither a name nor empty");
        if (on.isBool() && !on.b && !scheme.isNull()) malformed("a scheme although contrast is off");
    } else {
        if (!on.isNull() || !scheme.isNull()) malformed("a value although nothing was observed");
        if (!reason.isStr() || reason.s.empty()) malformed("no reason although nothing was observed");
    }
}

std::pair<std::vector<std::string>, std::string> checkManifest(const fs::path& root, const fs::path& mpath,
                                                               const std::string& feature, std::int64_t budget) {
    std::vector<std::string> errs;
    const std::string text = readUniversal(mpath).value_or(std::string());
    const auto parsed = parse(text);
    if (!parsed.value) return {{"manifest is not valid JSON: " + parsed.error}, ""};
    const PJ& m = *parsed.value;
    const fs::path d = mpath.parent_path();
    const auto inv = loadJson(root / pathFromUtf8(kInventory)).value_or(PJ::obj());
    std::error_code ec;
    if (pathLeak(text)) errs.push_back("manifest contains an absolute or user-profile path");
    const PJ feat = m.has("feature") ? val(m, "feature") : PJ::string("MG-302");
    if (!(feat.isStr() && feat.s == feature)) errs.push_back("manifest feature is " + pyStr(val(m, "feature")) + ", expected " + feature);
    if (!eqStr(m, "platform", "windows")) errs.push_back("platform is not the native windows platform");
    if (!eqStr(m, "human_visual_review", review(feature))) errs.push_back("human visual review must stay " + review(feature));
    for (const char* k : {"screen", "renderer", "qt_version", "captured_at_utc"})
        if (!truthy(m, k)) errs.push_back(std::string("missing ") + k);
    const auto& shots = val(m, "shots").list();
    if (shots.empty()) errs.push_back("no shots");
    checkContrastFields(m, errs);
    std::set<std::string> names;
    for (const auto& s : shots) {
        const std::string f = fileOf(s);
        for (const char* k : {"file", "bytes", "sha256", "shell", "kind", "subject", "state", "theme", "method", "width",
                              "height", "device_pixel_ratio"})
            if (!s.has(k)) errs.push_back("shot " + f + " lacks " + k);
        if (!eqStr(s, "label", "actual")) errs.push_back("shot " + f + " is not labelled actual");
        if (truthy(s, "planned")) errs.push_back("shot " + f + " is a dry-run plan entry, not a capture");
        const PJ theme = val(s, "theme");
        if (!(theme.isStr() && kThemes.count(theme.s))) errs.push_back("shot " + f + " has an unknown theme " + pyStr(theme));
        if (names.count(f)) errs.push_back("duplicate shot " + f);
        names.insert(f);
        const std::string sha = s.has("sha256") ? pyStr(val(s, "sha256")) : std::string();
        static const std::regex hex64("[0-9a-f]{64}");
        if (!std::regex_match(sha, hex64)) errs.push_back("bad sha256 for " + f);
        const fs::path p = d / pathFromUtf8(f);
        if (truthy(s, "committed") && truthy(s, "blank")) errs.push_back("blank capture committed: " + f);
        if (truthy(s, "committed")) {
            if (!fs::exists(p, ec)) {
                errs.push_back("committed PNG missing: " + f);
            } else {
                const auto h = shot::sha256File(p);
                if (!h || *h != sval(s, "sha256") || static_cast<std::int64_t>(fs::file_size(p, ec)) != toInt(s.get("bytes")))
                    errs.push_back("hash or size mismatch: " + f);
            }
        } else if (fs::exists(p, ec)) {
            errs.push_back("uncommitted PNG present: " + f);
        }
    }
    std::set<std::string> committedFiles;
    for (const auto& s : shots)
        if (truthy(s, "committed")) committedFiles.insert(sval(s, "file"));
    std::int64_t pngBytes = 0;
    bool unlisted = false;
    for (const auto& n : pngNames(d)) {
        unlisted = unlisted || !committedFiles.count(n);
        pngBytes += static_cast<std::int64_t>(fs::file_size(d / pathFromUtf8(n), ec));
    }
    if (unlisted) errs.push_back("PNG files not listed as committed in the manifest");
    if (pngBytes > budget) errs.push_back("committed PNGs exceed the " + std::to_string(budget) + " byte budget");
    // Completeness against the UX inventory.
    std::vector<std::string> covOrder;
    std::map<std::string, const PJ*> cov;
    for (const auto& r : val(m, "inventory_coverage").list()) {
        const std::string id = pyStr(val(r, "id"));
        if (!cov.count(id)) covOrder.push_back(id);
        cov[id] = &r;
    }
    std::set<std::string> invIds;
    for (const char* kind : {"docks", "dialogs"})
        for (const auto& item : val(inv, kind).list()) {
            const std::string id = sval(item, "id");
            invIds.insert(id);
            const auto f = cov.find(id);
            if (f == cov.end()) {
                errs.push_back("inventory item without coverage row: " + id);
                continue;
            }
            const PJ& r = *f->second;
            if (truthy(r, "captured")) {
                const auto& files = val(r, "files").list();
                bool bad = files.empty();
                for (const auto& x : files) bad = bad || !names.count(pyStr(x));
                if (bad) errs.push_back(id + " marked captured without listed shots");
            } else if (pyStrip(truthy(r, "reason") ? pyStr(val(r, "reason")) : std::string()).empty()) {
                errs.push_back(id + " not captured and no reason recorded");
            }
        }
    for (const auto& rid : covOrder)
        if (!invIds.count(rid)) errs.push_back("coverage row for an id not in inventory.json: " + rid);
    auto lacking = [&](const std::set<std::string>& got) {
        std::set<std::string> diff;
        for (const auto& t : kThemes)
            if (!got.count(t)) diff.insert(t);
        return reprSorted(diff);
    };
    for (const char* shell : {"classic", "studio2"}) {
        std::set<std::string> got;
        for (const auto& s : shots)
            if (eqStr(s, "shell", shell) && eqStr(s, "kind", "window")) got.insert(pyStr(val(s, "theme")));
        if (got != kThemes) errs.push_back(std::string(shell) + " window lacks themes " + lacking(got));
    }
    for (const char* ws : {"compose", "edit", "arrange", "analyze", "history"}) {
        std::set<std::string> got;
        for (const auto& s : shots)
            if (eqStr(s, "shell", "studio2") && eqStr(s, "kind", "window") && eqStr(s, "subject", std::string("page:") + ws))
                got.insert(pyStr(val(s, "theme")));
        if (got != kThemes) errs.push_back(std::string("studio2 page ") + ws + " lacks themes " + lacking(got));
    }
    const PJ c = val(m, "counts");
    if (!pyEqual(val(c, "shots"), PJ::integer(static_cast<std::int64_t>(shots.size()))) ||
        !pyEqual(val(c, "inventory_items"), PJ::integer(static_cast<std::int64_t>(cov.size()))))
        errs.push_back("counts do not match the lists");
    if (feature == "MG-609") {
        auto r4 = checkRound4(root, m, names);
        errs.insert(errs.end(), r4.begin(), r4.end());
    }
    const fs::path readme = d / "README.md";
    if (!fs::exists(readme, ec)) {
        errs.push_back("README.md missing");
    } else {
        const std::string rtext = readUniversal(readme).value_or(std::string());
        const std::string rt = pyLower(rtext);
        for (const auto& phrase : readmePhrases(feature))
            if (rt.find(phrase) == std::string::npos) errs.push_back("README lacks '" + phrase + "'");
        if (pathLeak(rtext)) errs.push_back("README contains an absolute or user-profile path");
    }
    std::int64_t committedN = 0, covCaptured = 0;
    for (const auto& s : shots)
        if (truthy(s, "committed")) ++committedN;
    for (const auto& [k, r] : cov)
        if (truthy(*r, "captured")) ++covCaptured;
    std::string summary = "shots=" + std::to_string(shots.size()) + " committed=" + std::to_string(committedN) +
                          " inventory=" + std::to_string(covCaptured) + "/" + std::to_string(cov.size()) + " captured";
    if (feature == "MG-609") {
        const auto& r4 = val(m, "round4_coverage").list();
        std::int64_t r4c = 0, surf = 0;
        for (const auto& r : r4)
            if (truthy(r, "captured")) ++r4c;
        const PJ s4 = truthy(m, "round4_surfaces") ? val(m, "round4_surfaces") : PJ::obj();
        for (const auto& [k, v] : s4.o)
            if (v.truthy()) ++surf;
        summary += " round4=" + std::to_string(r4c) + "/" + std::to_string(r4.size()) + " captured, surfaces=" +
                   std::to_string(surf) + "/18";
    }
    return {errs, summary + ", rest with reasons"};
}

int cmdCheck(const fs::path& root, const std::optional<fs::path>& manifest, std::optional<std::string> feature) {
    if (manifest && !feature) {
        const auto m = loadJson(*manifest);
        feature = m && m->has("feature") ? pyStr(val(*m, "feature")) : std::string("MG-302");
    }
    const std::vector<std::string> features = feature ? std::vector<std::string>{*feature}
                                                      : std::vector<std::string>{"MG-302", "MG-609"};
    bool failed = false;
    std::vector<std::string> parts;
    std::error_code ec;
    for (const auto& f : features) {
        const std::optional<fs::path> mpath = manifest ? manifest : latestManifest(root, f);
        if (!mpath || !fs::exists(*mpath, ec)) {
            if (f == "MG-609" && !manifest) {
                std::cout << "MG-609 capture pending (lead run with owner agreement): no manifest under "
                             ".autonomy/evidence/MG-609/native-*/\n";
                parts.push_back("MG-609 pending");
                continue;
            }
            if (!manifest) {
                // Owner 2026-12-05: .autonomy/evidence/ is local only (not in git); a fresh clone or CI has no capture
                // manifests. The check runs where they are present.
                std::cout << "local evidence not available: no " << f << " manifest under .autonomy/evidence/" << f
                          << "/native-*/ (not in git; checked where present)\n";
                parts.push_back(f + " not available locally");
                continue;
            }
            std::cout << "ERROR no " << f << " manifest\n";
            failed = true;
            continue;
        }
        const auto [errs, summary] = checkManifest(root, *mpath, f, kBudget);
        if (!errs.empty()) {
            for (const auto& e : errs) std::cout << "ERROR " << f << ": " << e << "\n";
            std::cout << f << " manifest FAIL (" << errs.size() << " problems)\n";
            failed = true;
        } else {
            std::cout << f << " manifest OK " << summary << "\n";
            parts.push_back(f + " ok");
        }
    }
    if (failed) {
        std::cout << "screenshot_inventory: FAIL\n";
        return kExitDefects;
    }
    std::cout << "screenshot_inventory: OK (" << join(parts, ", ") << ")\n";
    return kExitOk;
}

// ---- dry-run plan --------------------------------------------------------------------------------------------------

std::pair<std::vector<std::string>, std::string> checkPlan(const fs::path& root, const PJ& plan,
                                                           const std::optional<fs::path>& planDir) {
    std::vector<std::string> errs;
    if (pathLeak(dumps(plan, -1))) errs.push_back("plan contains an absolute or user-profile path");
    if (!eqStr(plan, "mode", "dry-run")) errs.push_back("plan mode is not dry-run");
    if (!eqStr(plan, "platform", "offscreen")) errs.push_back("plan was not made on the offscreen platform");
    for (const auto& e : val(plan, "errors").list()) errs.push_back("tool error: " + pyStr(e));
    const auto& shots = val(plan, "shots").list();
    if (shots.empty()) errs.push_back("plan has no planned captures");
    checkContrastFields(plan, errs);  // MG-3443
    bool record = false;
    for (const auto& s : shots) record = record || !truthy(s, "planned") || s.has("sha256");
    if (record) errs.push_back("plan contains a capture record (a dry-run writes planned entries only)");
    if (planDir && !pngNames(*planDir).empty()) errs.push_back("the dry-run wrote an image");
    for (const auto& sid : kR4Surfaces) {
        bool any = false;
        for (const auto& s : shots) any = any || eqStr(s, "r4_surface", sid);
        if (!any) errs.push_back("Round 4 surface " + sid + " not planned");
    }
    for (const auto& sid : kR4Themed) {
        std::set<std::string> got;
        for (const auto& s : shots)
            if (eqStr(s, "r4_surface", sid)) got.insert(pyStr(val(s, "theme")));
        if (!got.empty() && got != kThemes) {
            std::set<std::string> diff;
            for (const auto& t : kThemes)
                if (!got.count(t)) diff.insert(t);
            errs.push_back("Round 4 surface " + sid + " lacks themes " + reprSorted(diff));
        }
    }
    const auto cat = loadJson(root / pathFromUtf8(kCatalogue)).value_or(PJ::obj());
    std::set<std::string> groups, gotGroups;
    for (const auto& g : val(cat, "panels_groups").list()) groups.insert(sval(g, "id"));
    for (const auto& s : shots)
        if (eqStr(s, "kind", "r4-panel") && truthy(s, "panels_group")) gotGroups.insert(pyStr(val(s, "panels_group")));
    std::set<std::string> missingGroups;
    for (const auto& g : groups)
        if (!gotGroups.count(g)) missingGroups.insert(g);
    if (!missingGroups.empty()) errs.push_back("Panels groups not planned: " + reprSorted(missingGroups));
    for (const auto& sec : val(cat, "settings_sections").list()) {
        bool any = false;
        for (const auto& s : shots) any = any || eqStr(s, "subject", "settings:" + sval(sec, "id"));
        if (!any) errs.push_back("Settings section " + sval(sec, "id") + " not planned");
    }
    std::set<std::string> steps;
    for (const auto& s : shots)
        if (eqStr(s, "r4_surface", "guided_tour")) steps.insert(pyStr(val(s, "subject")));
    for (int n = 1; n < 8; ++n)
        if (!steps.count("guided tour step " + std::to_string(n)))
            errs.push_back("guided tour step " + std::to_string(n) + " not planned");
    bool review = false;
    for (const auto& s : shots) review = review || (eqStr(s, "kind", "r4-section") && startsWith(pyStr(val(s, "subject")), "review:"));
    if (!review) errs.push_back("no Review section planned");
    for (const char* level : {"simple", "professional"}) {
        bool any = false;
        for (const auto& s : shots) any = any || (eqStr(s, "kind", "r4-page") && eqStr(s, "level", level));
        if (!any) errs.push_back(std::string("no page planned at level ") + level);
    }
    const PJ rows = round4Coverage(shots, cat, false);
    std::int64_t planned = 0;
    for (const auto& r : rows.a) {
        if (truthy(r, "captured")) ++planned;
        else if (!eqStr(r, "kind", "dialog") && !truthy(r, "reason"))
            errs.push_back("catalogue item not planned and without a reason: " + sval(r, "id"));
    }
    int surf = 0;
    for (const auto& sid : kR4Surfaces) {
        bool any = false;
        for (const auto& s : shots) any = any || eqStr(s, "r4_surface", sid);
        surf += any ? 1 : 0;
    }
    return {errs, "surfaces=" + std::to_string(surf) + "/18 planned=" + std::to_string(shots.size()) + " catalogue=" +
                      std::to_string(planned) + "/" + std::to_string(rows.a.size())};
}

int cmdPlanCheck(const fs::path& root, const fs::path& p) {
    std::error_code ec;
    if (!fs::exists(p, ec)) {
        std::cout << "screenshot plan: FAIL no plan file " << utf8(p.filename()) << "\n";
        return kExitDefects;
    }
    const auto plan = loadJson(p);
    if (!plan) {
        std::cout << "screenshot plan: FAIL plan file " << utf8(p.filename()) << " is not valid JSON\n";
        return kExitDefects;
    }
    const auto [errs, summary] = checkPlan(root, *plan, p.parent_path());
    if (!errs.empty()) {
        for (const auto& e : errs) std::cout << "ERROR " << e << "\n";
        std::cout << "screenshot plan: FAIL (" << errs.size() << " problems)\n";
        return kExitDefects;
    }
    std::cout << "screenshot plan: OK " << summary << "\n";
    return kExitOk;
}

// ---- self-test -----------------------------------------------------------------------------------------------------

std::string safeName(const std::string& s) {  // re.sub(r"[^A-Za-z0-9-]+", "_", s)
    std::string out;
    bool run = false;
    for (char c : s) {
        const bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
        if (ok) {
            out.push_back(c);
            run = false;
        } else if (!run) {
            out.push_back('_');
            run = true;
        }
    }
    return out;
}

PJ syntheticCapture(const fs::path& raw) {
    PJ shots = PJ::arr();
    int seed = 0;
    auto add = [&](const std::string& shell, const std::string& kind, const std::string& subject, const std::string& theme,
                   const std::string& surface) {
        ++seed;
        const std::string name = safeName(shell + "-" + kind + "-" + subject + "-" + theme).substr(0, 90) + "-" +
                                 std::to_string(seed) + ".png";
        const std::string data = shot::tinyPng(seed);
        writeLf(raw / pathFromUtf8(name), data);
        PJ s = PJ::obj();
        s.set("file", PJ::string(name));
        s.set("shell", PJ::string(shell));
        s.set("kind", PJ::string(kind));
        s.set("subject", PJ::string(subject));
        s.set("state", PJ::string("synthetic " + subject));
        s.set("theme", PJ::string(theme));
        s.set("method", PJ::string("synthetic self-test fixture"));
        s.set("label", PJ::string("actual"));
        s.set("platform", PJ::string("windows"));
        s.set("width", PJ::integer(6));
        s.set("height", PJ::integer(4));
        s.set("device_pixel_ratio", PJ::integer(1));
        s.set("bytes", PJ::integer(static_cast<std::int64_t>(data.size())));
        s.set("sha256", PJ::string(shot::sha256Hex(data)));
        s.set("blank", PJ::boolean(false));
        if (!surface.empty()) s.set("r4_surface", PJ::string(surface));
        shots.push(s);
    };
    for (const auto& theme : kThemes) {
        add("classic", "window", "window", theme, "");
        for (const char* ws : {"compose", "edit", "arrange", "analyze", "history"})
            add("studio2", "window", std::string("page:") + ws, theme, "");
        for (const auto& sid : kR4Surfaces)
            if (std::find(kR4Themed.begin(), kR4Themed.end(), sid) != kR4Themed.end() || theme == "light")
                add("round4", "r4-dialog", sid, theme, sid);
    }
    PJ capture = PJ::obj();
    capture.set("schema_version", PJ::integer(1));
    capture.set("generator", PJ::string("tests/tools/screenshot_inventory.cpp"));
    capture.set("captured_at_utc", PJ::string("2026-12-02T00:00:00Z"));
    capture.set("platform", PJ::string("windows"));
    capture.set("qt_version", PJ::string("6.x"));
    capture.set("style", PJ::string("windows11"));
    capture.set("system_color_scheme", PJ::string("light"));
    capture.set("remote_session", PJ::boolean(true));
    capture.set("studio_themes", PJ::strList({"dark", "high-contrast", "light"}));
    PJ contrast = PJ::obj();
    contrast.set("observed", PJ::boolean(true));
    contrast.set("on", PJ::boolean(true));
    contrast.set("scheme", PJ::string("High Contrast Black"));
    contrast.set("source", PJ::string("SPI_GETHIGHCONTRAST"));
    capture.set("os_contrast", contrast);
    PJ screen = PJ::obj();
    screen.set("logical_dpi", PJ::integer(96));
    screen.set("device_pixel_ratio", PJ::integer(1));
    screen.set("width", PJ::integer(1920));
    screen.set("height", PJ::integer(1080));
    capture.set("screen", screen);
    capture.set("screens", PJ::integer(1));
    capture.set("renderer", PJ::string("synthetic"));
    capture.set("mode", PJ::string("capture"));
    capture.set("shots", shots);
    capture.set("notes", PJ::arr());
    capture.set("errors", PJ::arr());
    writeLf(raw / "capture.json", dumps(capture, 2));
    return capture;
}

void copyTree(const fs::path& from, const fs::path& to) {
    std::error_code ec;
    fs::create_directories(to, ec);
    fs::copy(from, to, fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
}

void dropShots(PJ& m, const fs::path& d, const std::function<bool(const PJ&)>& pred) {
    std::vector<PJ> keep;
    std::error_code ec;
    for (const auto& s : m.get("shots")->a) {
        if (pred(s)) fs::remove(d / pathFromUtf8(sval(s, "file")), ec);
        else keep.push_back(s);
    }
    m.get("shots")->a = keep;
    m.get("counts")->set("shots", PJ::integer(static_cast<std::int64_t>(keep.size())));
}

struct Variant {
    std::string name;
    std::function<void(PJ&, const fs::path&)> mutate;
    std::int64_t budget = kBudget;
    std::string expect = {};  // MG-3443: text that one of the defect lines must have ("" = any defect)
};

PJ without(const PJ& o, const std::string& key) {
    PJ out = PJ::obj();
    for (const auto& [k, v] : o.o)
        if (k != key) out.set(k, v);
    return out;
}
void setContrast(PJ& m, const char* key, PJ value) {
    if (PJ* c = m.get("os_contrast")) c->set(key, std::move(value));
}
// MG-3443: what is wrong with the contrast fields of a manifest built from `capture` ("" = nothing).
std::string contrastCarried(const PJ& capture, const PJ& manifest) {
    if (!manifest.has("studio_themes") || !manifest.has("os_contrast")) return "the manifest has not both fields";
    if (dumps(val(manifest, "studio_themes"), -1) != dumps(PJ::strList({"dark", "high-contrast", "light"}), -1)) return "wrong studio_themes";
    const PJ got = val(manifest, "os_contrast");
    if (capture.has("os_contrast")) return dumps(got, -1) == dumps(val(capture, "os_contrast"), -1) ? "" : "os_contrast is not the captured one";
    const PJ observed = val(got, "observed");
    return observed.isBool() && !truthy(got, "observed") && eqStr(got, "reason", "not recorded by this capture") ? "" : "an old capture must say that it did not record the state";
}

std::vector<Variant> variants() {
    return {
        {"hash mismatch",
         [](PJ& m, const fs::path& d) {
             for (const auto& s : m.get("shots")->a)
                 if (truthy(s, "committed")) {
                     const fs::path p = d / pathFromUtf8(sval(s, "file"));
                     writeLf(p, readText(p).value_or(std::string()) + "x");
                     break;
                 }
         }},
        {"missing reason",
         [](PJ& m, const fs::path&) {
             for (auto& r : m.get("round4_coverage")->a)
                 if (!truthy(r, "captured")) {
                     r.set("reason", PJ::string(""));
                     break;
                 }
         }},
        {"absolute path",
         [](PJ& m, const fs::path&) {
             PJ note = PJ::obj();
             note.set("shell", PJ::string("round4"));
             note.set("what", PJ::string("x"));
             note.set("outcome", PJ::string(std::string("C:\\") + "Us" + "ers\\someone\\tmp"));
             m.set("run_notes", PJ::arr({note}));
         }},
        {"owner review not pending", [](PJ& m, const fs::path&) { m.set("human_visual_review", PJ::string("passed")); }},
        {"missing Round 4 surface",
         [](PJ& m, const fs::path& d) { dropShots(m, d, [](const PJ& s) { return eqStr(s, "r4_surface", "local_offer"); }); }},
        {"missing theme",
         [](PJ& m, const fs::path& d) {
             dropShots(m, d, [](const PJ& s) { return eqStr(s, "r4_surface", "command_palette") && eqStr(s, "theme", "dark"); });
             std::vector<std::string> files;
             for (const auto& s : m.get("shots")->a)
                 if (eqStr(s, "r4_surface", "command_palette")) files.push_back(sval(s, "file"));
             m.get("round4_surfaces")->set("command_palette", PJ::strList(files));
         }},
        {"uncommitted PNG present", [](PJ&, const fs::path& d) { writeLf(d / "stray.png", shot::tinyPng(999)); }},
        {"budget exceeded", [](PJ&, const fs::path&) {}, 10},
        {"dry-run entry in a manifest", [](PJ& m, const fs::path&) { m.get("shots")->a[0].set("planned", PJ::boolean(true)); }},
        // MG-3443: the studio's own themes and the contrast theme of Windows are two things.
        {"os contrast in the studio theme list",
         [](PJ& m, const fs::path&) { m.set("studio_themes", PJ::strList({"dark", "high-contrast", "light", "os-high-contrast"})); }, kBudget, "studio_themes must be exactly"},
        {"os contrast malformed", [](PJ& m, const fs::path&) { setContrast(m, "on", PJ::string("yes")); }, kBudget, "os_contrast is malformed"},
        {"os contrast without studio themes", [](PJ& m, const fs::path&) { m = without(m, "studio_themes"); }, kBudget, "without the other"},
        {"studio themes without os contrast", [](PJ& m, const fs::path&) { m = without(m, "os_contrast"); }, kBudget, "without the other"},
        {"os contrast from an unknown source", [](PJ& m, const fs::path&) { setContrast(m, "source", PJ::string("guess")); }, kBudget, "os_contrast is malformed"},
        {"os contrast not observed without a reason",
         [](PJ& m, const fs::path&) {
             setContrast(m, "observed", PJ::boolean(false));
             setContrast(m, "on", PJ());
             setContrast(m, "scheme", PJ());
         },
         kBudget, "os_contrast is malformed"},
    };
}

PJ planFrom(const PJ& capture) {
    PJ plan = PJ::obj();
    plan.set("mode", PJ::string("dry-run"));
    plan.set("platform", PJ::string("offscreen"));
    plan.set("errors", PJ::arr());
    PJ shots = PJ::arr();
    for (const auto& s : val(capture, "shots").list()) {
        PJ p = PJ::obj();
        for (const auto& [k, v] : s.o)
            if (k != "sha256" && k != "bytes" && k != "label" && k != "blank") p.set(k, v);
        p.set("planned", PJ::boolean(true));
        shots.push(p);
    }
    plan.set("shots", shots);
    return plan;
}

PJ withoutSurface(PJ plan, const std::string& sid) {
    std::vector<PJ> keep;
    for (const auto& s : plan.get("shots")->a)
        if (!eqStr(s, "r4_surface", sid)) keep.push_back(s);
    plan.get("shots")->a = keep;
    return plan;
}

std::string firstRepr(const std::vector<std::string>& errs) {
    return pyReprList(errs.empty() ? std::vector<std::string>{} : std::vector<std::string>{errs.front()});
}

// Runs the self-test in `tmp`; returns the exit code. With `cases`, records one case per defect.
int selfTestIn(const fs::path& root, const fs::path& tmp, Cases* cases, bool keep) {
    std::error_code ec;
    const fs::path raw = tmp / "raw";
    fs::create_directories(raw, ec);
    const PJ capture = syntheticCapture(raw);
    const fs::path ev = tmp / "native-20261202T000000Z";
    cmdBuild(root, raw, ev, "MG-609", kBudget);
    {
        const auto [errs, s] = checkManifest(root, ev / "manifest.json", "MG-609", kBudget);
        if (!errs.empty()) {
            std::vector<std::string> five(errs.begin(), errs.begin() + std::min<std::size_t>(5, errs.size()));
            std::cout << "ERROR the valid synthetic manifest fails: " << pyReprList(five) << "\n";
            std::cout << "screenshot_inventory selftest: FAIL\n";
            if (cases) cases->expect("valid synthetic manifest", false, errs.front());
            return kExitDefects;
        }
        if (cases) cases->expect("valid synthetic manifest", true);
    }
    const PJ base = *loadJson(ev / "manifest.json");
    struct Found {
        std::string name;
        bool detected;
        std::string first;
    };
    std::vector<Found> defects;
    std::string budgets;
    for (const auto& v : variants()) {
        const fs::path d = tmp / ("defect-" + std::to_string(defects.size()));
        copyTree(ev, d);
        PJ m = base;
        v.mutate(m, d);
        writeLf(d / "manifest.json", dumps(m, 2));
        const auto [errs, s] = checkManifest(root, d / "manifest.json", "MG-609", v.budget);
        const bool named = std::any_of(errs.begin(), errs.end(), [&](const std::string& e) { return e.find(v.expect) != std::string::npos; });
        defects.push_back({v.name, named, firstRepr(errs)});
        budgets += "defect-" + std::to_string(defects.size() - 1) + "\t" + v.name + "\t" + std::to_string(v.budget) + "\n";
    }
    {  // MG-3443: the built manifest holds what the capture saw; a capture without the field says so
        const PJ old = without(without(capture, "studio_themes"), "os_contrast");
        const fs::path rawOld = tmp / "raw-old", evOld = tmp / "old-20261202T000000Z";
        copyTree(raw, rawOld);
        writeLf(rawOld / "capture.json", dumps(old, 2));
        cmdBuild(root, rawOld, evOld, "MG-609", kBudget);
        const PJ builtOld = loadJson(evOld / "manifest.json").value_or(PJ::obj());
        const std::string a = contrastCarried(capture, base), b = contrastCarried(old, builtOld);
        const auto [oldErrs, oldSummary] = checkManifest(root, evOld / "manifest.json", "MG-609", kBudget);
        const PJ before = without(without(base, "studio_themes"), "os_contrast");  // a manifest recorded before MG-3443
        const fs::path evBefore = tmp / "before-20261202T000000Z";
        copyTree(ev, evBefore);
        writeLf(evBefore / "manifest.json", dumps(before, 2));
        const auto [beforeErrs, beforeSummary] = checkManifest(root, evBefore / "manifest.json", "MG-609", kBudget);
        const bool good = a.empty() && b.empty() && oldErrs.empty() && beforeErrs.empty();
        std::cout << "contrast fields built: " << (good ? "OK" : "FAIL " + a + "; " + b + "; " + firstRepr(oldErrs) + firstRepr(beforeErrs)) << "\n";
        if (cases) cases->expect("contrast fields built", good, a + b);
        if (!good) {
            std::cout << "screenshot_inventory selftest: FAIL\n";
            return kExitDefects;
        }
        PJ dropped = base;  // planted builders
        dropped.set("os_contrast", val(builtOld, "os_contrast"));
        defects.push_back({"builder drops the captured contrast", !contrastCarried(capture, dropped).empty(), contrastCarried(capture, dropped)});
        defects.push_back({"builder writes neither contrast field", !contrastCarried(capture, before).empty(), contrastCarried(capture, before)});
    }
    const PJ plan = planFrom(capture);
    const fs::path pdir = tmp / "plan";
    fs::create_directories(pdir, ec);
    const auto [pErrs, ps] = checkPlan(root, plan, pdir);
    const PJ pMissing = withoutSurface(plan, "guided_tour");
    const auto [e1, s1] = checkPlan(root, pMissing, pdir);
    bool d1 = false;
    for (const auto& e : e1) d1 = d1 || e.find("guided_tour not planned") != std::string::npos;
    defects.push_back({"plan missing surface", d1, firstRepr(e1)});
    if (keep) {  // --plant: the plans as files for the parity record
        writeLf(pdir / "plan.json", dumps(plan, 2));
        writeLf(tmp / "plan-missing" / "plan.json", dumps(pMissing, 2));
        writeLf(tmp / "plan-image" / "plan.json", dumps(plan, 2));
        writeLf(tmp / "plan-image" / "x.png", shot::tinyPng(5));
        writeLf(tmp / "defects.tsv", budgets);
    }
    writeLf(pdir / "x.png", shot::tinyPng(5));
    const auto [e2, s2] = checkPlan(root, plan, pdir);
    bool d2 = false;
    for (const auto& e : e2) d2 = d2 || e.find("wrote an image") != std::string::npos;
    defects.push_back({"plan wrote an image", d2, firstRepr(e2)});
    if (keep) fs::remove(pdir / "x.png", ec);
    bool ok = true;
    for (const auto& f : defects) {
        std::cout << "defect " << f.name << ": " << (f.detected ? "detected" : "MISSED") << " " << f.first << "\n";
        ok = ok && f.detected;
        if (cases) cases->expect(f.name, f.detected, "injected defect not detected");
    }
    bool surfaceErr = false;
    std::vector<std::string> first3;
    for (const auto& e : pErrs) {
        if (e.find("Round 4 surface") != std::string::npos) surfaceErr = true;
        if (first3.size() < 3) first3.push_back(e);
    }
    if (surfaceErr) {
        std::cout << "ERROR the complete synthetic plan reports a missing surface: " << pyReprList(first3) << "\n";
        ok = false;
    }
    if (cases) cases->expect("complete synthetic plan", !surfaceErr, "a surface is reported missing");
    if (!ok) {
        std::cout << "screenshot_inventory selftest: FAIL\n";
        return kExitDefects;
    }
    std::cout << "screenshot_inventory selftest: all " << defects.size() << " defects detected\n";
    return kExitOk;
}

void selfTest(Cases& c, const Context& ctx) {
    TempTree t("shots");
    selfTestIn(ctx.root, t.root(), &c, false);
}

int usage(const std::string& why) {
    std::cout << "usage: mg_repo_check screenshot-inventory build|check|plan-check|self-test ...: " << why << "\n";
    return kExitError;
}

int run(const Context& ctx) {
    if (ctx.args.empty()) return usage("a mode is required");
    const std::string mode = ctx.args[0];
    std::map<std::string, std::string> opt;
    for (std::size_t k = 1; k < ctx.args.size(); ++k) {
        const std::string& a = ctx.args[k];
        if (startsWith(a, "--") && k + 1 < ctx.args.size()) opt[a] = ctx.args[++k];
        else return usage("unexpected argument " + a);
    }
    auto has = [&](const char* k) { return opt.count(k) != 0; };
    auto featureOk = [](const std::string& f) { return f == "MG-302" || f == "MG-609"; };
    if (mode == "build") {
        if (!has("--raw") || !has("--evidence")) return usage("build needs --raw and --evidence");
        const std::string feature = has("--feature") ? opt["--feature"] : "MG-302";
        if (!featureOk(feature)) return usage("--feature must be MG-302 or MG-609");
        std::int64_t budget = kBudget;
        if (has("--budget-bytes")) {
            try {
                budget = std::stoll(opt["--budget-bytes"]);
            } catch (...) {
                return usage("--budget-bytes needs an integer");
            }
        }
        std::error_code ec;
        return cmdBuild(ctx.root, fs::absolute(pathFromUtf8(opt["--raw"]), ec), fs::absolute(pathFromUtf8(opt["--evidence"]), ec),
                        feature, budget);
    }
    if (mode == "check") {
        std::optional<fs::path> manifest;
        std::optional<std::string> feature;
        if (has("--manifest")) manifest = pathFromUtf8(opt["--manifest"]);
        if (has("--feature")) {
            if (!featureOk(opt["--feature"])) return usage("--feature must be MG-302 or MG-609");
            feature = opt["--feature"];
        }
        return cmdCheck(ctx.root, manifest, feature);
    }
    if (mode == "plan-check") {
        if (!has("--plan")) return usage("plan-check needs --plan");
        return cmdPlanCheck(ctx.root, pathFromUtf8(opt["--plan"]));
    }
    if (mode == "self-test") {
        if (has("--plant")) {
            const fs::path dir = pathFromUtf8(opt["--plant"]);
            std::error_code ec;
            fs::remove_all(dir, ec);
            fs::create_directories(dir, ec);
            return selfTestIn(ctx.root, dir, nullptr, true);
        }
        TempTree t("shots");
        return selfTestIn(ctx.root, t.root(), nullptr, false);
    }
    return usage("unknown mode " + mode);
}

}  // namespace

MG_REPO_CHECK(screenshot_inventory, "screenshot-inventory",
              "MG-302/MG-609 native screenshot manifests, build, dry-run plan check and self-test", run, selfTest);

}  // namespace mg::repo_check::ux
