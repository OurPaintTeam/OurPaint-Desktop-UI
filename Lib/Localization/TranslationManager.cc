#include "TranslationManager.h"

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QEvent>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QToolButton>
#include <QToolTip>
#include <QVariant>

#include "../Controls/WidgetName.h"
#include "../Resources/ResourceInitializer.h"
#include "TextCatalog.h"

namespace UI {
namespace {
constexpr char LABEL_TEXT[] = "uiLabelTextId";
constexpr char BUTTON_TEXT[] = "uiButtonTextId";
constexpr char ACTION_TEXT[] = "uiActionTextId";
constexpr char TOOL_TIP[] = "uiToolTipId";
constexpr char SHORTCUT_HINT[] = "uiShortcutHint";

QString withShortcutHint(const QString &label, const QString &hint) { return hint.isEmpty() ? label : QStringLiteral("%1 (%2)").arg(label, hint); }
constexpr char LINE_EDIT_PLACEHOLDER[] = "uiLineEditPlaceholderId";
constexpr char WINDOW_TITLE[] = "uiWindowTitleId";
constexpr char COMBO_BOX_ITEM_TEXT_IDS[] = "uiComboBoxItemTextIds";
}  // namespace

TranslationManager &TranslationManager::instance() {
    auto *application = qobject_cast<QApplication *>(QCoreApplication::instance());
    if (!application) {
        qFatal("OurPaint UI requires a QApplication");
    }
    auto *manager = application->findChild<TranslationManager *>(QString(), Qt::FindDirectChildrenOnly);
    if (!manager) {
        manager = new TranslationManager(*application);
    }
    return *manager;
}

TranslationManager::TranslationManager(QApplication &application) : QObject(&application) {
    assignObjectName(*this, QStringLiteral("ui.translations"));
    initializeResources();
    const QLocale::Language systemLanguage = QLocale::system().language();
    if (systemLanguage == QLocale::Russian && !setLanguage(UiLanguage::Russian)) {
        qWarning("Could not load the Russian UI translation. Using English.");
    } else if (systemLanguage == QLocale::Belarusian && !setLanguage(UiLanguage::Belarusian)) {
        qWarning("Could not load the Belarusian UI translation. Using English.");
    }
}

bool TranslationManager::setLanguage(const UiLanguage language) {
    if (language_ == language) {
        return true;
    }

    std::unique_ptr<QTranslator> next;
    if (language != UiLanguage::English) {
        if (language != UiLanguage::Russian && language != UiLanguage::Belarusian) {
            return false;
        }
        const auto path = language == UiLanguage::Russian ? QStringLiteral(":/OurPaint/Translations/OurPaint_ru.qm")
                                                          : QStringLiteral(":/OurPaint/Translations/OurPaint_be.qm");
        next = std::make_unique<QTranslator>();
        assignObjectName(*next, QStringLiteral("ui.translations.catalog"));
        if (!next->load(path) || !QCoreApplication::installTranslator(next.get())) {
            return false;
        }
    }
    if (translator_ && !QCoreApplication::removeTranslator(translator_.get())) {
        if (next) {
            QCoreApplication::removeTranslator(next.get());
        }
        return false;
    }
    translator_ = std::move(next);
    language_ = language;
    QToolTip::hideText();
    emit languageChanged();
    return true;
}

UiLanguage TranslationManager::language() const { return language_; }

void TranslationManager::registerLabel(QLabel &label, const TextId textId) {
    label.setTextFormat(Qt::PlainText);
    bind(label, LABEL_TEXT, textId);
}

void TranslationManager::registerPlaceholder(QLineEdit &lineEdit, const TextId textId) { bind(lineEdit, LINE_EDIT_PLACEHOLDER, textId); }

void TranslationManager::registerButtonText(QAbstractButton &button, const TextId textId) { bind(button, BUTTON_TEXT, textId); }

void TranslationManager::registerComboBoxItem(QComboBox &comboBox, const int index, const TextId textId) {
    if (index < 0 || index >= comboBox.count()) {
        return;
    }
    QVariantList itemTextIds = comboBox.property(COMBO_BOX_ITEM_TEXT_IDS).toList();
    while (itemTextIds.size() < comboBox.count()) {
        itemTextIds.append(QVariant());
    }
    itemTextIds[index] = static_cast<int>(textId);
    comboBox.setProperty(COMBO_BOX_ITEM_TEXT_IDS, itemTextIds);
    comboBox.setItemText(index, translatedText(textId));
    comboBox.installEventFilter(this);
}

void TranslationManager::registerActionText(QAction &action, const TextId textId, const QString &shortcutHint) {
    const auto retranslateAction = [&action]() {
        const auto text = translatedText(action.property(ACTION_TEXT).value<TextId>());
        action.setText(text);
        const auto hint = action.property(SHORTCUT_HINT).toString();
        if (!hint.isEmpty()) {
            action.setToolTip(withShortcutHint(text, hint));
        }
    };
    if (!action.property(ACTION_TEXT).isValid()) {
        connect(this, &TranslationManager::languageChanged, &action, retranslateAction);
    }
    action.setProperty(ACTION_TEXT, QVariant::fromValue(textId));
    action.setProperty(SHORTCUT_HINT, shortcutHint);
    retranslateAction();
}

void TranslationManager::registerToolTip(QWidget &widget, const TextId textId, const QString &shortcutHint) {
    widget.setProperty(SHORTCUT_HINT, shortcutHint);
    bind(widget, TOOL_TIP, textId);
}

void TranslationManager::registerWindowTitle(QWidget &window, const TextId textId) { bind(window, WINDOW_TITLE, textId); }

void TranslationManager::bind(QWidget &widget, const char *property, const TextId textId) {
    widget.setProperty(property, QVariant::fromValue(textId));
    widget.installEventFilter(this);
    retranslate(widget);
}

bool TranslationManager::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() == QEvent::LanguageChange) {
        if (auto *widget = qobject_cast<QWidget *>(watched)) {
            retranslate(*widget);
        }
    }
    return false;
}

