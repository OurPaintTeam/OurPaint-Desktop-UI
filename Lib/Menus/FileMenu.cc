#include "FileMenu.h"

#include "../Actions/ActionTypes.h"
#include "../Appearance/Metrics.h"
#include "../Controls/WidgetName.h"
#include "../Resources/ResourceInitializer.h"

#include <QAction>
#include <QFontMetrics>
#include <QIcon>
#include <QKeySequence>

namespace {
    struct MenuTextColumns {
        int labelWidth{UI::Metrics::ZERO_SIZE};
        int shortcutWidth{UI::Metrics::ZERO_SIZE};
    };

    QFont menuShortcutFont(QFont font) {
        if (font.pixelSize() > UI::Metrics::ZERO_SIZE) {
            font.setPixelSize(qMax(UI::Metrics::MENU_SHORTCUT_FONT_MINIMUM_SIZE,
                                   font.pixelSize() - UI::Metrics::MENU_SHORTCUT_FONT_SIZE_REDUCTION));
        }
        return font;
    }

    MenuTextColumns fileMenuTextColumns(const UI::FileMenu& menu, const QFont& font) {
        MenuTextColumns columns;
        const QFontMetrics labelMetrics(font);
        const QFontMetrics shortcutMetrics(menuShortcutFont(font));
        for (const QAction *action : menu.actions()) {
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
            columns.shortcutWidth = qMax(columns.shortcutWidth,
                                         shortcutMetrics.horizontalAdvance(shortcut));
        }
        return columns;
    }

    struct FileMenuIcon {
        UI::ActionId actionId;
        const char *resourcePath;
    };

    constexpr FileMenuIcon FILE_MENU_ICONS[]{
        {UI::ActionId::OpenDocumentFile, ":/OurPaint/Icons/FileMenu/FileOpen.svg"},
        {UI::ActionId::CreateDocument, ":/OurPaint/Icons/FileMenu/FileCreate.svg"},
#ifndef OURPAINT_WASM
        {UI::ActionId::OpenScriptFile, ":/OurPaint/Icons/FileMenu/Script.svg"},
#endif
        {UI::ActionId::OpenExportMenu, ":/OurPaint/Icons/FileMenu/Export.svg"},
#ifdef OURPAINT_WASM
        {UI::ActionId::DownloadDocument, ":/OurPaint/Icons/FileMenu/Download.svg"},
        {UI::ActionId::DownloadAllDocuments, ":/OurPaint/Icons/FileMenu/DownloadAll.svg"}
#else
        {UI::ActionId::SaveDocument, ":/OurPaint/Icons/FileMenu/Save.svg"},
        {UI::ActionId::SaveAllDocuments, ":/OurPaint/Icons/FileMenu/SaveAll.svg"}
#endif
    };
}

UI::FileMenu::FileMenu(ActionSystem& actionSystem, QWidget *parent) : BaseMenu(parent) {
    initializeResources();
    setWidgetName(*this, WidgetName::FileMenu);
    for (const auto& entry : FILE_MENU_ICONS) {
        if (QAction *action = actionSystem.action(entry.actionId)) {
            action->setIcon(QIcon(QString::fromLatin1(entry.resourcePath)));
        }
    }
    addAction(actionSystem.action(ActionId::CreateDocument));
    addAction(actionSystem.action(ActionId::OpenDocumentFile));
    addSeparator();
    addAction(actionSystem.action(ActionId::OpenExportMenu));
#ifndef OURPAINT_WASM
    addAction(actionSystem.action(ActionId::OpenScriptFile));
#endif
    addSeparator();
#ifdef OURPAINT_WASM
    addAction(actionSystem.action(ActionId::DownloadDocument));
    addAction(actionSystem.action(ActionId::DownloadAllDocuments));
#else
    addAction(actionSystem.action(ActionId::SaveDocument));
    addAction(actionSystem.action(ActionId::SaveAllDocuments));
#endif
}

int UI::FileMenu::itemContentWidth(const QFont& font) const {
    const MenuTextColumns columns = fileMenuTextColumns(*this, font);
    return Metrics::MENU_FILE_TEXT_LEFT_INSET + columns.labelWidth +
           Metrics::MENU_FILE_SHORTCUT_GAP + columns.shortcutWidth +
           Metrics::MENU_FILE_TEXT_WIDTH_EXTRA;
}

int UI::FileMenu::panelWidth(const QFont& font) const {
    return qMin(width(), itemContentWidth(font) +
                             Metrics::MENU_HORIZONTAL_INSET * Metrics::TWO_PIXELS);
}
