#ifndef OURPAINT_DOCUMENT_TYPES_H
#define OURPAINT_DOCUMENT_TYPES_H
#include <QString>
#include <QVector>

namespace UI {
    // Stable identifier shared by all document-facing UI APIs.
    using DocumentId = qint64;


    // File metadata supplied and owned by the application layer.
    struct ProjectData {
        DocumentId id = -1;
        QString fullPath;
        QString name;
    };
}
#endif //OURPAINT_DOCUMENT_TYPES_H
