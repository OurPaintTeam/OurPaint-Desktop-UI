#ifndef OURPAINT_DOCUMENT_REGISTRY_H
#define OURPAINT_DOCUMENT_REGISTRY_H

#include "DocumentTypes.h"
#include <QMap>

namespace UI {
    // Stores one canonical project record per document.
    class DocumentRegistry final {
    public:
        void upsert(const ProjectData& project);
        void replace(const QVector<ProjectData>& projects);
        void remove(DocumentId documentId);
        void clear();

        bool contains(DocumentId documentId) const;
        ProjectData project(DocumentId documentId) const;

    private:
        QMap<DocumentId, ProjectData> documents_;
    };
} // namespace UI

#endif // OURPAINT_DOCUMENT_REGISTRY_H
