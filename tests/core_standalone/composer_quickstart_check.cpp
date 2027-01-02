// Qt-free quick-start check (MG-448): links only mg_core and runs in every preset incl. core-only.
// Draft round trip and refusals; folder-name and location tables (Windows naming rules, network-share and synchronised
// folder warnings, occupied targets); provider options over the profile registry with offline first and default; a
// missing profile is reported, never substituted; the step machine; the new song's brief and provider choice are
// stored in ONE checkpoint, and a failing store leaves nothing to generate from.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/composer/quickstart.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/workspace/plan_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::composer;

namespace {

bool hasCode(const std::vector<LocationNote>& v, const char* code) {
    for (const auto& n : v)
        if (n.code == code) return true;
    return false;
}

ai::ProviderProfile claudeLike() {
    ai::ProfileCapabilities caps;
    caps.remote = true;
    return ai::makeProviderProfile(ai::ProviderKind::Claude, "https://api.anthropic.com", "claude-test-model", caps, "Claude").value();
}
ai::ProviderProfile qwenLike() {
    return ai::makeProviderProfile(ai::ProviderKind::LocalCompatible, "http://127.0.0.1:1234", "qwen-test-27b", {}, "Local Qwen").value();
}

QuickStartDraft sample() {
    QuickStartDraft d;
    d.title = "Morning song";
    d.brief.prompt = "A bright acoustic morning song";
    d.brief.tempo = 100;
    d.parent = "C:\\Music\\Songs";
    return d;
}

}  // namespace

