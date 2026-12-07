#include "SettingsWidget.h"

#include <QCheckBox>
#include <QComboBox>
#include <QEvent>
#include <QDoubleValidator>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QList>
#include <QLineEdit>
#include <QLocale>
#include <QMouseEvent>
#include <QPushButton>
#include <QSignalBlocker>
#include <QScrollArea>
#include <QSizePolicy>
#include <QSlider>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace {
    constexpr int kSliderScale = 100;
    constexpr int kSliderMax = 10000;
    QString formatStep(double value) { return QString::number(value, 'f', 2); }


    QFrame* makeSeparator(Qt::Orientation orientation, QWidget *parent) {
        auto *line = new QFrame(parent);
        line->setObjectName("SettingsSeparator");
        line->setFrameShape(orientation == Qt::Vertical ? QFrame::VLine : QFrame::HLine);
        line->setFrameShadow(QFrame::Plain);
        return line;
    }
}


UI::SettingsWidget::SettingsWidget(QWidget *parent)
    : QWidget(parent), layout_(new QVBoxLayout(this)) {
    setFixedSize(560, 390);
    setWindowFlags(Qt::FramelessWindowHint | Qt::Dialog);
    setAttribute(Qt::WA_StyledBackground, true);
    setObjectName(QStringLiteral("SettingsWidget"));
    layout_->setContentsMargins(18, 14, 18, 18);
    layout_->setSpacing(14);

    auto *header = new QHBoxLayout;
    titleLabel_ = new QLabel(this);
    titleLabel_->setObjectName("SettingsTitle");
    closeButton_ = new QPushButton(this);
    closeButton_->setIcon(QIcon(QStringLiteral(":/Assets/icons/window/close.svg")));
    closeButton_->setIconSize(QSize(14, 14));
    closeButton_->setObjectName("SettingsCloseButton");
    closeButton_->setFixedSize(30, 30);
    closeButton_->setFocusPolicy(Qt::NoFocus);
    connect(closeButton_, &QPushButton::clicked, this, &QWidget::close);
    header->addWidget(titleLabel_);
    header->addStretch();
    header->addWidget(closeButton_);
    layout_->addLayout(header);

    auto *content = new QHBoxLayout;
    content->setSpacing(16);
    auto *navigation = new QVBoxLayout;
    navigation->setSpacing(6);
    generalButton_ = new QPushButton(this);
    snapButton_ = new QPushButton(this);
    generalButton_->setObjectName("SettingsNavigationButton");
    snapButton_->setObjectName("SettingsNavigationButton");
    generalButton_->setCheckable(true);
    snapButton_->setCheckable(true);
    generalButton_->setMinimumHeight(38);
    snapButton_->setMinimumHeight(38);
    navigation->addWidget(generalButton_);
    navigation->addWidget(snapButton_);
    navigation->addStretch();
    content->addLayout(navigation, 0);
    content->addWidget(makeSeparator(Qt::Vertical, this));

    pages_ = new QStackedWidget(this);
    pages_->setObjectName("SettingsPages");
    generalPage_ = new QWidget(pages_);
    generalPage_->setObjectName("SettingsPage");
    snapPage_ = new QWidget(pages_);
    snapPage_->setObjectName("SettingsPage");
    pages_->addWidget(generalPage_);
    pages_->addWidget(snapPage_);
    content->addWidget(pages_, 1);
    layout_->addLayout(content, 1);

    // General page: only application-wide preferences.
    auto *generalLayout = new QVBoxLayout(generalPage_);
    generalLayout->setContentsMargins(8, 8, 8, 8);
    generalLayout->setSpacing(18);
    languageLabel_ = new QLabel(generalPage_);
    languageCombo_ = new QComboBox(generalPage_);
    languageCombo_->setObjectName("SettingsCombo");
    languageCombo_->addItems({tr("English"), tr("Russian"), tr("Belarusian")});
    auto *languageRow = new QHBoxLayout;
    languageRow->addWidget(languageLabel_);
    languageRow->addStretch();
    languageRow->addWidget(languageCombo_);
    generalLayout->addLayout(languageRow);

    notificationsCheck_ = new QCheckBox(generalPage_);
    notificationsCheck_->setObjectName("SettingsCheckBox");
    notificationsCheck_->setChecked(true);
    generalLayout->addWidget(notificationsCheck_);

    solverLabel_ = new QLabel(generalPage_);
    solverCombo_ = new QComboBox(generalPage_);
    solverCombo_->setObjectName("SettingsCombo");
    solverCombo_->addItems({tr("ML"), tr("LM"), tr("DOGLEG"), tr("NG")});
    auto *solverRow = new QHBoxLayout;
    solverRow->addWidget(solverLabel_);
    solverRow->addStretch();
    solverRow->addWidget(solverCombo_);
    generalLayout->addLayout(solverRow);
    generalLayout->addStretch();

    // Snap page: scrollable controls for compact windows.
    auto *snapLayout = new QVBoxLayout(snapPage_);
    snapLayout->setContentsMargins(0, 0, 0, 0);
    auto *snapScroll = new QScrollArea(snapPage_);
    snapScroll->setObjectName("SettingsScrollArea");
    snapScroll->setWidgetResizable(true);
    snapScroll->setFrameShape(QFrame::NoFrame);
    snapScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *snapContent = new QWidget(snapScroll);
    snapContent->setObjectName("SettingsPageContent");
    auto *snapContentLayout = new QVBoxLayout(snapContent);
    snapContentLayout->setContentsMargins(8, 8, 12, 8);
    snapContentLayout->setSpacing(8);
    snapScroll->setWidget(snapContent);
    snapLayout->addWidget(snapScroll);
    gridCheck_ = new QCheckBox(snapContent);
    snapCheck_ = new QCheckBox(snapContent);
    gridCheck_->setObjectName("SettingsCheckBox");
    snapCheck_->setObjectName("SettingsCheckBox");
    gridCheck_->setChecked(true);
    snapCheck_->setChecked(true);
    snapContentLayout->addWidget(gridCheck_);
    auto *gridRow = new QHBoxLayout;
    gridStepLabel_ = new QLabel(snapContent);
    gridStepEdit_ = new QLineEdit(snapContent);
    gridStepEdit_->setObjectName("SettingsLineEdit");
    auto *gridValidator = new QDoubleValidator(0.0, kSliderMax / double(kSliderScale), 2, gridStepEdit_);
    gridValidator->setLocale(QLocale::c());
    gridStepEdit_->setValidator(gridValidator);
    gridStepEdit_->setMaxLength(6);
    gridStepEdit_->setFixedWidth(72);
    gridStepSlider_ = new QSlider(Qt::Horizontal, snapContent);
    gridStepSlider_->setRange(0, kSliderMax);
    gridStepLabel_->setMinimumWidth(82);
    gridStepLabel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    gridRow->addWidget(gridStepLabel_);
    gridRow->addWidget(gridStepEdit_);
    gridRow->addWidget(gridStepSlider_, 1);
    snapContentLayout->addLayout(gridRow);

    snapContentLayout->addWidget(snapCheck_);
    auto *snapRow = new QHBoxLayout;
    snapStepLabel_ = new QLabel(snapContent);
    snapStepEdit_ = new QLineEdit(snapContent);
    snapStepEdit_->setObjectName("SettingsLineEdit");
    auto *snapValidator = new QDoubleValidator(0.0, kSliderMax / double(kSliderScale), 2, snapStepEdit_);
    snapValidator->setLocale(QLocale::c());
    snapStepEdit_->setValidator(snapValidator);
    snapStepEdit_->setMaxLength(6);
    snapStepEdit_->setFixedWidth(72);
    snapStepSlider_ = new QSlider(Qt::Horizontal, snapContent);
    snapStepSlider_->setRange(0, kSliderMax);
    snapStepLabel_->setMinimumWidth(82);
    snapStepLabel_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    snapRow->addWidget(snapStepLabel_);
    snapRow->addWidget(snapStepEdit_);
    snapRow->addWidget(snapStepSlider_, 1);
    snapContentLayout->addLayout(snapRow);

    snapContentLayout->addWidget(makeSeparator(Qt::Horizontal, snapContent));
    autoConstraintsCheck_ = new QCheckBox(snapContent);
    autoConstraintsCheck_->setObjectName("SettingsCheckBox");
    autoConstraintsCheck_->setChecked(true);
    snapContentLayout->addWidget(autoConstraintsCheck_);

    auto *constraintsTitle = new QLabel(tr("Automatic constraints"), snapContent);
    constraintsTitle->setObjectName("SettingsSectionTitle");
    snapContentLayout->addWidget(constraintsTitle);
    auto *constraintsGrid = new QHBoxLayout;
    auto *leftColumn = new QVBoxLayout;
    auto *rightColumn = new QVBoxLayout;
    coincidentCheck_ = new QCheckBox(snapContent);
    parallelCheck_ = new QCheckBox(snapContent);
    perpendicularCheck_ = new QCheckBox(snapContent);
    tangentCheck_ = new QCheckBox(snapContent);
    horizontalCheck_ = new QCheckBox(snapContent);
    verticalCheck_ = new QCheckBox(snapContent);
    raysCheck_ = new QCheckBox(snapContent);
    const QList<QCheckBox*> checks{
        coincidentCheck_, parallelCheck_, perpendicularCheck_,
        tangentCheck_, horizontalCheck_, verticalCheck_, raysCheck_
    };
    for (auto *check: checks) {
        check->setObjectName("SettingsCheckBox");
        check->setChecked(true);
    }
    leftColumn->addWidget(coincidentCheck_);
    leftColumn->addWidget(parallelCheck_);
    leftColumn->addWidget(perpendicularCheck_);
    rightColumn->addWidget(tangentCheck_);
    rightColumn->addWidget(horizontalCheck_);
    rightColumn->addWidget(verticalCheck_);
    rightColumn->addWidget(raysCheck_);
    constraintsGrid->addLayout(leftColumn);
    constraintsGrid->addLayout(rightColumn);
    snapContentLayout->addLayout(constraintsGrid);
    snapContentLayout->addStretch();

    gridStepEdit_->setText(QStringLiteral("1.00"));
    snapStepEdit_->setText(QStringLiteral("1.00"));
    gridStepSlider_->setValue(kSliderScale);
    snapStepSlider_->setValue(kSliderScale);

    connect(generalButton_, &QPushButton::clicked, this, [this] { showPage(0); });
    connect(snapButton_, &QPushButton::clicked, this, [this] { showPage(1); });
    showPage(0);
    wireSignals();
    translate();
}


