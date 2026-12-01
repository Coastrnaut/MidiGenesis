# Contract: section edit API (Qt-free)

```cpp
namespace mg::arrange {
// songFingerprint(c): existing, include/midigenesis/timeline/hierarchy.h
Result<SectionEditPreview> previewSectionEdit(const Composition& c, const SectionEditRequest& r);
Status commitSectionEdit(Composition& c, const SectionEditRequest& r, const std::string& expectedFingerprint);
std::string sectionEditLabel(const Composition& c, const SectionEditRequest& r);
}
```

- `previewSectionEdit` never modifies `c`; on error returns one of the codes in data-model.md.
- `commitSectionEdit` returns `section.stale_preview` when `songFingerprint(c) != expectedFingerprint`; otherwise it
  replaces `c` with exactly `previewSectionEdit(c, r)->result`, or returns the preview error and leaves `c` unchanged.
- Studio: `StudioDocument::apply(sectionEditLabel(...), [&](Composition& c){ return commitSectionEdit(c, r, fp); })`
  is the only commit path (one undo step). MG-327 bridge: same call inside one revision transaction.
