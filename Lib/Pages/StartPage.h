#ifndef OURPAINT_UI_STARTPAGE_H
#define OURPAINT_UI_STARTPAGE_H

#include <QVector>

#include "../Documents/DocumentFileInfo.h"
#include "BasePage.h"

namespace UI {
class ActionSystem;
class DocumentLoaderWidget;

class StartPage final : public BasePage {
    Q_OBJECT

public:
    explicit StartPage(ActionSystem& actions, QWidget* parent = nullptr);
    void setDocuments(const QVector<DocumentFileInfo>& documents);
    void renameDocument(const QString& path, const QString& newName);

private:
    DocumentLoaderWidget* documentLoader_{nullptr};
};
}  // namespace UI

#endif  // OURPAINT_UI_STARTPAGE_H