void UI::SettingsWidget::setSettings(const UI::Settings& settings) {
    applyingSettings_ = true;
    for (const auto& b : bindings_){ b.write(settings);}
    applyingSettings_ = false;

    updateConstraintAvailability(autoConstraintsCheck_->isChecked());
}


UI::Settings UI::SettingsWidget::settings() const {
    Settings s;
    for (const auto& b : bindings_) {b.read(s);}
    return s;
}



void UI::SettingsWidget::emitChange(const UI::SettingsField field) {
    if (applyingSettings_){ return; }
    emit settingsChanged(field, settings());
}


void UI::SettingsWidget::updateConstraintAvailability(const bool enabled) {
    for (auto *check: {
             coincidentCheck_, parallelCheck_, perpendicularCheck_, tangentCheck_,
             horizontalCheck_, verticalCheck_, raysCheck_
         }) {
        check->setEnabled(enabled);
    }
}


bool UI::SettingsWidget::autoConstraintsEnabled() const {
    return autoConstraintsCheck_ && autoConstraintsCheck_->isChecked();
}


bool UI::SettingsWidget::constraintEnabled(const QString& name) const {
    if (name.compare(QStringLiteral("Coincident"), Qt::CaseInsensitive) == 0) {
        return coincidentCheck_->isChecked();
    }
    if (name.compare(QStringLiteral("Parallel"), Qt::CaseInsensitive) == 0) {
        return parallelCheck_->isChecked();
    }
    if (name.compare(QStringLiteral("Perpendicular"), Qt::CaseInsensitive) == 0) {
        return perpendicularCheck_->isChecked();
    }
    if (name.compare(QStringLiteral("Tangent"), Qt::CaseInsensitive) == 0) {
        return tangentCheck_->isChecked();
    }
    if (name.compare(QStringLiteral("Horizontal"), Qt::CaseInsensitive) == 0) {
        return horizontalCheck_->isChecked();
    }
    if (name.compare(QStringLiteral("Vertical"), Qt::CaseInsensitive) == 0) {
        return verticalCheck_->isChecked();
    }
    if (name.compare(QStringLiteral("Rays"), Qt::CaseInsensitive) == 0) {
        return raysCheck_->isChecked();
    }
    return false;
}


