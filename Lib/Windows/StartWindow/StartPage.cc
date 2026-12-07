#include "StartPage.h"

#include <QEvent>

#include "AnimationArea.h"
#include "FilesListWidget.h"
#include "TopBarStart.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QStandardPaths>


UI::StartPage::StartPage(QWidget *parent)
    : BasePage(parent) {
    setObjectName("StartPage");
    initUI();
    translate();

    connect(filesListWidget_, &FilesListWidget::pressOpenButtonTriggered, this, &StartPage::onOpenFileSlot);
    connect(filesListWidget_, &FilesListWidget::pressCreateButtonTriggered, this,
            &StartPage::onCreateFileSlot);
}


UI::FilesListWidget* UI::StartPage::getFilesListWidget() const { return filesListWidget_; }


void UI::StartPage::setFilesList(const QVector<ProjectData>& files) const {
    filesListWidget_->setFiles(files);
}


void UI::StartPage::onOpenFileSlot() {
    const QString documentsPath = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString selectedPath = QFileDialog::getOpenFileName(
        this,
        tr("Open file"),
        documentsPath,
        tr("OurPaint files (*.ourp);;All files (*)"));

    if (!selectedPath.isEmpty()) {
        emit openFileTriggered(QFileInfo(selectedPath).absoluteFilePath());
    }
}


void UI::StartPage::onCreateFileSlot() {
    // The application decides how and where a new document is created.
    emit createFileRequested();
}


void UI::StartPage::initUI() {
    initBasePage();
    contentLayout_ = new QHBoxLayout(mainArea_);

    topBar_ = new TopBarStart(this);

    filesListWidget_ = new FilesListWidget(mainArea_);
    animationArea_ = new AnimationArea(mainArea_);

    contentLayout_->setContentsMargins(0, 0, 0, 0);
    contentLayout_->setSpacing(0);

    mainLayout_->insertWidget(0, topBar_);

    contentLayout_->addWidget(filesListWidget_);
    contentLayout_->addWidget(animationArea_, 1);
}


void UI::StartPage::changeEvent(QEvent *e) {
    if (e && e->type() == QEvent::LanguageChange) {
        translate();
    }
    QWidget::changeEvent(e);
}


void UI::StartPage::translate() const {
}
