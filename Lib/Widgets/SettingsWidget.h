#ifndef OURPAINT_DESKTOP_UI_SETTINGSWIDGET_H
#define OURPAINT_DESKTOP_UI_SETTINGSWIDGET_H

#include <QWidget>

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
    explicit SettingsWidget(QWidget* parent = nullptr);
    void applyTestValues(double gridStep, double snapStep, int solverIndex, bool gridEnabled, bool snapEnabled, bool notificationsEnabled);

    bool autoConstraintsEnabled() const;
    bool constraintEnabled(const QString& name) const;

signals:
    void settingsChanged();

protected:
    void changeEvent(QEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    void wireSignals();
    void translate() const;
    void commitGridStep(double value);
    void commitSnapStep(double value);
    void showPage(int index);

    QVBoxLayout* layout_{nullptr};
    QPushButton* closeButton_{nullptr};
    QPushButton* generalButton_{nullptr};
    QPushButton* snapButton_{nullptr};
    QStackedWidget* pages_{nullptr};
    QWidget* generalPage_{nullptr};
    QWidget* snapPage_{nullptr};
    QCheckBox* gridCheck_{nullptr};
    QLabel* gridStepLabel_{nullptr};
    QLineEdit* gridStepEdit_{nullptr};
    QSlider* gridStepSlider_{nullptr};
    QLabel* titleLabel_{nullptr};
    QCheckBox* snapCheck_{nullptr};
    QLabel* snapStepLabel_{nullptr};
    QLineEdit* snapStepEdit_{nullptr};
    QSlider* snapStepSlider_{nullptr};
    QLabel* languageLabel_{nullptr};
    QComboBox* languageCombo_{nullptr};
    QCheckBox* notificationsCheck_{nullptr};
    QLabel* solverLabel_{nullptr};
    QComboBox* solverCombo_{nullptr};
    QCheckBox* autoConstraintsCheck_{nullptr};
    QCheckBox* coincidentCheck_{nullptr};
    QCheckBox* parallelCheck_{nullptr};
    QCheckBox* perpendicularCheck_{nullptr};
    QCheckBox* tangentCheck_{nullptr};
    QCheckBox* horizontalCheck_{nullptr};
    QCheckBox* verticalCheck_{nullptr};
    QCheckBox* raysCheck_{nullptr};

    QPoint dragOffset_;
    bool   dragging_{false};
};
}
#endif
