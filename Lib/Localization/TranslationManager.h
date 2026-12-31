#ifndef OURPAINT_UI_TRANSLATIONMANAGER_H
#define OURPAINT_UI_TRANSLATIONMANAGER_H

#include <QObject>
#include <QTranslator>
#include <memory>

#include "LocalizationTypes.h"

class QApplication;
class QAbstractButton;
class QAction;
class QLabel;
class QLineEdit;
class QComboBox;
class QWidget;

namespace UI {
class TranslationManager final : public QObject {
    Q_OBJECT

public:
    static TranslationManager& instance();

    bool setLanguage(UiLanguage language);
    UiLanguage language() const;
    void registerLabel(QLabel& label, TextId textId);
    void registerPlaceholder(QLineEdit& lineEdit, TextId textId);
    void registerButtonText(QAbstractButton& button, TextId textId);
    void registerComboBoxItem(QComboBox& comboBox, int index, TextId textId);
    void registerActionText(QAction& action, TextId textId, const QString& shortcutHint = {});
    void registerToolTip(QWidget& widget, TextId textId, const QString& shortcutHint = {});
    void registerWindowTitle(QWidget& window, TextId textId);
    static QString translatedText(TextId textId);

signals:
    void languageChanged();

private:
    explicit TranslationManager(QApplication& application);
    bool eventFilter(QObject* watched, QEvent* event) override;
    void bind(QWidget& widget, const char* property, TextId textId);
    static void retranslate(QWidget& widget);
    std::unique_ptr<QTranslator> translator_;
    UiLanguage language_{UiLanguage::English};
};
}  // namespace UI

#endif  // OURPAINT_UI_TRANSLATIONMANAGER_H
