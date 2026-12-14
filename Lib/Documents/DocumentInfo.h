#ifndef OURPAINT_UI_DOCUMENTINFO_H
#define OURPAINT_UI_DOCUMENTINFO_H

#include <QString>
#include <QtGlobal>

namespace UI {
    using DocumentID = quint64;

    struct DocumentInfo {
        DocumentID id{0};
        QString path;
        QString name;
    };
}

#endif // OURPAINT_UI_DOCUMENTINFO_H
