// MG-4263 (SC-009): no order of events loses or overwrites work. For made-up songs, a random order of limited merges, undos, edits on
// both sides, merges of main into the draft and at the end a merge of the whole draft is played, with fixed seeds. The test keeps its
// own account of who changed which note and what each side has seen of the other. By that account every note and track is, in every
// merge, one of these: nothing new (the target stays), new on one side (it is taken), or changed on both sides (it is asked). What a
// limited merge does not cover is named as left behind. After the last merge nothing is offered again. In a second set of songs some
// limited merges are written as an older program wrote them: two parents and no record (FR-007).
//
// A note is known by its start, a track by its program: both never change here, while the numbers of the two songs drift apart. A value
// is pitch and velocity (or the name of a track). Not in here: removed tracks, locks, chords and sections (merge_rest_check).
// [planted: each fault of merge_rest_check that reads the records wrongly also fails here]
#include "mg_test_main.h"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <map>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/merge_numbers.h"
#include "midigenesis/workspace/selective_merge.h"

namespace {
using namespace mg::ws;

constexpr int kAbsent = -1;
constexpr mg::Tick kStep = 480, kBar = 1920;

// An item of the songs: a note by its start (>= 0), or a track by its program (-1 - program).
using Item = mg::Tick;
Item trackItem(int program) { return -1 - static_cast<Item>(program); }
bool isTrack(Item item) { return item < 0; }

int valueOf(const mg::Note& n) { return n.velocity * 128 + n.pitch; }
void setValue(mg::Note& n, int value) {
    n.pitch = value % 128;
    n.velocity = value / 128;
}
int valueOf(const mg::Track& t) { return std::stoi(t.name.substr(1)); }

struct Found {
    int value = kAbsent;
    int program = 0;       // of the track, or of the note's track
    mg::StableId id = 0;
};
// Every item of a song; empty when a note or track is there twice.
std::optional<std::map<Item, Found>> itemsOf(const mg::Composition& song) {
    std::map<Item, Found> out;
    for (const mg::Track& t : song.tracks) {
        if (!out.emplace(trackItem(t.program), Found{valueOf(t), t.program, t.id}).second) return std::nullopt;
        for (const mg::Note& n : t.notes)
            if (!out.emplace(n.start, Found{valueOf(n), t.program, n.id}).second) return std::nullopt;
    }
    return out;
}

// What one side knows of one item.
struct Account {
    int value = kAbsent;
    int change = 0;               // the change that gave it this value; 0: as at the start
    std::set<int> seen{0};        // every change of this item that this side has had before it
    int settledValue = kAbsent;   // its value after the last merge that covered the item, and the change that gave it
    int settledChange = 0;
    int otherValue = kAbsent;     // the value of the other side at that merge
};
struct Expected {
    bool quiet = false, take = false, ask = false;
    bool only(bool Expected::*what) const { return (quiet ? 1 : 0) + (take ? 1 : 0) + (ask ? 1 : 0) == 1 && this->*what; }
};
// A value that was there before can't be told from "not changed since", so then the answer of either reading is right.
Expected expected(const Account& target, const Account& source) {
    Expected e;
    if (target.value == source.value || target.seen.count(source.change)) {
        e.quiet = true;
        return e;
    }
    if (source.seen.count(target.change)) {
        e.take = true;
        return e;
    }
    e.ask = true;
    e.take = target.value == source.settledValue || target.value == target.otherValue;
    e.quiet = source.value == target.settledValue || source.value == source.otherValue;
    return e;
}

enum Side { Main = 0, Draft = 1 };
const char* branchName(Side s) { return s == Main ? "main" : "idea"; }

struct Step {  // for undo
    enum Kind { Edit, NewTrack, Limited, Complete } kind = Edit;
    std::map<Item, Account> before;     // of the items the step touched
    std::map<Item, int> valuesBefore;
};

class Play {
public:
    Play(std::uint32_t seed, bool withOlder) : random_(seed), withOlder_(withOlder) {}
    std::string failure;
    std::string log;