void UI::SettingsWidget::changeEvent(QEvent *event) {
    if (event && event->type() == QEvent::LanguageChange) {
        translate();
    }
    QWidget::changeEvent(event);
}


void UI::SettingsWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }

    QWidget *clicked = childAt(event->pos());
    while (clicked && clicked != this) {
        if (qobject_cast<QPushButton*>(clicked) ||
            qobject_cast<QCheckBox*>(clicked) ||
            qobject_cast<QComboBox*>(clicked) ||
            qobject_cast<QLineEdit*>(clicked) ||
            qobject_cast<QSlider*>(clicked)) {
            QWidget::mousePressEvent(event);
            return;
        }
        clicked = clicked->parentWidget();
    }

    dragging_ = true;
    dragOffset_ = event->globalPosition().toPoint() - pos();
    event->accept();
}


void UI::SettingsWidget::mouseMoveEvent(QMouseEvent *event) {
    if (dragging_ && (event->buttons() & Qt::LeftButton)) {
        move(event->globalPosition().toPoint() - dragOffset_);
        event->accept();
        return;
    }
    QWidget::mouseMoveEvent(event);
}


void UI::SettingsWidget::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        dragging_ = false;
    }
    QWidget::mouseReleaseEvent(event);
}


void UI::SettingsWidget::buildBindings() {
    bindings_.clear();

    //  helper: bool checkbox в SnapSettings
    auto addSnapBool = [this](QCheckBox* box, SettingsField field,
                              bool SnapSettings::* member,
                              std::function<void(bool)> extra = {}) {
        bindings_.push_back({
            field,
            [box, member](const Settings& s) { box->setChecked(s.snap.*member); },
            [box, member](Settings& s)       { s.snap.*member = box->isChecked(); },
            [this, box, field, extra] {
                connect(box, &QCheckBox::toggled, this,
                    [this, field, extra](bool checked) {
                        if (extra) extra(checked);
                        emitChange(field);
                    });
            }
        });
    };

    // helper: bool checkbox в GeneralSettings
    auto addGeneralBool = [this](QCheckBox* box, SettingsField field,
                                 bool GeneralSettings::* member) {
        bindings_.push_back({
            field,
            [box, member](const Settings& s) { box->setChecked(s.general.*member); },
            [box, member](Settings& s)       { s.general.*member = box->isChecked(); },
            [this, box, field] {
                connect(box, &QCheckBox::toggled, this,
                    [this, field](bool) { emitChange(field); });
            }
        });
    };

    // helper: enum combo в GeneralSettings
    auto addGeneralEnum = [this](QComboBox* combo, SettingsField field,
                                     std::function<int(const GeneralSettings&)> getter,
                                     std::function<void(GeneralSettings&, int)> setter) {
        bindings_.push_back({
            field,
            [combo, getter](const Settings& s) {
                combo->setCurrentIndex(qBound(0, getter(s.general), combo->count() - 1));
            },
            [combo, setter](Settings& s) {
                setter(s.general, combo->currentIndex());
            },
            [this, combo, field] {
                connect(combo, &QComboBox::currentIndexChanged, this,
                    [this, field](int) { emitChange(field); });
            }
        });
    };

    // helper: double + QSlider + QLineEdit
    auto addDouble = [this](QSlider* slider, QLineEdit* edit, SettingsField field,
                            double SnapSettings::* member) {
        bindings_.push_back({
            field,
            [slider, edit, member](const Settings& s) {
                const int v = qBound(0, qRound(s.snap.*member * kSliderScale), kSliderMax);
                slider->setValue(v);
                edit->setText(formatStep(v / double(kSliderScale)));
            },
            [slider, member](Settings& s) {
                s.snap.*member = slider->value() / double(kSliderScale);
            },
            [this, slider, edit, field] {
                connect(slider, &QSlider::valueChanged, this,
                    [this, edit, field](int value) {
                        const QSignalBlocker blocker(edit);
                        edit->setText(formatStep(value / double(kSliderScale)));
                        emitChange(field);
                    });
                connect(edit, &QLineEdit::textEdited, this,
                    [this, slider, field](const QString& text) {
                        bool ok = false;
                        const double v = text.toDouble(&ok);
                        if (!ok || v < 0.0) return;
                        const QSignalBlocker blocker(slider);
                        slider->setValue(qBound(0, int(v * kSliderScale), kSliderMax));
                        emitChange(field);
                    });
            }
        });
    };

    // SNAP: bools
    addSnapBool(gridCheck_,            SettingsField::SnapGridEnabled,            &SnapSettings::gridEnabled);
    addSnapBool(snapCheck_,            SettingsField::SnapEnabled,                &SnapSettings::snapEnabled);
    addSnapBool(autoConstraintsCheck_, SettingsField::SnapAutoConstraintsEnabled, &SnapSettings::autoConstraintsEnabled,
        [this](bool checked) { updateConstraintAvailability(checked); });
    addSnapBool(coincidentCheck_,      SettingsField::SnapCoincidentEnabled,      &SnapSettings::coincidentEnabled);
    addSnapBool(parallelCheck_,        SettingsField::SnapParallelEnabled,        &SnapSettings::parallelEnabled);
    addSnapBool(perpendicularCheck_,   SettingsField::SnapPerpendicularEnabled,   &SnapSettings::perpendicularEnabled);
    addSnapBool(tangentCheck_,         SettingsField::SnapTangentEnabled,         &SnapSettings::tangentEnabled);
    addSnapBool(horizontalCheck_,      SettingsField::SnapHorizontalEnabled,      &SnapSettings::horizontalEnabled);
    addSnapBool(verticalCheck_,        SettingsField::SnapVerticalEnabled,        &SnapSettings::verticalEnabled);
    addSnapBool(raysCheck_,            SettingsField::SnapRaysEnabled,            &SnapSettings::raysEnabled);

    //  GENERAL
    addGeneralBool(notificationsCheck_, SettingsField::GeneralNotificationsEnabled,
                   &GeneralSettings::notificationsEnabled);

    addGeneralEnum(languageCombo_, SettingsField::GeneralLanguage,
        [](const GeneralSettings& g) { return static_cast<int>(g.language); },
        [](GeneralSettings& g, int i) { g.language = static_cast<LanguageType>(i); });

    addGeneralEnum(solverCombo_, SettingsField::GeneralSolver,
        [](const GeneralSettings& g) { return static_cast<int>(g.solver); },
        [](GeneralSettings& g, int i) { g.solver = static_cast<SolverType>(i); });

    //SNAP: doubles
    addDouble(gridStepSlider_, gridStepEdit_, SettingsField::SnapGridStep, &SnapSettings::gridStep);
    addDouble(snapStepSlider_, snapStepEdit_, SettingsField::SnapStep,     &SnapSettings::snapStep);
}