MG_TEST_MAIN(composer_quickstart_check) {
    // ---- draft text form ----
    {
        QuickStartDraft d = sample();
        d.provider = ai::referenceTo(qwenLike());
        d.planNow = false;
        const std::string t = quickStartToText(d);
        auto back = parseQuickStart(t);
        CHECK(back.ok());
        CHECK(back.value() == d);
        CHECK(quickStartToText(back.value()) == t);
        QuickStartDraft def;
        CHECK(def.provider.id == ai::offlineProviderProfile().id);
        CHECK(def.planNow);
        auto defBack = parseQuickStart(quickStartToText(def));
        CHECK(defBack.ok() && defBack.value() == def);
        CHECK(!parseQuickStart("nope").ok());
        CHECK(parseQuickStart("{\"schema\":\"other\"}").error().code == "composer.quickstart.schema");
        std::string withKey = t;
        withKey.insert(1, "\"api_key\":\"x\",");
        CHECK(parseQuickStart(withKey).error().code == "composer.quickstart.unknown");
        QuickStartDraft longTitle = sample();
        longTitle.title = std::string(kMaxTitleBytes + 1, 't');
        CHECK(parseQuickStart(quickStartToText(longTitle)).error().code == "composer.quickstart.limit");
        // MG-4932: the wizard's own reader gives every over-long text back whole, with the strict reader's code
        const auto keptWhole = [](const QuickStartDraft& typed, const char* code) {
            const std::string text = quickStartToText(typed);
            std::vector<Error> over;
            const auto kept = parseKeptQuickStart(text, over);
            const auto strict = parseQuickStart(text);
            return kept.ok() && kept.value() == typed && quickStartToText(kept.value()) == text && over.size() == 1 && over[0].code == code &&
                   !strict.ok() && strict.error().code == code && strict.error().message == over[0].message;
        };
        CHECK(keptWhole(longTitle, "composer.quickstart.limit"));
        QuickStartDraft longFolder = sample(), longPrompt = sample(), longMood = sample(), longInstrument = sample(), longConstraint = sample(), manyLines = sample();
        longFolder.parent = "C:\\" + std::string(kMaxParentBytes, 'f');
        longPrompt.brief.prompt = std::string(kMaxPromptBytes, 'p') + "!";
        longMood.brief.mood = std::string(kMaxMoodBytes + 1, 'm');
        longInstrument.brief.instruments = {"Piano", std::string(kMaxInstrumentBytes + 1, 'i')};
        longConstraint.brief.constraints = {std::string(kMaxConstraintBytes + 1, 'c'), "no drums"};
        manyLines.brief.constraints = std::vector<std::string>(kMaxConstraints + 1, "no drums");
        CHECK(keptWhole(longFolder, "composer.quickstart.limit"));
        CHECK(keptWhole(longPrompt, "composer.brief.limit"));
        CHECK(keptWhole(longMood, "composer.brief.limit"));
        CHECK(keptWhole(longInstrument, "composer.brief.limit"));
        CHECK(keptWhole(longConstraint, "composer.brief.limit"));
        CHECK(keptWhole(manyLines, "composer.brief.limit"));
        std::vector<Error> over;
        QuickStartDraft huge = longPrompt;  // over the strict reader's 256 KiB for the whole text as well
        huge.title = longTitle.title;
        huge.brief.prompt = std::string(1024u * 1024u, 'p') + "!";
        auto hugeBack = parseKeptQuickStart(quickStartToText(huge), over);
        CHECK(hugeBack.ok() && hugeBack.value() == huge && over.size() == 2);
        CHECK(parseQuickStart(quickStartToText(huge)).error().code == "composer.quickstart.json");
        over.clear();
        QuickStartDraft full = sample();  // exactly at the limits: nothing to say
        full.title = std::string(kMaxTitleBytes, 't');
        full.brief.prompt = std::string(kMaxPromptBytes, 'p');
        CHECK(parseKeptQuickStart(quickStartToText(full), over).value() == full && over.empty() && parseQuickStart(quickStartToText(full)).ok());
        // what is damaged, unknown or not text is refused by both, with the same code
        const std::string good = quickStartToText(longPrompt);
        const auto swapped = [&](const std::string& from, const std::string& to) {
            std::string s = good;
            const auto at = s.find(from);
            return at == std::string::npos ? std::string() : s.replace(at, from.size(), to);
        };
        for (const std::string& bad : {std::string("nope"), withKey, good.substr(0, good.size() / 2), swapped("\"plan_now\":true", "\"plan_now\":1"),
                                       swapped("\"tempo\":100.0", "\"tempo\":\"100\""), swapped("\"tempo\":100.0", "\"tempi\":100.0"),
                                       swapped("\"constraints\":[]", "\"constraints\":[],\"reading\":99")}) {
            CHECK(!bad.empty());
            const auto kept = parseKeptQuickStart(bad, over);
            CHECK(!kept.ok());
            const auto strict = parseQuickStart(bad);
            CHECK(!strict.ok() && (strict.error().code == kept.error().code || strict.error().code == "composer.brief.limit"));
        }
        // a secret-looking field in the provider reference is refused by the profile parser
        std::string secret = quickStartToText(sample());
        const auto pos = secret.find("\"provider\":{");
        CHECK(pos != std::string::npos);
        secret.insert(pos + 12, "\"token\":\"abc\",");
        CHECK(!parseQuickStart(secret).ok());
    }
    // ---- folder names ----
    {
        CHECK(proposeFolderName("Morning song") == "Morning song");
        CHECK(proposeFolderName("a<b>c:d\"e/f\\g|h?i*j") == "a-b-c-d-e-f-g-h-i-j");
        CHECK(proposeFolderName("tab\there") == "tab-here");
        CHECK(proposeFolderName("") == kUntitledFolder);
        CHECK(proposeFolderName("   ") == kUntitledFolder);
        CHECK(proposeFolderName("...") == kUntitledFolder);
        CHECK(proposeFolderName("Song. ") == "Song");
        CHECK(proposeFolderName("  Song  ") == "Song");
        CHECK(proposeFolderName("CON") == "CON song");
        CHECK(proposeFolderName("con") == "con song");
        CHECK(proposeFolderName("NUL.txt") == "NUL song.txt");
        CHECK(checkLocation("C:\\Music", proposeFolderName("NUL.txt"), {}).ok());
        CHECK(proposeFolderName("COM1") == "COM1 song");
        CHECK(proposeFolderName("LPT9") == "LPT9 song");
        CHECK(proposeFolderName("Console") == "Console");
        // MG-1093c: the shared device-name rule of MG-1093b (COM0/LPT0, CONIN$/CONOUT$, superscript digits).
        CHECK(proposeFolderName("COM0") == "COM0 song");
        CHECK(proposeFolderName("lpt0") == "lpt0 song");
        CHECK(proposeFolderName("CONIN$") == "CONIN$ song");
        CHECK(proposeFolderName("CONOUT$.mid") == "CONOUT$ song.mid");
        CHECK(proposeFolderName("conin$ .mid") == "conin$  song.mid");
        CHECK(checkLocation("C:\\Music", proposeFolderName("conin$ .mid"), {}).ok());
        CHECK(proposeFolderName("COM\xC2\xB9") == "COM\xC2\xB9 song");
        for (const char* t : {"COM0", "LPT0", "CONIN$", "CONOUT$", "conout$.txt", "Com0 .mid", "COM\xC2\xB3", "LPT\xC2\xB2"})
            CHECK(checkLocation("C:\\Music", proposeFolderName(t), {}).ok());
        const std::string longest = proposeFolderName(std::string(200, 'x'));
        CHECK(longest.size() == kMaxFolderChars);
        CHECK(proposeFolderName("Caf\xC3\xA9 song") == "Caf\xC3\xA9 song");
        const std::string uni = proposeFolderName(std::string(100, 'a') + "\xC3\xA9");  // cut on a code point boundary
        CHECK(uni.size() == kMaxFolderChars);
    }
    // ---- locations ----
    {
        LocationFacts none;
        auto ok = checkLocation("C:\\Music", "Song", none);
        CHECK(ok.ok() && ok.warnings.empty());
        CHECK(ok.path == "C:\\Music\\Song");
        CHECK(checkLocation("C:\\Music\\", "Song", none).path == "C:\\Music\\Song");
        CHECK(checkLocation("C:\\", "Song", none).path == "C:\\Song");
        CHECK(checkLocation("C:/Music/", "Song", none).path == "C:/Music\\Song");
        CHECK(hasCode(checkLocation("songs", "Song", none).problems, "composer.location.relative"));
        CHECK(hasCode(checkLocation("C:songs", "Song", none).problems, "composer.location.relative"));
        CHECK(hasCode(checkLocation("", "Song", none).problems, "composer.location.relative"));
        CHECK(hasCode(checkLocation("C:\\Music", "", none).problems, "composer.location.empty"));
        CHECK(hasCode(checkLocation("C:\\Music", "a?b", none).problems, "composer.location.chars"));
        CHECK(hasCode(checkLocation("C:\\Music", "Song.", none).problems, "composer.location.chars"));
        CHECK(hasCode(checkLocation("C:\\Music", "AUX", none).problems, "composer.location.reserved"));
        CHECK(hasCode(checkLocation("C:\\NUL\\x", "Song", none).problems, "composer.location.reserved"));
        // MG-1093c: the newly covered device forms are refused as the folder and as a parent component.
        for (const char* f : {"COM0", "LPT0", "CONIN$", "conout$ .txt", "lpt0.mid"})
            CHECK(hasCode(checkLocation("C:\\Music", f, none).problems, "composer.location.reserved"));
        CHECK(hasCode(checkLocation("C:\\COM0\\x", "Song", none).problems, "composer.location.reserved"));
        CHECK(hasCode(checkLocation("C:\\Music\\CONIN$", "Song", none).problems, "composer.location.reserved"));
        for (const char* f : {"COM10", "CONIN", "CONOUT$x", "Console", "COM\xE2\x81\xB4"})
            CHECK(!hasCode(checkLocation("C:\\Music", f, none).problems, "composer.location.reserved"));
        CHECK(hasCode(checkLocation("C:\\Music\\..\\x", "Song", none).problems, "composer.location.relative"));
        // docs/lab/macos.md MAC-RUN-013: POSIX absolute parents are full locations off Windows (joined with '/'); on
        // Windows they stay relative. POSIX relative and dotted parents are refused everywhere.
        if constexpr (mg::platform::kWindows) {
            CHECK(hasCode(checkLocation("/Volumes/Music", "Song", none).problems, "composer.location.relative"));
        } else {
            auto posix = checkLocation("/Volumes/Music", "Song", none);
            CHECK(posix.ok() && posix.path == "/Volumes/Music/Song");
            CHECK(checkLocation("/srv/music/", "Song", none).path == "/srv/music/Song");
            CHECK(checkLocation("/", "Song", none).ok() && checkLocation("/", "Song", none).path == "/Song");
        }
        CHECK(hasCode(checkLocation("Music/songs", "Song", none).problems, "composer.location.relative"));
        CHECK(hasCode(checkLocation("./Music", "Song", none).problems, "composer.location.relative"));
        CHECK(hasCode(checkLocation("/srv/music/../x", "Song", none).problems, "composer.location.relative"));
        auto unc = checkLocation("\\\\server\\share\\music", "Song", none);
        CHECK(unc.ok() && hasCode(unc.warnings, "composer.location.network_share"));
        for (const char* p : {"C:\\Users\\me\\OneDrive\\Music", "C:\\Users\\me\\OneDrive - Contoso\\Music", "D:\\Dropbox\\x",
                              "C:\\Users\\me\\Google Drive\\x", "C:\\Users\\me\\iCloudDrive\\x", "C:\\Box\\x", "C:\\users\\me\\onedrive\\m"}) {
            auto s = checkLocation(p, "Song", none);
            if (!(s.ok() && hasCode(s.warnings, "composer.location.sync_folder"))) {
                std::fprintf(stderr, "no sync warning for %s\n", p);
                return 1;
            }
        }
        CHECK(checkLocation("C:\\Boxes\\x", "Song", none).warnings.empty());
        const std::string longParent = "C:\\" + std::string(kMaxWorkspacePathBytes - 4, 'p');
        CHECK(hasCode(checkLocation(longParent, "Song", none).problems, "composer.location.too_long"));
        CHECK(checkLocation("C:\\" + std::string(kMaxWorkspacePathBytes - 10, 'p'), "So", none).ok());
        LocationFacts emptyDir{true, false, false};
        CHECK(checkLocation("C:\\Music", "Song", emptyDir).ok());
        LocationFacts occupied{true, true, false};
        CHECK(hasCode(checkLocation("C:\\Music", "Song", occupied).problems, "composer.location.occupied"));
        LocationFacts workspace{true, true, true};
        CHECK(hasCode(checkLocation("C:\\Music", "Song", workspace).problems, "composer.location.workspace_exists"));
    }
    // ---- providers ----
    ai::ProviderProfileRegistry reg;
    CHECK(reg.add(claudeLike()).ok());
    CHECK(reg.add(qwenLike()).ok());
    {
        auto opts = providerOptions(reg);
        CHECK(opts.size() == reg.all().size());
        CHECK(opts.front().id == ai::offlineProviderProfile().id && opts.front().isDefault && !opts.front().remote);
        int defaults = 0;
        for (const auto& o : opts) defaults += o.isDefault ? 1 : 0;
        CHECK(defaults == 1);
        bool sawClaude = false, sawQwen = false;
        for (const auto& o : opts) {
            if (o.id == claudeLike().id) sawClaude = o.remote && o.model == "claude-test-model" && o.kind == "claude";
            if (o.id == qwenLike().id) sawQwen = o.model == "qwen-test-27b" && o.kind == "local-compatible";
        }
        CHECK(sawClaude && sawQwen);
        auto r = resolveProvider(ai::referenceTo(qwenLike()), reg);
        CHECK(r.ok() && r.value().id == qwenLike().id);
        ai::ProviderProfileRegistry onlyOffline;
        auto miss = resolveProvider(ai::referenceTo(qwenLike()), onlyOffline);
        CHECK(!miss.ok() && miss.error().code == "composer.provider.missing");
        CHECK(miss.error().message == ai::describeMissingProfile(ai::referenceTo(qwenLike())));
        const std::string pc = providerChoiceText(ai::referenceTo(claudeLike()));
        CHECK(pc.find(kProviderChoiceSchema) != std::string::npos);
        CHECK(pc.find("sk-") == std::string::npos);
        auto pcb = parseProviderChoice(pc);
        CHECK(pcb.ok() && pcb.value().id == claudeLike().id && pcb.value().model == "claude-test-model");
        CHECK(parseProviderChoice("{\"schema\":\"x\"}").error().code == "composer.provider.schema");
        CHECK(!parseProviderChoice("{").ok());
    }
    // ---- steps ----
    {
        QuickStartFlow f;
        LocationFacts none;
        QuickStartDraft d = sample();
        CHECK(f.step() == QuickStartStep::Brief);
        CHECK(!f.canCreate());
        QuickStartDraft empty = d;
        empty.brief = SongBrief{};
        CHECK(f.next(empty, reg, none).error().code == "composer.brief.empty");
        QuickStartDraft bad = d;
        bad.brief.tempo = 5;
        CHECK(f.next(bad, reg, none).error().code == "composer.brief.tempo");
        QuickStartDraft badTitle = d;
        badTitle.title = "a\x01";
        CHECK(f.next(badTitle, reg, none).error().code == "composer.quickstart.title");
        // MG-4498: a title or a brief that looks like an access key (made up) goes no further, and no message repeats it
        QuickStartDraft keyTitle = d;
        keyTitle.title = "Song sk-ant-fake0123456789";
        CHECK(quickStartHoldsKey(keyTitle) && !quickStartHoldsKey(d));
        const auto refused = f.next(keyTitle, reg, none);
        CHECK(refused.error().code == "composer.quickstart.title_key");
        CHECK(refused.error().message.find("sk-ant") == std::string::npos);
        QuickStartDraft keyWords = d;
        keyWords.brief.lyrics = "sing sk-ant-fake0123456789 now";
        CHECK(quickStartHoldsKey(keyWords));
        CHECK(f.next(keyWords, reg, none).error().code == "composer.brief.lyrics");
        keyWords.brief.lyrics = "sing sk-ant--fake0123456789 now";  // the lyric's own message would repeat this word
        const auto empties = f.next(keyWords, reg, none);
        CHECK(empties.error().code == "composer.brief.lyrics" && empties.error().message.find("sk-ant") == std::string::npos);
        QuickStartDraft keyGenre = d;
        keyGenre.brief.genre = "sk-ant-fake0123456789";
        CHECK(quickStartHoldsKey(keyGenre));
        CHECK(f.next(keyGenre, reg, none).error().message.find("sk-ant") == std::string::npos);
        QuickStartDraft honest = d;
        honest.title = "sk-1234567";  // 7 characters after "sk-": no key
        honest.brief.prompt = "a task-oriented piece";
        CHECK(!quickStartHoldsKey(honest));
        CHECK(unreadableDraftHoldsKey("{\"title\": \"a\\nsk-ant-fake0123456789"));
        CHECK(!unreadableDraftHoldsKey("{not a draft") && !unreadableDraftHoldsKey(""));
        // Ruling 371, on made-up text: "sk-ant-" anywhere, or another "sk-" at a word start with 16 characters and a digit.
        for (const char* key : {"a slow songsk-ant-fake0123456789", "MY_KEY_SK-Ant-abcdefgh", "sk-ant-12345678", "x sk-abcdefghijklmno1", "(SK-0123456789abcdef)"})
            CHECK(looksLikeKey(key));
        for (const char* words : {"a ballad for SK-Bratislava", "a task-anthology piece", "sk-ant-1234567", "sk-abcdefghijklmn1", "sk-abcdefghijklmnopqrst",
                                  "tasksk-0123456789abcdef", "sk-", "sk-ant-", ""})
            CHECK(!looksLikeKey(words) && mg::withoutKeys(words) == words);
        CHECK(mg::withoutKeys("a slow songsk-ant-fake0123456789, warm\nsk-0123456789abcdef end") == "a slow song[secret], warm\n[secret] end");
        // An invisible character inside a key doesn't hide it; one beside it stays. Long made-up runs are read once.
        for (const char* mark : {"\xC2\xAD", "\xE2\x80\x8B", "\xE2\x80\x8C", "\xE2\x80\x8D", "\xE2\x81\xA0", "\xEF\xBB\xBF"}) {
            const std::string m = mark;
            CHECK(mg::withoutKeys("a sk-ant-api03" + m + "-fake0123456789" + m + " b") == "a [secret]" + m + " b");
            CHECK(mg::withoutKeys("a s" + m + "k-01234567" + m + m + "89abcdef b") == "a [secret] b");
            CHECK(!looksLikeKey("sk-ant-1234567" + m) && !looksLikeKey("a slow" + m + " song"));
        }
        std::string run;
        for (int i = 0; i < 300000; ++i) run += "sk-";
        CHECK(!looksLikeKey(run));
        CHECK(!looksLikeKey("sk-ant-fake\n0123456789"));  // known limit: a line break ends a key
        CHECK(mg::planTextWithoutKeys("\"one\\nsk-0123456789abcdef\"") == "\"one\\n[secret]\"" && mg::planTextHoldsKey("\\sk-0123456789abcdef"));
        CHECK(!mg::planTextHoldsKey("MGL 1\nCOMPOSITION \"SK-Bratislava\\n\""));
        QuickStartDraft all = d;
        all.title = "Kept sk-ant-fake0123456789";
        all.parent = "/songs/sk-ant-fake0123456789";
        all.brief.prompt = "one\nsk-ant-fake0123456789 two";
        all.brief.genre = "sk-ant-fake0123456789";
        all.brief.mood = "calm sk-ant-fake0123456789";
        all.brief.instruments = {"piano", "sk-ant-fake0123456789"};
        all.brief.constraints = {"no drums sk-ant-fake0123456789"};
        all.brief.lyrics = "sing sk-ant-fake0123456789 now";
        const QuickStartDraft cleaned = withoutKeys(all);
        CHECK(!quickStartHoldsKey(cleaned) && parseQuickStart(quickStartToText(cleaned)).ok());
        CHECK(cleaned.parent == "/songs/[secret]" && quickStartKeyIssue(d).empty());
        QuickStartDraft place = d;
        place.parent = all.parent;
        CHECK(quickStartHoldsKey(place) && quickStartKeyIssue(place) == mg::keyIssueText("location"));
        CHECK(cleaned.title == "Kept [secret]" && cleaned.brief.prompt == "one\n[secret] two" && !cleaned.brief.genre);
        CHECK(*cleaned.brief.mood == "calm [secret]" && *cleaned.brief.lyrics == "sing [secret] now");
        CHECK(cleaned.brief.instruments == (std::vector<std::string>{"piano", "[secret]"}) && cleaned.brief.constraints.front() == "no drums [secret]");
        CHECK(withoutKeys(d) == d);
        const std::string torn = quickStartToText(all).substr(0, quickStartToText(all).size() - 1);
        CHECK(!parseQuickStart(torn).ok() && unreadableDraftHoldsKey(torn));
        const std::string mended = unreadableDraftWithoutKeys(torn);
        CHECK(mended.find("sk-ant") == std::string::npos && mended.find("one\\n[secret] two") != std::string::npos && !unreadableDraftHoldsKey(mended));
        CHECK(unreadableDraftWithoutKeys("{\"a\\u000bsk-0123456789abcdef") == "{\"a\\u000b[secret]" && unreadableDraftWithoutKeys("\\u00") == "\\u00");
        CHECK(unreadableDraftWithoutKeys("{\"a\\nsk-0123456789abcdef") == "{\"a\\n[secret]" && unreadableDraftWithoutKeys("{not a draft") == "{not a draft");
        CHECK(f.step() == QuickStartStep::Brief);
        CHECK(f.next(d, reg, none).ok());
        CHECK(f.step() == QuickStartStep::Provider);
        QuickStartDraft missing = d;
        missing.provider = ai::referenceTo(qwenLike());
        ai::ProviderProfileRegistry onlyOffline;
        CHECK(f.next(missing, onlyOffline, none).error().code == "composer.provider.missing");
        CHECK(f.next(d, reg, none).ok());
        CHECK(f.step() == QuickStartStep::Location);
        QuickStartDraft rel = d;
        rel.parent = "relative";
        CHECK(f.next(rel, reg, none).error().code == "composer.location.relative");
        LocationFacts occupied{true, true, false};
        CHECK(f.next(d, reg, occupied).error().code == "composer.location.occupied");
        CHECK(f.next(d, reg, none).ok());
        CHECK(f.step() == QuickStartStep::Review && f.canCreate());
        CHECK(f.next(d, reg, none).error().code == "composer.quickstart.state");
        f.back();
        CHECK(f.step() == QuickStartStep::Location && !f.canCreate());
        f.back();
        f.back();
        f.back();
        CHECK(f.step() == QuickStartStep::Brief);
        f.cancel();
        CHECK(f.state() == QuickStartState::Cancelled && !f.canCreate());
        CHECK(f.next(d, reg, none).error().code == "composer.quickstart.state");
        CHECK(quickStartStepName(QuickStartStep::Review) == "review");
    }
    // ---- new song drafts: one checkpoint, before any generation ----
    {
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "Morning song");
        CHECK(svc.ok());
        ws::WorkspaceService& s = svc.value();
        QuickStartDraft d = sample();
        d.provider = ai::referenceTo(claudeLike());
        int generations = 0;
        auto before = s.latestCheckpoint("main");
        CHECK(before.ok() && !before.value().has_value());
        auto rec = storeNewSongDrafts(s, "main", d);
        CHECK(rec.ok());
        auto latest = s.latestCheckpoint("main");
        CHECK(latest.ok() && latest.value().has_value() && latest.value()->record.id == rec.value().id);
        auto bundle = ws::latestDrafts(s, "main");
        CHECK(bundle.ok());
        CHECK(bundle.value().get(kBriefDraftKey) == canonicalBriefText(d.brief));
        CHECK(bundle.value().get(kProviderDraftKey) == providerChoiceText(d.provider));
        // generation would start only now, from a ticket over the stored brief
        auto ticket = saveForDispatch(s, "main", d.brief);
        CHECK(ticket.ok());
        ++generations;
        CHECK(generations == 1);
        // a failing store: error, nothing to generate from
        auto failing = [](const std::vector<std::pair<std::string, std::string>>&) -> Result<ws::CheckpointRecord> {
            return Result<ws::CheckpointRecord>::fail("ws.store.io", "permission denied");
        };
        auto bad = storeNewSongDrafts(d, failing);
        CHECK(!bad.ok() && bad.error().code == "composer.quickstart.save");
        // the generic saver receives both keys at once
        std::size_t pairs = 0;
        auto counting = [&](const std::vector<std::pair<std::string, std::string>>& kv) -> Result<ws::CheckpointRecord> {
            pairs = kv.size();
            return rec.value();
        };
        CHECK(storeNewSongDrafts(d, counting).ok() && pairs == 2);
        QuickStartDraft invalid = d;
        invalid.brief.tempo = 1000;
        CHECK(storeNewSongDrafts(invalid, counting).error().code == "composer.brief.tempo");
        store.setReadOnly(true);
        CHECK(storeNewSongDrafts(s, "main", d).error().code == "composer.quickstart.save");
        store.setReadOnly(false);
    }
    std::printf("composer_quickstart_check: OK\n");
    return 0;
}