    bool run() {
        if (!start()) return fail("the start");
        const int steps = 5 + pick(12);
        for (int k = 0; k < steps; ++k) {
            const int what = pick(100);
            const Side side = pick(2) ? Main : Draft;
            const bool ok = what < 42 ? edit(side) : what < 47 ? addTrack(side) : what < 74 ? merge(Main, true)
                            : what < 86 ? undo(pick(3) ? Main : Draft) : merge(Draft, what >= 95);
            if (!ok) return false;
        }
        return merge(Main, false) && nothingLeft();
    }

private:
    int pick(int n) { return static_cast<int>(random_() % static_cast<std::uint32_t>(n)); }  // the same on every platform
    bool fail(const std::string& what) {
        failure = what;
        return false;
    }
    void note(const std::string& line) { log += "  " + line + "\n"; }
    static std::string nameOf(Item item) {
        return isTrack(item) ? "track with program " + std::to_string(-1 - item) : "note at " + std::to_string(item);
    }
    DocumentBridge bridge(Side s) { return DocumentBridge::attach(*service_, branchName(s)).take(); }
    int freshValue() { return ++lastValue_; }

    bool start() {
        auto made = WorkspaceService::create(store_, "property");
        if (!made.ok()) return false;
        service_.emplace(std::move(made).take());
        mg::Composition song;
        for (int t = 0; t < 3; ++t) {
            mg::Track track;
            track.id = song.allocateId();
            track.program = t;
            track.channel = t;
            track.name = "v" + std::to_string(freshValue());
            for (int k = 0; k < 4; ++k) {
                mg::Note n;
                n.id = song.allocateId();
                n.start = (4 * k + t) * kStep;
                n.duration = 200;
                setValue(n, freshValue());
                track.notes.push_back(n);
            }
            song.tracks.push_back(track);
        }
        nextStart_ = 16 * kStep;
        nextProgram_ = 3;
        auto main = DocumentBridge::attach(*service_).take();
        if (!main.edit(song, "seed").ok() || !service_->createBranch("idea", BranchKind::Alternative, "main", Actor::user()).ok()) return false;
        const auto items = itemsOf(song);
        if (!items) return false;
        for (const auto& [item, found] : *items) {
            Account a;
            a.value = a.settledValue = a.otherValue = found.value;
            accounts_[Main][item] = accounts_[Draft][item] = a;
            programOf_[item] = found.program;
            first_[item] = found.value;
        }
        return true;
    }

    // The song of a branch, checked against the account.
    std::optional<mg::Composition> songOf(Side s) {
        const mg::Composition song = bridge(s).score();
        const auto items = itemsOf(song);
        if (!items) {
            fail(std::string("a note or track is twice in ") + branchName(s));
            return std::nullopt;
        }
        for (const auto& [item, a] : accounts_[s]) {
            const auto found = items->find(item);
            if ((found == items->end() ? kAbsent : found->second.value) != a.value) {
                fail(nameOf(item) + " in " + branchName(s) + " is not what it should be");
                return std::nullopt;
            }
        }
        for (const auto& [item, found] : *items)
            if (!accounts_[s].count(item)) {
                fail(nameOf(item) + " in " + branchName(s) + " came from nowhere");
                return std::nullopt;
            }
        return song;
    }

    void change(Side s, Item item, int value) {
        Account& a = accounts_[s].at(item);
        if (value == a.settledValue) {
            a.change = a.settledChange;
        } else {
            a.change = ++lastChange_;
            a.seen.insert(a.change);
        }
        a.value = value;
    }
    bool commitEdit(Side s, mg::Composition song, const std::string& what) {
        // Now and then the song goes through a project file, which leaves the records of the merges out.
        if (pick(6) == 0) song.metadata.erase(kMergeDecidedKey);
        if (!bridge(s).edit(song, what).ok()) return fail("the edit was refused: " + what);
        note(std::string(branchName(s)) + ": " + what);
        return true;
    }
    void newItem(Item item, int program) {
        programOf_[item] = program;
        first_[item] = kAbsent;
        for (Side s : {Main, Draft}) accounts_[s].emplace(item, Account{});
    }

