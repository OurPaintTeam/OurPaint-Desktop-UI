#include "FileMenu.h"

#include <QAction>
#include <QEvent>
#include <QFontMetrics>
#include <QIcon>
#include <QKeySequence>

#include "../Actions/ActionTypes.h"
#include "../Appearance/Metrics/GeometryMetrics.h"
#include "../Appearance/Metrics/MenuMetrics.h"
#include "../Appearance/Metrics/TimingMetrics.h"
#include "../Controls/WidgetName.h"
#include "../Resources/ResourceInitializer.h"
#include "RecentFilesMenu.h"

namespace {
QFont menuShortcutFont(QFont font) {
    if (font.pixelSize() > UI::Metrics::Geometry::ZERO_SIZE) {
        font.setPixelSize(qMax(UI::Metrics::Menus::MENU_SHORTCUT_FONT_MINIMUM_SIZE, font.pixelSize() - UI::Metrics::Menus::MENU_SHORTCUT_FONT_SIZE_REDUCTION));
    }
    return font;
}

UI::FileMenu::TextColumns fileMenuTextColumns(const UI::FileMenu& menu, const QFont& font) {
    UI::FileMenu::TextColumns columns;
    const QFontMetrics labelMetrics(font, &menu);
    const QFontMetrics shortcutMetrics(menuShortcutFont(font), &menu);
    for (const QAction* action : menu.actions()) {
        if (!action || action->isSeparator()) {
            continue;
        }
        const QString actionText = action->text();
        const qsizetype separatorIndex = actionText.lastIndexOf(QLatin1Char('\t'));
        const QString label = separatorIndex < 0 ? actionText : actionText.left(separatorIndex);
        QString shortcut = separatorIndex < 0 ? QString() : actionText.mid(separatorIndex + 1);
        if (shortcut.isEmpty() && !action->shortcut().isEmpty()) {
            shortcut = action->shortcut().toString(QKeySequence::NativeText);
        }
        columns.labelWidth = qMax(columns.labelWidth, labelMetrics.horizontalAdvance(label));
        columns.shortcutWidth = qMax(columns.shortcutWidth, shortcutMetrics.horizontalAdvance(shortcut));
    }
    return columns;
}

struct FileMenuIcon {
    UI::ActionId actionId;
    const char* resourcePath;
};

constexpr FileMenuIcon FILE_MENU_ICONS[]{{UI::ActionId::OpenDocumentFile, ":/OurPaint/Icons/FileMenu/FileOpen.svg"},
                                         {UI::ActionId::OpenRecentFilesMenu, ":/OurPaint/Icons/FileMenu/RecentFiles.svg"},
                                         {UI::ActionId::CreateDocument, ":/OurPaint/Icons/FileMenu/FileCreate.svg"},
                                         {UI::ActionId::OpenScriptFile, ":/OurPaint/Icons/FileMenu/Script.svg"},
                                         {UI::ActionId::OpenExportMenu, ":/OurPaint/Icons/FileMenu/Export.svg"},
                                         {UI::ActionId::SaveDocument, ":/OurPaint/Icons/FileMenu/Save.svg"},
                                         {UI::ActionId::SaveDocumentAs, ":/OurPaint/Icons/FileMenu/Save.svg"},
                                         {UI::ActionId::SaveAllDocuments, ":/OurPaint/Icons/FileMenu/SaveAll.svg"},
                                         {UI::ActionId::DownloadDocument, ":/OurPaint/Icons/FileMenu/Download.svg"},
                                         {UI::ActionId::DownloadAllDocuments, ":/OurPaint/Icons/FileMenu/DownloadAll.svg"}};
}  // namespace