void UI::SettingsWidget::wireSignals() {
    buildBindings();
    for (const auto& b : bindings_) {b.wire();}
    updateConstraintAvailability(autoConstraintsCheck_->isChecked());
}


void UI::SettingsWidget::translate() const {
    titleLabel_->setText(tr("Settings"));
    closeButton_->setToolTip(tr("Close"));
    generalButton_->setText(tr("General"));
    snapButton_->setText(tr("Snap"));
    languageLabel_->setText(tr("Language:"));
    notificationsCheck_->setText(tr("Show notifications"));
    solverLabel_->setText(tr("Solver:"));
    gridCheck_->setText(tr("Show grid"));
    gridStepLabel_->setText(tr("Grid step:"));
    snapCheck_->setText(tr("Enable snapping"));
    snapStepLabel_->setText(tr("Snap step:"));
    autoConstraintsCheck_->setText(tr("Auto constraints"));
    coincidentCheck_->setText(tr("Coincident"));
    parallelCheck_->setText(tr("Parallel"));
    perpendicularCheck_->setText(tr("Perpendicular"));
    tangentCheck_->setText(tr("Tangent"));
    horizontalCheck_->setText(tr("Horizontal"));
    verticalCheck_->setText(tr("Vertical"));
    raysCheck_->setText(tr("Rays"));
    languageCombo_->setItemText(0, tr("English"));
    languageCombo_->setItemText(1, tr("Russian"));
    languageCombo_->setItemText(2, tr("Belarusian"));
    solverCombo_->setItemText(0, tr("ML"));
    solverCombo_->setItemText(1, tr("LM"));
    solverCombo_->setItemText(2, tr("DOGLEG"));
    solverCombo_->setItemText(3, tr("NG"));
}


void UI::SettingsWidget::showPage(int index) {
    pages_->setCurrentIndex(index);
    generalButton_->setChecked(index == 0);
    snapButton_->setChecked(index == 1);
}
