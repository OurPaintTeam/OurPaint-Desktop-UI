#ifndef OURPAINT_UI_DOCUMENTINFO_H
#define OURPAINT_UI_DOCUMENTINFO_H

#include <QString>
#include <QtGlobal>

#include <optional>

namespace UI {
    using DocumentID = quint64;

    struct DocumentInfo {
        DocumentID id{0};
        QString path;
        QString name;
        std::optional<quint64> dof{std::nullopt};
    };
}

#endif // OURPAINT_UI_DOCUMENTINFO_H