void TranslationManager::retranslate(QWidget &widget) {
    const auto labelText = widget.property(LABEL_TEXT);
    if (labelText.isValid()) {
        if (auto *label = qobject_cast<QLabel *>(&widget)) {
            label->setText(translatedText(labelText.value<TextId>()));
        }
    }

    const auto buttonText = widget.property(BUTTON_TEXT);
    if (buttonText.isValid()) {
        if (auto *button = qobject_cast<QAbstractButton *>(&widget)) {
            button->setText(translatedText(buttonText.value<TextId>()));
        }
    }

    const auto toolTip = widget.property(TOOL_TIP);
    if (toolTip.isValid()) {
        const auto text = translatedText(toolTip.value<TextId>());
        widget.setToolTip(withShortcutHint(text, widget.property(SHORTCUT_HINT).toString()));
        if (auto *button = qobject_cast<QAbstractButton *>(&widget)) {
            const auto *toolButton = qobject_cast<QToolButton *>(button);
            if (button->text().isEmpty() || (toolButton && toolButton->toolButtonStyle() == Qt::ToolButtonIconOnly)) {
                button->setAccessibleName(text);
            }
        }
    }

    const auto placeholder = widget.property(LINE_EDIT_PLACEHOLDER);
    if (placeholder.isValid()) {
        if (auto *lineEdit = qobject_cast<QLineEdit *>(&widget)) {
            lineEdit->setPlaceholderText(translatedText(placeholder.value<TextId>()));
        }
    }

    const auto windowTitle = widget.property(WINDOW_TITLE);
    if (windowTitle.isValid()) {
        widget.setWindowTitle(translatedText(windowTitle.value<TextId>()));
    }

    if (auto *comboBox = qobject_cast<QComboBox *>(&widget)) {
        const QVariantList itemTextIds = widget.property(COMBO_BOX_ITEM_TEXT_IDS).toList();
        const qsizetype itemCount = qMin(itemTextIds.size(), comboBox->count());
        for (qsizetype index = 0; index < itemCount; ++index) {
            if (itemTextIds.at(index).isValid()) {
                comboBox->setItemText(index, translatedText(static_cast<TextId>(itemTextIds.at(index).toInt())));
            }
        }
    }
}

QString TranslationManager::translatedText(const TextId textId) { return Detail::catalogText(textId); }
}  // namespace UI
