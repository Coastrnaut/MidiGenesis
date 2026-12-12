# Data model: MG-1282

- Export path plan: target, partial path, staging parent (target folder or temporary folder), staging depth; the
  deepest path is max(target, partial, staging + depth). Limit 259 on Windows, none elsewhere.
- Refusal: `ws.archive.path_too_long`, message "the archive export would write a path of N characters, at or over
  the Windows limit of 259, below <folder>; move the project or export to a shorter folder".
- Replacement (`ArchiveRequest::replace`, FR-007): partial file written and read back, hashed, flushed to the device,
  then moved over the target in one step (`platform::replaceFile`). A killed export can leave its partial file beside
  the untouched old archive.
