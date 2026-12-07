#include "DocumentRegistry.h"

namespace UI {
    void DocumentRegistry::upsert(const ProjectData& project) {
        if (project.id < 0) {
            return;
        }
        ProjectData& record = documents_[project.id];
        record.id = project.id;
        if (!project.fullPath.isEmpty()) {
            record.fullPath = project.fullPath;
        }
        record.name = project.name;
    }


    void DocumentRegistry::replace(const QVector<ProjectData>& projects) {
        clear();
        for (const ProjectData& project: projects) {
            upsert(project);
        }
    }


    void DocumentRegistry::remove(DocumentId documentId) { documents_.remove(documentId); }
    void DocumentRegistry::clear() { documents_.clear(); }
    bool DocumentRegistry::contains(DocumentId documentId) const { return documents_.contains(documentId); }


    ProjectData DocumentRegistry::project(DocumentId documentId) const {
        const auto it = documents_.constFind(documentId);
        if (it == documents_.cend()) { return {}; }
        return it.value();
    }
} // namespace UI
