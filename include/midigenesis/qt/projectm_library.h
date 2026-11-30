#pragma once
// Runtime loader for libprojectM 4.x (MG-296). Service layer: loads the library only from an explicit absolute
// path chosen by the user, resolves the C entry points into mg::exporter::ProjectMApi and never links projectM.
// Dependencies of the library resolve from the library's own directory and System32 only
// (never the current directory or PATH). Windows only; other platforms return projectm.unsupported.
#include <memory>
#include <string>

#include "midigenesis/core/result.h"
#include "midigenesis/export/visual_feed.h"

namespace mg::qt {

class ProjectMLibrary {
public:
    static Result<std::unique_ptr<ProjectMLibrary>> load(const std::string& absolutePath);
    ~ProjectMLibrary();
    ProjectMLibrary(const ProjectMLibrary&) = delete;
    ProjectMLibrary& operator=(const ProjectMLibrary&) = delete;

    const exporter::ProjectMApi& api() const { return api_; }
    const std::string& path() const { return path_; }
    const std::string& sha256() const { return sha256_; }
    std::string version() const;  // major.minor.patch from projectm_get_version_components

    // libprojectM on Windows calls OpenGL through GLEW. When the GLEW runtime (glew32.dll) was loaded as a
    // dependency, sets glewExperimental and calls glewInit in the current OpenGL context. Returns "ok",
    // "not_loaded" (no GLEW module in the process) or an error.
    Result<std::string> initGlew() const;

private:
    ProjectMLibrary() = default;
    void* module_ = nullptr;
    exporter::ProjectMApi api_;
    std::string path_;
    std::string sha256_;
};

}  // namespace mg::qt
