#include "StartWindow.h"

#include "StartPage.h"
#include "FilesListWidget.h"

#include <QVBoxLayout>

namespace UI {
}

namespace {
    constexpr int MARGIN = 0;
    constexpr int SPACING = 0;
} // namespace


UI::StartWindow::StartWindow(QWidget* parent)
    : BaseWindow(parent) {
    initUI();
}


void UI::StartWindow::initUI() {
    contentWidget_ = new QWidget(this);
    setCentralWidget(contentWidget_);

    rootLayout_ = new QVBoxLayout(contentWidget_);
    rootLayout_->setContentsMargins(MARGIN, MARGIN, MARGIN, MARGIN);
    rootLayout_->setSpacing(SPACING);

    startPage_ = new StartPage(contentWidget_);
    rootLayout_->addWidget(startPage_);

    connect(startPage_, &StartPage::openFileTriggered, this, &StartWindow::openFileTriggered);
    connect(startPage_, &StartPage::createFileTriggered, this, &StartWindow::createFileTriggered);
    if (auto* files = startPage_->getFilesListWidget()) {
        connect(files, &FilesListWidget::pressFileTriggered, this,
                [this](qint64 id) { emit openFileByIDTriggered(id, false); });
        connect(files, &FilesListWidget::renameFileTriggered, this, &StartWindow::renameFileTriggered);
        connect(files, &FilesListWidget::deleteFileTriggered, this, &StartWindow::deleteFileTriggered);
    }

}


void UI::StartWindow::setFilesList(const QVector<ProjectData>& files) const {
    if (startPage_) {
        startPage_->setFilesList(files);
    }
}


void UI::StartWindow::setDefaultFilesPath(const QString& path) const {
    if (startPage_) {
        startPage_->setDefaultFilesPath(path);
    }
}
