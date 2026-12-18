#ifndef OURPAINT_UI_SETTINGSPANEL_H
#define OURPAINT_UI_SETTINGSPANEL_H

#include "BaseFramelessPanel.h"
#include "../../Controls/WidgetName.h"
#include "../../Settings/SettingsData.h"

#include <QHash>

class QCheckBox;
class QDoubleSpinBox;
class QSlider;
class QLabel;
class QButtonGroup;
class QComboBox;
class QPushButton;
class QStackedWidget;
class QVBoxLayout;

namespace UI {
    class SettingsPanel final : public BaseFramelessPanel {
        Q_OBJECT

    public:
        explicit SettingsPanel(QWidget *parent = nullptr);

        SettingsData getSettings() const;
        void setSettings(const SettingsData& settings);

    signals:
        void settingChanged(UI::SettingsCategory category, UI::SettingsField field,
                            QVariant value);

    private:
        QPushButton *addCategoryButton(TextId textId, WidgetName widgetName,
                                       SettingsCategory category, QButtonGroup *group,
                                       QVBoxLayout *layout);
        QWidget *createGeneralSettingsPage();
        QWidget *createSnapSettingsPage();
#ifndef OURPAINT_WASM
        void browseForDirectory(SettingsField field, QLabel *pathLabel);
#endif
        QCheckBox *createFlag(SettingsField field, WidgetName name, TextId text,
                              QWidget *parent, QWidget *dependent = nullptr, bool card = true);
        void commitChange(SettingsField field);

        struct FlagControl {
            QCheckBox *button;
            QWidget *dependent;
        };
        struct StepControl {
            QSlider *slider;
            QDoubleSpinBox *input;
        };
        QHash<SettingsField, FlagControl> flags_;
        QHash<SettingsField, StepControl> steps_;

        SettingsData settingsData_{};
        QLabel *informationTitle_{nullptr};
#ifndef OURPAINT_WASM
        QLabel *scriptsPathLabel_{nullptr};
        QLabel *projectsPathLabel_{nullptr};
#endif
        QStackedWidget *settingsPages_{nullptr};
        QWidget *constraintSettings_{nullptr};
        QComboBox *solverCombo_{nullptr};
        QComboBox *languageCombo_{nullptr};
        QComboBox *themeCombo_{nullptr};
    };
}

#endif // OURPAINT_UI_SETTINGSPANEL_H
