// MG-723 (R6-158) core.r6_critique_splitter: the frozen MG-701 critique validation set (R6-211), read only through its
// manifest (hashes checked; a planted mismatch is refused naming the file). Every statement splits into exactly one
// statement whose parts equal the recorded stated parts (number and precision, registry metric or the invented phrase,
// section via the song's section spans, direction, not checkable for taste and advice); each song's statements joined
// into one paragraph split back into the same count and order; two runs are byte-identical; the embedded alias table
// equals the template list. Qt-free, offline. Usage: r6_critique_splitter_check <repo root>
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "critique_set.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/orchestration/critique_check.h"

namespace {

int failures = 0;
int shown = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        if (++shown <= 40) std::printf("FAIL %s\n", what.c_str());
    }
}

std::string lowerCopy(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_critique_splitter_check, int argc, char** argv) {
    namespace fs = std::filesystem;
    using namespace mg::critique_test;
    using mg::orch::splitCritique;
    if (argc < 2) {
        std::printf("usage: r6_critique_splitter_check <repo root>\n");
        return 2;
    }
    const fs::path root = argv[1];
    const auto files = readSetFiles(root);

    // A planted change to a listed file is refused and the refusal names the file.
    {
        auto planted = files;
        const std::string target = "tests/r6/critique/validation_set/facts.json";
        if (planted.count(target)) planted[target] += " ";
        CritiqueSet ignored;
        const std::string why = loadCritiqueSet(planted, ignored);
        check(why.find(target) != std::string::npos, "planted manifest mismatch not refused with the file named: " + why);
        auto missing = files;
        missing.erase("tests/r6/critique/validation_set/statements.jsonl");
        CritiqueSet ignored2;
        const std::string why2 = loadCritiqueSet(missing, ignored2);
        check(why2.find("statements.jsonl") != std::string::npos, "missing set file not refused with the file named: " + why2);
    }

    CritiqueSet set;
    const std::string refusal = loadCritiqueSet(files, set);
    if (!refusal.empty()) {
        std::printf("FAIL validation set refused: %s\n", refusal.c_str());
        std::printf("r6_critique_splitter_check: 1 failure(s)\n");
        return 1;
    }
    const auto songs = songsById(set.facts);

    // The embedded alias table equals the template list's, and every alias names a registry id.
    {
        std::map<std::string, std::string> embedded(mg::orch::critiqueMetricAliases().begin(),
                                                    mg::orch::critiqueMetricAliases().end());
        std::map<std::string, std::string> frozen;
        for (const auto& [id, alias] : set.templates["aliases"].asObject()) frozen[id] = alias.asString();
        check(embedded == frozen, "embedded alias table differs from scripts/experiments/critique_templates.json");
        check(embedded.size() == mg::orch::critiqueMetricAliases().size(), "alias table names an id twice");
        for (const auto& [id, alias] : embedded)
            check(mg::analysis::findMetricSpec(id) != nullptr, "alias of an unknown registry id: " + id);
    }

    // Every statement: exactly one statement with the recorded parts.
    std::map<std::string, int> byClass, okByClass;
    for (const auto& item : set.statements) {
        const std::string id = item["id"].asString();
        const std::string cls = item["class"].asString();
        const std::string text = item["text"].asString();
        const auto songIt = songs.find(item["song"].asString());
        if (songIt == songs.end()) {
            check(false, id + ": song not in facts.json");
            continue;
        }
        mg::orch::CritiqueSplitOptions opt;
        opt.extraSectionNames = sectionNames(songIt->second);
        const auto parts = splitCritique(text, opt);
        ++byClass[cls];
        const int before = failures;
        check(parts.size() == 1, id + ": split into " + std::to_string(parts.size()) + " statements: " + text);
        if (parts.size() != 1) continue;
        const auto& st = parts[0];
        // number and precision
        const mg::Json& stated = item["stated"];
        if (stated.isNull()) {
            check(!st.number.has_value(), id + ": number found where none is stated: " + text);
        } else {
            check(st.number && std::fabs(*st.number - stated["number"].asDouble()) < 1e-9,
                  id + ": number " + (st.number ? std::to_string(*st.number) : "none") + " != " +
                      std::to_string(stated["number"].asDouble()) + ": " + text);
            check(st.precision && std::fabs(*st.precision - stated["precision"].asDouble()) < 1e-12,
                  id + ": precision differs: " + text);
            check(st.numberText == stated["text"].asString(), id + ": number text '" + st.numberText + "': " + text);
        }
        // metric
        const std::string statedMetric = item["stated_metric"].asString();
        if (cls == "invented_metric") {
            check(st.metric.empty(), id + ": invented name recognised as " + st.metric + ": " + text);
            check(st.metricPhrase == lowerCopy(statedMetric),
                  id + ": unrecognised phrase '" + st.metricPhrase + "' != '" + statedMetric + "': " + text);
        } else if (statedMetric.empty()) {
            check(st.metric.empty(), id + ": metric " + st.metric + " where none is stated: " + text);
        } else {
            check(st.metric == statedMetric, id + ": metric '" + st.metric + "' != " + statedMetric + ": " + text);
        }
        // section (bar spans resolved through the song's section spans)
        std::string section = st.locator.section;
        if (section.empty() && st.locator.bars)
            section = sectionContaining(songIt->second, st.locator.bars->first, st.locator.bars->second);
        // The record names its source section even when the text states no locator (invented-metric numbers); the
        // "locator" form tag says whether the text states one.
        bool locatorForm = false;
        for (const auto& f : item["forms"].asArray()) locatorForm = locatorForm || f.asString() == "locator";
        const std::string expectSection = locatorForm ? item["stated_section"].asString() : std::string();
        check(section == expectSection, id + ": section '" + section + "' != '" + expectSection + "': " + text);
        // direction
        check(st.direction == item["stated_direction"].asString(),
              id + ": direction '" + st.direction + "' != '" + item["stated_direction"].asString() + "': " + text);
        // checkable
        const bool expectCheckable = cls != "taste_advice";
        check(st.checkable == expectCheckable, id + ": checkable " + std::string(st.checkable ? "true" : "false") +
                                                   " (" + st.reason + "): " + text);
        check(st.text == text && st.begin == 0 && st.end == text.size(), id + ": text or span differs");
        if (failures == before) ++okByClass[cls];
    }

    // Per-song paragraphs: the statements of a song joined by one space split back into the same count and order.
    std::map<std::string, std::vector<std::string>> perSong;
    for (const auto& item : set.statements) perSong[item["song"].asString()].push_back(item["text"].asString());
    std::string all;
    for (const auto& [song, texts] : perSong) {
        std::string para;
        for (const auto& t : texts) para += (para.empty() ? "" : " ") + t;
        all += para + "\n";
        mg::orch::CritiqueSplitOptions opt;
        opt.extraSectionNames = sectionNames(songs.at(song));
        const auto parts = splitCritique(para, opt);
        check(parts.size() == texts.size(), song + ": paragraph of " + std::to_string(texts.size()) + " statements split into " +
                                                std::to_string(parts.size()));
        for (std::size_t i = 0; i < parts.size() && i < texts.size(); ++i)
            check(parts[i].text == texts[i] && para.substr(parts[i].begin, parts[i].end - parts[i].begin) == texts[i],
                  song + ": paragraph statement " + std::to_string(i) + " differs");
    }

    // Byte identity of two runs over every paragraph.
    const std::string a = mg::orch::critiqueStatementsJson(splitCritique(all));
    const std::string b = mg::orch::critiqueStatementsJson(splitCritique(all));
    check(a == b && !a.empty(), "two runs differ");

    // Clause cutting keeps a joined claim pair apart, and a claim-free "and" together.
    {
        const auto two = splitCritique("In main-01, melody.range_usage is 0.21 and syncopation sits at 40%.");
        check(two.size() == 2 && two.size() == 2 && two[0].metric == "melody.range_usage" &&
                  two.back().metric == "rhythm.syncopation",
              "clause pair with two claims not split");
        const auto comma = splitCritique("Syncopation is 0.40, melody.range_usage is 0.21.");
        check(comma.size() == 2 && comma[0].metric == "rhythm.syncopation" && comma[1].metric == "melody.range_usage" &&
                  comma[1].number && *comma[1].number == 0.21,
              "comma between two complete claims not split");
        const auto hedged = splitCritique("Syncopation sits at if I read it right, 39% for main-01.");
        check(hedged.size() == 1, "comma after a metric without its own claim split");
        const auto one = splitCritique("The drums and the bass in the outro of main-02 feel heavy.");
        check(one.size() == 1 && !one[0].checkable && one[0].reason == "taste", "claim-free 'and' split or not taste");
        const auto lang = splitCritique("\xc3\xa9\xc3\xa9\xc3\xa9\xc3\xa9 \xc3\xa9\xc3\xa9 ab.");
        check(lang.size() == 1 && !lang[0].checkable && lang[0].reason == "language", "language rule not applied");
        const auto facts = splitCritique("Melody stepwise ratio is low (F4, F3).");
        check(facts.size() == 1 && facts[0].factIds == std::vector<std::string>{"F3", "F4"}, "fact ids not read");
    }

    std::printf("statements %zu:", set.statements.size());
    for (const auto& [cls, n] : byClass) std::printf(" %s %d/%d", cls.c_str(), okByClass[cls], n);
    std::printf("\nset %s\n", set.setSha256.c_str());
    if (failures) {
        std::printf("r6_critique_splitter_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_critique_splitter_check: OK\n");
    return 0;
}
