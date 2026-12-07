#ifndef OURPAINT_DESKTOP_UI_SETTINGSWIDGET_H
#define OURPAINT_DESKTOP_UI_SETTINGSWIDGET_H

#include <QWidget>
#include <QVector>
#include <functional>

#include "SettingsTypes.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSlider;
class QVBoxLayout;
class QStackedWidget;

namespace UI {
    class SettingsWidget final : public QWidget {
        Q_OBJECT

    public:
        explicit SettingsWidget(QWidget *parent = nullptr);
        void setSettings(const UI::Settings& settings);
        UI::Settings settings() const;
        void emitChange(UI::SettingsField field);
        void updateConstraintAvailability(bool enabled);

        bool autoConstraintsEnabled() const;
        bool constraintEnabled(const QString& name) const;

    signals:
        void settingsChanged(UI::SettingsField field, const UI::Settings& settings);

    protected:
        void changeEvent(QEvent *event) override;
        void mousePressEvent(QMouseEvent *event) override;
        void mouseMoveEvent(QMouseEvent *event) override;
        void mouseReleaseEvent(QMouseEvent *event) override;

    private:
        struct FieldBinding {
            UI::SettingsField field;
            std::function<void(const UI::Settings&)> write; // settings -> widgets
            std::function<void(UI::Settings&)> read; // widgets  -> settings
            std::function<void()> wire; // connect change-signals
        };


        void buildBindings();
        void wireSignals();
        void translate() const;
        void showPage(int index) const;

        QVBoxLayout *layout_{nullptr};
        QPushButton *closeButton_{nullptr};
        QPushButton *generalButton_{nullptr};
        QPushButton *snapButton_{nullptr};
        QStackedWidget *pages_{nullptr};
        QWidget *generalPage_{nullptr};
        QWidget *snapPage_{nullptr};
        QCheckBox *gridCheck_{nullptr};
        QLabel *gridStepLabel_{nullptr};
        QLineEdit *gridStepEdit_{nullptr};
        QSlider *gridStepSlider_{nullptr};
        QLabel *titleLabel_{nullptr};
        QCheckBox *snapCheck_{nullptr};
        QLabel *snapStepLabel_{nullptr};
        QLineEdit *snapStepEdit_{nullptr};
        QSlider *snapStepSlider_{nullptr};
        QLabel *languageLabel_{nullptr};
        QComboBox *languageCombo_{nullptr};
        QCheckBox *notificationsCheck_{nullptr};
        QLabel *solverLabel_{nullptr};
        QComboBox *solverCombo_{nullptr};
        QCheckBox *autoConstraintsCheck_{nullptr};
        QCheckBox *coincidentCheck_{nullptr};
        QCheckBox *parallelCheck_{nullptr};
        QCheckBox *perpendicularCheck_{nullptr};
        QCheckBox *tangentCheck_{nullptr};
        QCheckBox *horizontalCheck_{nullptr};
        QCheckBox *verticalCheck_{nullptr};
        QCheckBox *raysCheck_{nullptr};

        QPoint dragOffset_{0, 0};
        bool dragging_{false};

        QVector<FieldBinding> bindings_;
        bool applyingSettings_{false};
    };
}
#endif
