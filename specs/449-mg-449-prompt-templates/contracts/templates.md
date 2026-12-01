# Contract: prompt templates (MG-449)

```cpp
namespace mg::composer {
Result<PromptTemplate> parseTemplate(std::string_view json);     // composer.template.json|schema|unknown|field|limit|placeholder|parameter|default
std::vector<TemplateIssue> templateSafetyIssues(const PromptTemplate& t);  // composer.template.hidden|override|artist
std::vector<TemplateIssue> textSafetyIssues(std::string_view text);        // the same scan for one text
const std::vector<PromptTemplate>& builtinTemplates();           // validated once; empty never
std::vector<const PromptTemplate*> filterTemplates(std::string_view query, std::optional<TemplateCategory> category);
TemplateValues defaultValues(const PromptTemplate& t);
Result<RenderedTemplate> renderTemplate(const PromptTemplate& t, const TemplateValues& values);
// composer.template.value (range/choice/length/braces/control), composer.template.hidden|override|artist, composer.brief.*
}
```

Panel: `mg::gui::TemplatePanel(BriefPanel* target, QWidget* parent)`; `selectTemplate(id)`, `setValue(param, text)`,
`previewText()`, `applyTemplate(bool confirmed)`; signal `applied(const QString& templateId)`.
