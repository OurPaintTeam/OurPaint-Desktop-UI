#ifndef OURPAINT_DESKTOP_UI_STARTPAGE_H
#define OURPAINT_DESKTOP_UI_STARTPAGE_H

#include <QList>

#include "DocumentTypes.h"
#include "../BasePage.h"

class QHBoxLayout;
class QVBoxLayout;

namespace UI {
    class TopBarStart;
    class AnimationArea;
    class FilesListWidget;


    // Landing page with recent Files.
    class StartPage final : public BasePage {
        Q_OBJECT

    public:
        explicit StartPage(QWidget *parent = nullptr);
        void setFilesList(const QVector<ProjectData>& files) const;
        FilesListWidget* getFilesListWidget() const;

    public slots:
        void onOpenFileSlot();
        void onCreateFileSlot();
    signals:
        // Dialog results originate here; file-list events are exposed by FilesListWidget.
        void openFileTriggered(const QString& fullPath);
        void createFileRequested();


    protected:
        void changeEvent(QEvent *e) override;

    private:
        void initUI();
        void translate() const;

        TopBarStart *topBar_{nullptr};
        FilesListWidget *filesListWidget_{nullptr};
        AnimationArea *animationArea_{nullptr};

        QHBoxLayout *contentLayout_{nullptr};

    };
} // namespace UI

#endif // OURPAINT_DESKTOP_UI_STARTPAGE_H