    bool edit(Side s) {
        auto song = songOf(s);
        if (!song) return false;
        Step step;
        const auto touch = [&](Item item) {
            step.before[item] = accounts_[s].at(item);
            step.valuesBefore[item] = accounts_[s].at(item).value;
        };
        const int what = pick(10);
        if (what < 2) {  // a new note
            mg::Track& track = song->tracks[static_cast<std::size_t>(pick(static_cast<int>(song->tracks.size())))];
            mg::Note n;
            n.id = song->allocateId();
            n.start = nextStart_;
            n.duration = 200;
            nextStart_ += kStep;
            setValue(n, freshValue());
            const Item item = n.start;
            const int program = track.program, value = valueOf(n);
            track.notes.push_back(n);
            newItem(item, program);
            touch(item);
            change(s, item, value);
            steps_[s].push_back(step);
            return commitEdit(s, *song, "new " + nameOf(item));
        }
        std::vector<Item> there;
        for (const auto& [item, a] : accounts_[s])
            if (a.value != kAbsent) there.push_back(item);
        const Item item = there[static_cast<std::size_t>(pick(static_cast<int>(there.size())))];
        const Account now = accounts_[s].at(item);
        int value = freshValue();
        if (what < 5) {  // back to an earlier value, for a note that was not there before: removed
            for (const int old : {first_.at(item), now.settledValue})
                if (old != now.value) value = old;
        } else if (what == 5) {
            value = kAbsent;
        }
        if (value == kAbsent && isTrack(item)) return true;  // no track is removed here
        touch(item);
        for (mg::Track& t : song->tracks) {
            if (isTrack(item) && trackItem(t.program) == item) t.name = "v" + std::to_string(value);
            if (isTrack(item)) continue;
            if (value == kAbsent) std::erase_if(t.notes, [&](const mg::Note& n) { return n.start == item; });
            for (mg::Note& n : t.notes)
                if (n.start == item) setValue(n, value);
        }
        change(s, item, value);
        steps_[s].push_back(step);
        return commitEdit(s, *song, nameOf(item) + " " + std::to_string(now.value) + " -> " + std::to_string(value));
    }

    bool addTrack(Side s) {
        if (nextProgram_ >= 9) return true;  // one channel for each track, without the drum channel
        auto song = songOf(s);
        if (!song) return false;
        Step step;
        step.kind = Step::NewTrack;
        mg::Track track;
        track.id = song->allocateId();
        track.program = track.channel = nextProgram_++;
        track.name = "v" + std::to_string(freshValue());
        std::vector<std::pair<Item, int>> fresh{{trackItem(track.program), valueOf(track)}};
        for (int k = 0; k < 2; ++k) {
            mg::Note n;
            n.id = song->allocateId();
            n.start = nextStart_;
            n.duration = 200;
            nextStart_ += kStep;
            setValue(n, freshValue());
            fresh.emplace_back(n.start, valueOf(n));
            track.notes.push_back(n);
        }
        song->tracks.push_back(track);
        for (const auto& [item, value] : fresh) {
            newItem(item, track.program);
            step.before[item] = accounts_[s].at(item);
            step.valuesBefore[item] = kAbsent;
            change(s, item, value);
        }
        steps_[s].push_back(step);
        return commitEdit(s, *song, "new " + nameOf(fresh[0].first) + " with two notes");
    }

    bool undo(Side s) {
        if (steps_[s].empty()) return true;
        const Step::Kind kind = steps_[s].back().kind;
        if (kind == Step::Complete || kind == Step::NewTrack) return true;  // MG-4371; a whole track that goes is one question (MG-3557)
        const Step step = steps_[s].back();
        steps_[s].pop_back();
        auto person = bridge(s);
        if (!person.undo().ok()) return fail(std::string("undo was refused on ") + branchName(s));
        if (step.kind == Step::Limited) {
            for (const auto& [item, before] : step.before) accounts_[s].at(item) = before;  // as if that merge had not been
        } else {
            for (const auto& [item, value] : step.valuesBefore)
                if (accounts_[s].at(item).value != value) change(s, item, value);
        }
        note(std::string(branchName(s)) + ": undo of " + (step.kind == Step::Limited ? "the limited merge" : "the edit"));
        return songOf(s).has_value();
    }

    // How the prepared merge decided an item: its name there, and whether it is taken or asked.
    struct Decision {
        std::string key;
        bool taken = false, asked = false;
    };
    static bool isIn(const std::vector<std::string>& list, const std::string& key) { return std::find(list.begin(), list.end(), key) != list.end(); }
    std::optional<std::map<Item, Decision>> decisions(const StagedMerge& staged) {
        std::map<Item, Decision> out;
        for (const mg::Composition* song : {&staged.base.score, &staged.current.score, &staged.incoming.score}) {
            const auto items = itemsOf(*song);
            if (!items) {
                fail("a note or track is twice in a version of the prepared merge");
                return std::nullopt;
            }
            for (const auto& [item, found] : *items) {
                const std::string key = (isTrack(item) ? "track:" : "note:") + std::to_string(found.id);
                Decision d{key, isIn(staged.applied, key), false};
                d.asked = std::any_of(staged.conflicts.begin(), staged.conflicts.end(), [&](const MergeConflict& c) {
                    return std::string(mergeItemKindName(c.kind)) + ":" + c.identity == key;
                });
                const auto [known, added] = out.emplace(item, d);
                if (!added && known->second.key != key) {
                    fail(nameOf(item) + " has two numbers in one merge");
                    return std::nullopt;
                }
            }
        }
        return out;
    }

