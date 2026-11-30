# Contract: visual feed v1, CLI and host tool

## Core API (`mg::exporter`, Qt-free)
- `Result<Json> visualFeed(const Json& events, const FeedAudio& audio, const std::string& eventsSha256, int fps)`
- `Result<VisualFeedSummary> validateVisualFeed(const Json& feed)`
- `Status verifyVisualFeedFiles(const Json& feed, const std::string& dir)` (`feed.hash_mismatch`)
- `Result<std::string> exportVisualFeed(const std::string& avDir, int fps)` -> path of `visual_feed.json`
  (`feed.exists`, `feed.bad_fps`, `feed.package`)
- `Result<audio::Buffer> decodeWav16(const std::vector<std::uint8_t>&)`
- `Result<DriveReport> driveProjectM(const ProjectMApi&, const Json& feed, const std::vector<float>& pcm, const DriveOptions&)`
  (`projectm.missing_entry_point`, `projectm.create_failed`, `projectm.pcm_mismatch`, `projectm.bad_size`)

## Service API (`mg::qt`, Windows)
- `Result<std::unique_ptr<ProjectMLibrary>> ProjectMLibrary::load(const std::string& absolutePath)`
  (`projectm.path_not_absolute`, `projectm.not_found`, `projectm.not_a_library` (validated before loading: `.dll` name and PE image, so Windows never shows a "Bad Image" dialog; system error dialogs are also suppressed while loading), `projectm.load_failed`, `projectm.missing_entry_point`)
- `api()`, `path()`, `sha256()`, `version()`, `initGlew()` -> `Result<std::string>` (`"not_loaded"` when absent).

## CLI
`midigenesis av FILE.mid|FILE.mgproj --dir DIR [--name NAME] [--fps N]` -> prints `av <dir> feed_frames=<F> section_cues=<S> beat_cues=<B>`; exit 2 usage, 4 parse, 6 export failure.

## Host tool
- `midigenesis_visualhost probe --projectm ABS` -> `probe ok version=<v> sha256=<h>`; exit 2 usage/path, 3 load.
- `midigenesis_visualhost render --projectm ABS --package DIR [--preset-dir DIR] [--frames N] [--width W] [--height H] [--sample-every K] --report FILE`
  -> prints `render ok frames=<n> nonblank_samples=<k> distinct=<d>`; exit 0 pass, 2 usage, 3 load, 4 package, 5 graphics, 6 fail criteria.
