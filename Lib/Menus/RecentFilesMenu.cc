#include "RecentFilesMenu.h"

#include <QAction>
#include <QCursor>
#include <QEvent>
#include <QFileInfo>
#include <QFontMetrics>
#include <QMenu>
#include <QScreen>
#include <QSet>
#include <QShowEvent>
#include <QToolTip>
#include <utility>

#include "../Actions/ActionSystem.h"
#include "../Actions/ActionTypes.h"
#include "../Appearance/Metrics/GeometryMetrics.h"
#include "../Appearance/Metrics/MenuMetrics.h"
#include "../Controls/PlainToolTip.h"
#include "../Controls/WidgetName.h"
#include "../Localization/LocalizationTypes.h"
#include "../Localization/TranslationManager.h"
#include "FileMenu.h"

UI::RecentFilesMenu::RecentFilesMenu(ActionSystem &actionSystem, QWidget *parent) : BaseMenu(parent), actionSystem_(&actionSystem) {
    setWidgetName(*this, WidgetName::RecentFilesMenu);
    connect(this, &QMenu::hovered, this, [this](QAction *action) {
        if (!action || !action->isEnabled() || action == emptyStateAction_) {
            QToolTip::hideText();
            return;
        }
        const QString path = action->data().toString();
        const QFileInfo fileInfo(path);
        const QString fileName = fileInfo.fileName();
        const QString tooltip = fileInfo.isAbsolute() ? path : (fileName.isEmpty() ? action->text() : fileName);
        if (tooltip.isEmpty()) {
            QToolTip::hideText();
            return;
        }
        QToolTip::showText(QCursor::pos(), UI::Detail::plainToolTip(tooltip), this);
    });
    connect(this, &QMenu::aboutToHide, this, []() { QToolTip::hideText(); });
    emptyStateAction_ = addAction(QString());
    emptyStateAction_->setEnabled(false);
    updateEmptyStateText();
}

void UI::RecentFilesMenu::setRecentFiles(const QStringList &fullPaths) {
    QStringList paths;
    QSet<QString> seen;
    paths.reserve(fullPaths.size());
    seen.reserve(fullPaths.size());
    for (const QString &path : fullPaths) {
        if (!path.trimmed().isEmpty() && !seen.contains(path)) {
            seen.insert(path);
            paths.append(path);
        }
    }
    if (paths == recentFiles_) {
        return;
    }
    recentFiles_ = std::move(paths);
    clear();
    emptyStateAction_ = nullptr;
    if (recentFiles_.isEmpty()) {
        emptyStateAction_ = addAction(QString());
        emptyStateAction_->setEnabled(false);
        updateEmptyStateText();
        return;
    }

    qsizetype index = 0;
    for (const QString &path : recentFiles_) {
        const QString fileName = QFileInfo(path).fileName();
        auto *action = addAction(fileName.isEmpty() ? path : fileName);
        assignObjectName(*action, QStringLiteral("ui.action.document.recentFile.%1").arg(index));
        const QFileInfo fileInfo(path);
        action->setToolTip(UI::Detail::plainToolTip(fileInfo.isAbsolute() ? path : (fileName.isEmpty() ? action->text() : fileName)));
        action->setData(path);
        connect(action, &QAction::triggered, this, [this, action]() {
            if (actionSystem_) {
                actionSystem_->dispatch({ActionId::OpenDocumentFile, action->data().toString()});
            }
        });
        ++index;
    }
}

bool UI::RecentFilesMenu::event(QEvent *event) {
    switch (event->type()) {
        case QEvent::ActionAdded:
        case QEvent::ActionRemoved:
        case QEvent::ActionChanged:
        case QEvent::LanguageChange:
        case QEvent::StyleChange:
        case QEvent::FontChange:
        case QEvent::ApplicationFontChange:
        case QEvent::ScreenChangeInternal:
            measurements_.reset();
            break;
        default:
            break;
    }
    return BaseMenu::event(event);
}

int UI::RecentFilesMenu::itemContentWidth(const QFont &font) const {
    const auto dpi = logicalDpiY();
    const auto scale = devicePixelRatioF();
    if (measurements_ && measurements_->font == font && measurements_->dpi == dpi && measurements_->scale == scale) {
        return measurements_->width;
    }
    const QFontMetrics metrics(font, this);
    int labelWidth = 0;
    for (const auto *action : actions()) {
        if (!action->isSeparator()) {
            labelWidth = qMax(labelWidth, metrics.horizontalAdvance(action->text()));
        }
    }
    const auto width = Metrics::Menus::MENU_EXPORT_TEXT_LEFT_INSET + labelWidth + Metrics::Menus::MENU_EXPORT_TEXT_RIGHT_INSET;
    measurements_ = Measurements{font, dpi, scale, width};
    return width;
}

QRect UI::RecentFilesMenu::popupGeometry(const QRect &available, const QRect &anchor, const QRect &proposed) {
    if (available.isEmpty() || proposed.isEmpty()) {
        return proposed;
    }
    const auto size = proposed.size().boundedTo(available.size());
    const int left = anchor.x() - size.width();
    const int right = anchor.x() + anchor.width();
    const int lastX = available.x() + available.width() - size.width();
    const int lastY = available.y() + available.height() - size.height();
    const bool preferLeft = proposed.center().x() < anchor.right();
    const bool fitsLeft = left >= available.left();
    const bool fitsRight = right <= lastX;
    const int x = (fitsLeft && preferLeft) || !fitsRight ? left : right;
    return {QPoint(qBound(available.left(), x, lastX), qBound(available.top(), proposed.top(), lastY)), size};
}

void UI::RecentFilesMenu::showEvent(QShowEvent *event) {
    BaseMenu::showEvent(event);
    auto *parentMenu = qobject_cast<QMenu *>(parentWidget());
    if (!parentMenu || !parentMenu->isVisible() || !parentMenu->screen()) {
        return;
    }

    const auto *fileMenu = dynamic_cast<const FileMenu *>(parentMenu);
    const int parentPanelWidth = fileMenu ? fileMenu->panelWidth(fileMenu->font()) : parentMenu->width();
    auto anchor = parentMenu->frameGeometry();
    anchor.setWidth(parentPanelWidth);
    setGeometry(popupGeometry(parentMenu->screen()->availableGeometry(), anchor, frameGeometry()));
}

void UI::RecentFilesMenu::changeEvent(QEvent *event) {
    BaseMenu::changeEvent(event);
    if (event->type() == QEvent::LanguageChange) {
        updateEmptyStateText();
    }
}

void UI::RecentFilesMenu::updateEmptyStateText() {
    if (emptyStateAction_) {
        emptyStateAction_->setText(TranslationManager::translatedText(TextId::NoRecentFiles));
    }
}
