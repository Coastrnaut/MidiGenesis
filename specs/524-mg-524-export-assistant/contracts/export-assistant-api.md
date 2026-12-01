# Contract: Export assistant API (MG-524)

## Core API

Defined in `include/midigenesis/export/export_assistant.h`.

```cpp
namespace mg::exporter {
enum class AssistantKind : std::uint8_t { SongMidi, TrackMidi, StemMetadata, AudioPreview };
struct AssistantChoice { bool songMidi = true, trackMidi = true, stemMetadata = true, audioPreviews = false; std::string name; };
struct AssistantFile { std::string relative; AssistantKind kind; bool exists = false; };
struct AssistantPlan { std::string directory, name; std::vector<AssistantFile> files; std::vector<std::string> existing() const; };
struct AssistantResult { AssistantPlan plan; std::vector<std::string> written, replaced; bool cancelled = false; std::string audioError; };
using ConfirmReplace = std::function<bool(const std::vector<std::string>& existingRelative)>;
Result<AssistantPlan> planAssistantExport(const Composition& c, const std::string& parentDir, const AssistantChoice& choice);
Result<AssistantResult> runAssistantExport(const Composition& c, const std::string& parentDir, const AssistantChoice& choice,
                                           const ConfirmReplace& confirm, const SynthBackend* backend = nullptr);
}
```

## Studio API

- `MainWindow::exportAssistant()` returns the dialog, creating it on first use.
- The dialog exposes:
  - `setConfirmReplace(ConfirmReplace)`, a test hook. The default is a `QMessageBox` titled "Replace existing files?" whose default button is Cancel.
  - `planText()`.
  - `run()`, which returns `Result<AssistantResult>`.
- Menu entry: File > &Guided export... (`actionExportAssistant`, File menu access key G; "assistant" is a glossary-reserved word in the interface).