    bool merge(Side target, bool limited) {
        const Side source = target == Main ? Draft : Main;
        const auto here = songOf(target), there = songOf(source);
        if (!here || !there) return false;
        MergeScope scope;
        std::set<int> programs;
        if (limited) {
            const int how = pick(4);  // tracks, tracks, bars, both
            if (how != 2)
                for (const mg::Track& t : there->tracks)
                    if (pick(2)) {
                        scope.tracks.push_back(t.id);
                        programs.insert(t.program);
                    }
            if (how >= 2 || scope.tracks.empty()) {
                scope.begin = pick(4) * kBar;
                scope.end = *scope.begin + (1 + pick(3)) * kBar;
            }
        }
        const auto covers = [&](Item item) {
            if (!scope.tracks.empty() && !programs.count(programOf_.at(item))) return false;
            return isTrack(item) || !scope.begin || (item >= *scope.begin && item < *scope.end);
        };
        auto staged = stageMerge(*service_, branchName(target), branchName(source), scope);
        if (!staged.ok()) {
            if (staged.error().code != "ws.merge.nothing") return fail("the merge was refused: " + staged.error().code + " " + staged.error().message);
            for (const auto& [item, a] : accounts_[target])
                if (!expected(a, accounts_[source].at(item)).quiet) return fail(nameOf(item) + " is lost: \"nothing to merge\"");
            return true;
        }
        const auto how = decisions(staged.value());
        if (!how) return false;
        const std::string what = std::string(limited ? "part of " : "all of ") + branchName(source) + " into " + branchName(target);
        for (const auto& [item, a] : accounts_[target]) {
            const Expected e = expected(a, accounts_[source].at(item));
            const auto found = how->find(item);
            const Decision d = found == how->end() ? Decision{} : found->second;
            if (covers(item)) {
                if (d.taken && d.asked) return fail(what + ": " + nameOf(item) + " is taken and asked");
                if (d.taken ? !e.take : d.asked ? !e.ask : !e.quiet)
                    return fail(what + ": " + nameOf(item) + (d.taken ? " is taken" : d.asked ? " is asked" : " is passed over") + ", but should be " +
                                (e.quiet ? "[left as it is]" : "") + (e.take ? "[taken]" : "") + (e.ask ? "[asked]" : ""));
            } else {
                const bool named = isIn(staged->rest, d.key) && std::any_of(staged->leftOut.begin(), staged->leftOut.end(), [&](const MergeLeftOut& l) { return l.part == d.key; });
                if (d.taken || d.asked) return fail(what + ": " + nameOf(item) + " is outside of what was chosen");
                if (!named && !e.quiet) return fail(what + ": " + nameOf(item) + " stays behind without a word");
                if (named && e.only(&Expected::quiet)) return fail(what + ": " + nameOf(item) + " is named as left behind, but is not new");
            }
        }
        if (staged->applied.empty() && staged->conflicts.empty()) return true;  // nothing to write
        const bool complete = !staged->partial();
        // An older program's merge, only where no question is open anywhere: its answers are not told apart from what it left out.
        bool byOlder = withOlder_ && limited && target == Main && pick(2) && staged->conflicts.empty() && !complete;
        if (byOlder) {
            const auto whole = stageMerge(*service_, branchName(target), branchName(source), MergeScope{});
            byOlder = whole.ok() && whole->conflicts.empty() && whole->unclear.empty();
        }

        // Answer every question, each way.
        std::vector<ConflictResolution> answers;
        std::map<std::string, int> typed;
        std::set<std::string> based;
        std::string said;
        for (const ConflictRow& row : conflictRows(staged.value())) {
            const auto conflict = std::find_if(staged->conflicts.begin(), staged->conflicts.end(), [&](const MergeConflict& c) {
                return std::string(mergeItemKindName(c.kind)) + ":" + c.identity == row.key;
            });
            ConflictChoice choice = row.options[static_cast<std::size_t>(pick(static_cast<int>(row.options.size())))];
            std::optional<MergeValue> manual;
            if (choice == ConflictChoice::Manual) {
                MergeValue value = conflict->current.present() ? conflict->current : conflict->incoming;
                if (value.note) {
                    typed[row.key] = freshValue();
                    setValue(*value.note, typed[row.key]);
                    manual = value;
                } else {
                    choice = ConflictChoice::KeepCurrent;
                }
            }
            if (choice == ConflictChoice::TakeBase) based.insert(row.key);
            answers.push_back({row.key, choice, manual});
            said += " " + row.key + "=" + std::string(conflictChoiceName(choice));
        }
        if (!answers.empty()) {
            auto resolved = resolveConflicts(staged.value(), answers);
            if (!resolved.ok()) return fail(what + ": the answers were refused: " + resolved.error().code + " " + resolved.error().message);
            staged = std::move(resolved);
        }
        auto person = bridge(target);
        const auto written = byOlder ? person.merge(staged->proposed, staged->currentToken, {staged->incomingRevision}, "older program", staged->target.id, "merge")
                                     : commitMerge(person, staged.value(), "merge", MergeCommitOptions{true});
        if (!written.ok()) return fail(what + ": not written: " + written.error().code + " " + written.error().message);
        note(what + (limited ? scopeText(scope, programs) : std::string()) + (complete ? ", complete" : "") + (byOlder ? ", older program" : "") + said);

        const auto after = itemsOf(person.score());
        if (!after) return fail(what + ": a note or track is twice in the result");
        Step step;
        step.kind = complete || byOlder ? Step::Complete : Step::Limited;  // the undo of either is MG-4371
        for (auto& [item, a] : accounts_[target]) {
            Account& b = accounts_[source].at(item);
            const auto now = after->find(item);
            const int value = now == after->end() ? kAbsent : now->second.value;
            const auto found = how->find(item);
            const Decision d = found == how->end() ? Decision{} : found->second;
            if (!d.asked && value != (d.taken ? b.value : a.value)) return fail(what + ": " + nameOf(item) + " has a value nobody chose");
            if (!complete && !covers(item)) continue;
            if (d.taken || d.asked || (a.value == b.value && a.change != b.change)) step.before[item] = a;
            const int had = a.value;
            if (typed.count(d.key) || based.count(d.key)) {
                if (value != a.value) {
                    a.change = ++lastChange_;
                    a.seen.insert(a.change);
                }
            } else if (value == b.value && a.value != b.value) {
                a.change = b.change;
            } else if (value != a.value) {
                return fail(what + ": the answer about " + nameOf(item) + " was not followed");
            }
            a.seen.insert(b.seen.begin(), b.seen.end());
            a.value = value;
            a.otherValue = b.value;
            b.otherValue = had;
            a.settledValue = a.value;
            a.settledChange = a.change;
            b.settledValue = b.value;
            b.settledChange = b.change;
        }
        steps_[target].push_back(step);
        return songOf(target).has_value();
    }
    static std::string scopeText(const MergeScope& scope, const std::set<int>& programs) {
        std::string out = " (";
        for (const int p : programs) out += "program " + std::to_string(p) + " ";
        if (scope.begin) out += "ticks " + std::to_string(*scope.begin) + "-" + std::to_string(*scope.end);
        return out + ")";
    }