UI::FileMenu::FileMenu(ActionSystem& actionSystem, QWidget* parent) : BaseMenu(parent), recentFilesMenu_(new RecentFilesMenu(actionSystem, this)) {
    initializeResources();
    setWidgetName(*this, WidgetName::FileMenu);
    for (const auto& entry : FILE_MENU_ICONS) {
        if (QAction* action = actionSystem.action(entry.actionId)) {
            action->setIcon(maskIcon(QString::fromLatin1(entry.resourcePath)));
        }
    }
    addAction(actionSystem.action(ActionId::CreateDocument));
    addAction(actionSystem.action(ActionId::OpenDocumentFile));
    recentFilesAction_ = actionSystem.action(ActionId::OpenRecentFilesMenu);
    if (recentFilesAction_) {
        recentFilesAction_->setMenu(recentFilesMenu_);
        addAction(recentFilesAction_);
    }
    addSeparator();
    addAction(actionSystem.action(ActionId::OpenExportMenu));
    addAction(actionSystem.action(ActionId::OpenScriptFile));
    addSeparator();
    addAction(actionSystem.action(ActionId::SaveDocument));
#ifndef OURPAINT_WASM
    addAction(actionSystem.action(ActionId::SaveDocumentAs));
#endif
    addAction(actionSystem.action(ActionId::SaveAllDocuments));
#ifdef OURPAINT_WASM
    addSeparator();
    addAction(actionSystem.action(ActionId::DownloadDocument));
    addAction(actionSystem.action(ActionId::DownloadAllDocuments));
#endif

    recentFilesTimer_.setSingleShot(true);
    recentFilesTimer_.setInterval(Metrics::Timing::MENU_RECENT_SUBMENU_DELAY_MS);
    connect(&recentFilesTimer_, &QTimer::timeout, this, &FileMenu::openRecentFilesMenu);
    connect(this, &QMenu::hovered, this, [this](QAction* action) {
        if (action == recentFilesAction_) {
            recentFilesTimer_.start();
        } else {
            recentFilesTimer_.stop();
        }
    });
    connect(this, &QMenu::aboutToHide, &recentFilesTimer_, &QTimer::stop);
}

bool UI::FileMenu::event(QEvent* event) {
    switch (event->type()) {
        case QEvent::ActionAdded:
        case QEvent::ActionRemoved:
        case QEvent::ActionChanged:
        case QEvent::LanguageChange:
        case QEvent::StyleChange:
        case QEvent::FontChange:
        case QEvent::ApplicationFontChange:
            measurements_.reset();
            break;
        default:
            break;
    }
    return BaseMenu::event(event);
}

UI::FileMenu::TextColumns UI::FileMenu::textColumns(const QFont& font) const {
    const auto dpi = logicalDpiY();
    const auto scale = devicePixelRatioF();
    if (!measurements_ || measurements_->font != font || measurements_->dpi != dpi || measurements_->scale != scale) {
        measurements_ = Measurements{font, dpi, scale, fileMenuTextColumns(*this, font)};
    }
    return measurements_->columns;
}

int UI::FileMenu::itemContentWidth(const QFont& font) const {
    const auto columns = textColumns(font);
    return Metrics::Menus::MENU_FILE_TEXT_LEFT_INSET + columns.labelWidth + Metrics::Menus::MENU_FILE_SHORTCUT_GAP + columns.shortcutWidth +
           Metrics::Menus::MENU_FILE_TEXT_WIDTH_EXTRA;
}

int UI::FileMenu::panelWidth(const QFont& font) const {
    return qMin(width(), itemContentWidth(font) + Metrics::Menus::MENU_HORIZONTAL_INSET * Metrics::Geometry::TWO_PIXELS);
}

void UI::FileMenu::setRecentFiles(const QStringList& fullPaths) { recentFilesMenu_->setRecentFiles(fullPaths); }

void UI::FileMenu::openRecentFilesMenu() {
    if (!isVisible() || !recentFilesAction_ || !recentFilesAction_->isEnabled()) {
        return;
    }
    const QRect actionRect = actionGeometry(recentFilesAction_);
    if (!recentFilesMenu_->isVisible()) {
        recentFilesMenu_->popup(mapToGlobal(QPoint(width() - Metrics::Geometry::ONE_PIXEL, actionRect.top())));
    }
    emit recentFilesHovered();
}
