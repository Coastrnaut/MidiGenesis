#pragma once
// Prompt templates (MG-449). Contract: specs/449-mg-449-prompt-templates/contracts/templates.md.
// Original genre and arrangement starting points for the MG-447 brief, in one strict versioned format
// "mg.composer.template/1": id, name, category, description, a visible body with {param} placeholders, typed parameters
// (choice, number, text) and optional structured brief fields. Rendering is a pure substitution of validated visible
// values into the visible body and fields: the preview is exactly the brief description, and nothing else is added
// (no hidden instructions). Every template string and every typed value is scanned for artist/work imitation (MG-249
// detector), hidden characters (controls, zero-width/joiners, bidirectional controls, tag characters, private use) and
// instruction-override phrases addressed to a model; the scan is a content rule for shipped text, not a guarantee
// against prompt injection. Built-in templates are JSON text parsed by the same parser. Part of mg_core: no Qt, no
// network.
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/composer/brief.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::composer {

inline constexpr const char* kTemplateSchema = "mg.composer.template/1";
inline constexpr std::size_t kMaxTemplateIdBytes = 48;
inline constexpr std::size_t kMaxTemplateNameBytes = 64;
inline constexpr std::size_t kMaxTemplateDescriptionBytes = 300;
inline constexpr std::size_t kMaxTemplateBodyBytes = 2000;
inline constexpr std::size_t kMaxTemplateParameters = 8;
inline constexpr std::size_t kMaxParameterLabelBytes = 48;
inline constexpr std::size_t kMaxChoices = 12;
inline constexpr std::size_t kMaxChoiceBytes = 48;
inline constexpr std::size_t kMaxTextValueBytes = 80;

enum class TemplateCategory { Genre, Arrangement };
std::string_view templateCategoryName(TemplateCategory c);  // genre | arrangement
enum class ParameterKind { Choice, Number, Text };
std::string_view parameterKindName(ParameterKind k);  // choice | number | text

struct TemplateParameter {
    std::string id;     // [a-z][a-z0-9_]{0,23}
    std::string label;  // 1..48 bytes
    ParameterKind kind = ParameterKind::Choice;
    std::vector<std::string> choices;  // choice: 1..12 entries
    double min = 0, max = 0, step = 1;  // number
    std::size_t maxLength = 0;          // text: 1..80
    std::string defaultValue;           // text form of the default
};

struct PromptTemplate {
    std::string id, name, description, body;
    TemplateCategory category = TemplateCategory::Genre;
    std::vector<TemplateParameter> parameters;
    Json brief = Json::object();  // structured brief fields (MG-447 names); strings may hold placeholders
    const TemplateParameter* parameter(std::string_view id) const;
};

struct TemplateIssue {
    std::string code;     // composer.template.*
    std::string where;    // field or parameter
    std::string message;
};

// Strict parse plus the safety scan. Errors: composer.template.json, .schema, .unknown, .field, .limit, .id,
// .placeholder (undeclared, unused or malformed placeholder, literal brace), .parameter, .default, .hidden, .override,
// .artist, .genre.
Result<PromptTemplate> parseTemplate(std::string_view json);
// Safety scan of one text: hidden characters, override phrases, artist/work references (in that order).
std::vector<TemplateIssue> textSafetyIssues(std::string_view text, std::string_view where = {});
std::vector<TemplateIssue> templateSafetyIssues(const PromptTemplate& t);

// MG-2511: an actionable explanation of each screening hit (the screening itself is unchanged). position counts
// code points from 1 (0 = the whole text); found names a character by code point, never by the character itself.
struct ScreeningExplanation {
    std::string code;            // as the refusal: composer.template.hidden, .override or .artist
    std::string where;           // field or parameter
    std::size_t position = 0;
    std::string found;           // "U+200C zero width non-joiner", the phrase, or the reference
    std::string why;
    std::string writingSystems;  // who uses the character legitimately; empty when no common use
    std::string fix;
};
// Every hidden character in text order, then the first override phrase, then the artist reference.
std::vector<ScreeningExplanation> explainScreening(std::string_view text, std::string_view where = {});
// The fields in templateSafetyIssues order.
std::vector<ScreeningExplanation> explainTemplateScreening(const PromptTemplate& t);
// One line per explanation, at most 8 character lines per field, then "<where>: N more invisible characters ...".
std::string screeningNoticeText(const std::vector<ScreeningExplanation>& explanations);

// The built-in catalogue (validated once; a defect aborts nothing but yields an empty list, which the check fails).
const std::vector<PromptTemplate>& builtinTemplates();
// Built-in templates whose id, name or description contains `query` (ASCII case-insensitive), optionally of a category.
std::vector<const PromptTemplate*> filterTemplates(std::string_view query, std::optional<TemplateCategory> category = std::nullopt);

using TemplateValues = std::map<std::string, std::string, std::less<>>;
TemplateValues defaultValues(const PromptTemplate& t);

struct RenderedTemplate {
    std::string templateId;
    SongBrief brief;
    std::string preview;  // == brief.prompt
};
// Missing values take defaults. Errors: composer.template.value (unknown parameter, choice not listed, number not a
// number / out of range / off step, text too long or with braces or control characters), composer.template.hidden,
// .override, .artist (typed values), composer.brief.* (the rendered brief is invalid).
Result<RenderedTemplate> renderTemplate(const PromptTemplate& t, const TemplateValues& values);

}  // namespace mg::composer