    // After the merge of the whole draft: it is not offered again, whatever the answers were.
    bool nothingLeft() {
        const auto again = stageMerge(*service_, "main", "idea", MergeScope{});
        if (!again.ok()) return again.error().code == "ws.merge.nothing" || fail("the finished merge: " + again.error().code);
        if (again->applied.empty() && again->conflicts.empty() && again->unclear.empty()) return true;
        return fail("the finished merge is offered again: " + std::to_string(again->applied.size()) + " taken, " +
                    std::to_string(again->conflicts.size()) + " asked, " + std::to_string(again->unclear.size()) + " unclear");
    }

    std::mt19937 random_;
    bool withOlder_ = false;
    MemoryWorkspaceStore store_;
    std::optional<WorkspaceService> service_;
    std::map<Item, Account> accounts_[2];
    std::vector<Step> steps_[2];
    std::map<Item, int> programOf_, first_;
    int lastValue_ = 128, lastChange_ = 0, nextProgram_ = 3;  // values from 129: velocity 1 and more
    mg::Tick nextStart_ = 0;
};

}  // namespace

MG_TEST_MAIN(mg4263_merge_property_core_check) {
    constexpr std::uint32_t kSongs = 400;
    const auto begin = std::chrono::steady_clock::now();
    int fails = 0;
    for (const bool withOlder : {false, true})
        for (std::uint32_t seed = 1; seed <= kSongs; ++seed) {
            Play play(seed, withOlder);
            if (play.run()) continue;
            if (++fails <= 3) std::fprintf(stderr, "song %u%s: %s\n%s", seed, withOlder ? " with older merges" : "", play.failure.c_str(), play.log.c_str());
        }
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count();
    std::printf("merge_rest_property_check: 2 x %u songs, %d failed, %lld ms\n", kSongs, fails, static_cast<long long>(ms));
    if (fails) return 1;
    std::printf("merge_rest_property_check: OK\n");
    return 0;
}
