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

QFrame* makeSeparator(Qt::Orientation orientation, QWidget* parent) {
    auto* line = new QFrame(parent);
    line->setObjectName("SettingsSeparator");
    line->setFrameShape(orientation == Qt::Vertical ? QFrame::VLine : QFrame::HLine);
    line->setFrameShadow(QFrame::Plain);
    return line;
}
}

UI::SettingsWidget::SettingsWidget(QWidget* parent)
    : QWidget(parent), layout_(new QVBoxLayout(this)) {
    setFixedSize(560, 390);
    setWindowFlags(Qt::FramelessWindowHint | Qt::Dialog);
    setAttribute(Qt::WA_StyledBackground, true);
    setObjectName(QStringLiteral("SettingsWidget"));
    // Match the dark palette and blue accent.
    setStyleSheet(R"qss(
        #SettingsWidget { background: #494850; color: #D8D8F6; border: 1px solid #5A5963; border-radius: 9px; }
        #SettingsTitle { color: #E1E1F5; font-size: 15px; font-weight: 600; }
        #SettingsPage, #SettingsPageContent, #SettingsPages { background: transparent; color: #D8D8F6; }
        #SettingsNavigationButton { background: transparent; color: #BFC0D8; border: 1px solid transparent; border-radius: 6px; padding: 8px 12px; text-align: left; }
        #SettingsNavigationButton:hover { background: #55545E; color: #E4E5FA; }
        #SettingsNavigationButton:checked { background: #3F526B; color: #E5EDFF; border: 1px solid #587BA8; }
        #SettingsCloseButton { background: transparent; border: none; border-radius: 6px; }
        #SettingsCloseButton:hover { background: #62545A; color: #FFFFFF; }
        QLabel { color: #D0D0E7; }
        #SettingsSectionTitle { color: #E1E1F5; font-weight: 600; padding-top: 5px; }
        #SettingsCombo, #SettingsLineEdit { background: #3F3E46; color: #D8D8F6; border: 1px solid #62616D; border-radius: 5px; padding: 5px 8px; selection-background-color: #477DB8; min-height: 22px; }
        #SettingsCombo:hover, #SettingsLineEdit:hover { border-color: #779BC8; }
        #SettingsCombo:focus, #SettingsLineEdit:focus { border: 1px solid #5597E5; }
        #SettingsCombo QAbstractItemView { background: #3F3E46; color: #D8D8F6; selection-background-color: #466B91; border: 1px solid #62616D; }
        #SettingsCheckBox { color: #D0D0E7; spacing: 8px; }
        #SettingsCheckBox::indicator { width: 14px; height: 14px; border: 1px solid #777786; border-radius: 3px; background: #3F3E46; }
        #SettingsCheckBox::indicator:checked { background: #4F8FD8; border-color: #70A9E8; }
        #SettingsSeparator { color: #62616D; }
        #SettingsScrollArea, #SettingsScrollArea > QWidget > QWidget { background: transparent; }
        QSlider::groove:horizontal { height: 4px; background: #666570; border-radius: 2px; }
        QSlider::sub-page:horizontal { background: #5597E5; border-radius: 2px; }
        QSlider::handle:horizontal { width: 13px; margin: -5px 0; border-radius: 6px; background: #D8D8F6; border: 1px solid #5597E5; }
        QScrollBar:vertical { width: 7px; background: transparent; margin: 0; }
        QScrollBar::handle:vertical { background: #777682; border-radius: 3px; min-height: 22px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
    )qss");
    layout_->setContentsMargins(18, 14, 18, 18);
    layout_->setSpacing(14);

    auto* header = new QHBoxLayout;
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

    auto* content = new QHBoxLayout;
    content->setSpacing(16);
    auto* navigation = new QVBoxLayout;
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
    auto* generalLayout = new QVBoxLayout(generalPage_);
    generalLayout->setContentsMargins(8, 8, 8, 8);
    generalLayout->setSpacing(18);
    languageLabel_ = new QLabel(generalPage_);
    languageCombo_ = new QComboBox(generalPage_);
    languageCombo_->setObjectName("SettingsCombo");
    languageCombo_->addItems({tr("English"), tr("Russian"), tr("Belarusian")});
    auto* languageRow = new QHBoxLayout;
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
    auto* solverRow = new QHBoxLayout;
    solverRow->addWidget(solverLabel_);
    solverRow->addStretch();
    solverRow->addWidget(solverCombo_);
    generalLayout->addLayout(solverRow);
    generalLayout->addStretch();

    // Snap page: scrollable controls for compact windows.
    auto* snapLayout = new QVBoxLayout(snapPage_);
    snapLayout->setContentsMargins(0, 0, 0, 0);
    auto* snapScroll = new QScrollArea(snapPage_);
    snapScroll->setObjectName("SettingsScrollArea");
    snapScroll->setWidgetResizable(true);
    snapScroll->setFrameShape(QFrame::NoFrame);
    snapScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto* snapContent = new QWidget(snapScroll);
    snapContent->setObjectName("SettingsPageContent");
    auto* snapContentLayout = new QVBoxLayout(snapContent);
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
    auto* gridRow = new QHBoxLayout;
    gridStepLabel_ = new QLabel(snapContent);
    gridStepEdit_ = new QLineEdit(snapContent);
    gridStepEdit_->setObjectName("SettingsLineEdit");
    auto* gridValidator = new QDoubleValidator(0.0, kSliderMax / double(kSliderScale), 2, gridStepEdit_);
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
    auto* snapRow = new QHBoxLayout;
    snapStepLabel_ = new QLabel(snapContent);
    snapStepEdit_ = new QLineEdit(snapContent);
    snapStepEdit_->setObjectName("SettingsLineEdit");
    auto* snapValidator = new QDoubleValidator(0.0, kSliderMax / double(kSliderScale), 2, snapStepEdit_);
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

    auto* constraintsTitle = new QLabel(tr("Automatic constraints"), snapContent);
    constraintsTitle->setObjectName("SettingsSectionTitle");
    snapContentLayout->addWidget(constraintsTitle);
    auto* constraintsGrid = new QHBoxLayout;
    auto* leftColumn = new QVBoxLayout;
    auto* rightColumn = new QVBoxLayout;
    coincidentCheck_ = new QCheckBox(snapContent);
    parallelCheck_ = new QCheckBox(snapContent);
    perpendicularCheck_ = new QCheckBox(snapContent);
    tangentCheck_ = new QCheckBox(snapContent);
    horizontalCheck_ = new QCheckBox(snapContent);
    verticalCheck_ = new QCheckBox(snapContent);
    raysCheck_ = new QCheckBox(snapContent);
    const QList<QCheckBox*> checks{coincidentCheck_, parallelCheck_, perpendicularCheck_,
        tangentCheck_, horizontalCheck_, verticalCheck_, raysCheck_};
    for (auto* check : checks) {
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

void UI::SettingsWidget::applyTestValues(const double gridStep, const double snapStep, const int solverIndex,
                                         const bool gridEnabled, const bool snapEnabled, const bool notificationsEnabled) {
    const QSignalBlocker b1(gridCheck_), b2(snapCheck_), b3(notificationsCheck_), b4(gridStepSlider_),
            b5(snapStepSlider_), b6(gridStepEdit_), b7(snapStepEdit_), b8(solverCombo_);
    gridCheck_->setChecked(gridEnabled);
    snapCheck_->setChecked(snapEnabled);
    notificationsCheck_->setChecked(notificationsEnabled);
    const int gridValue = qBound(0, qRound(gridStep * kSliderScale), kSliderMax);
    const int snapValue = qBound(0, qRound(snapStep * kSliderScale), kSliderMax);
    gridStepSlider_->setValue(gridValue);
    snapStepSlider_->setValue(snapValue);
    gridStepEdit_->setText(formatStep(gridValue / double(kSliderScale)));
    snapStepEdit_->setText(formatStep(snapValue / double(kSliderScale)));
    solverCombo_->setCurrentIndex(qBound(0, solverIndex, solverCombo_->count() - 1));
    emit settingsChanged();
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

void UI::SettingsWidget::changeEvent(QEvent* event) {
    if (event && event->type() == QEvent::LanguageChange) {
        translate();
    }
    QWidget::changeEvent(event);
}

void UI::SettingsWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }

    QWidget* clicked = childAt(event->pos());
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
void UI::SettingsWidget::mouseMoveEvent(QMouseEvent* event) {
    if (dragging_ && (event->buttons() & Qt::LeftButton)) {
        move(event->globalPosition().toPoint() - dragOffset_);
        event->accept();
        return;
    }
    QWidget::mouseMoveEvent(event);
}
void UI::SettingsWidget::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        dragging_ = false;
    }
    QWidget::mouseReleaseEvent(event);
}
void UI::SettingsWidget::wireSignals() {
    const QList<QCheckBox*> checks{gridCheck_, snapCheck_, notificationsCheck_, autoConstraintsCheck_,
        coincidentCheck_, parallelCheck_, perpendicularCheck_, tangentCheck_,
        horizontalCheck_, verticalCheck_, raysCheck_};
    for (auto* check : checks) {
        connect(check, &QCheckBox::toggled, this, &SettingsWidget::settingsChanged);
    }
    const auto updateConstraintAvailability = [this](bool enabled) {
        for (auto* check : {coincidentCheck_, parallelCheck_, perpendicularCheck_, tangentCheck_,
                 horizontalCheck_, verticalCheck_, raysCheck_}) {
            check->setEnabled(enabled);
        }
    };
    connect(autoConstraintsCheck_, &QCheckBox::toggled, this, updateConstraintAvailability);
    updateConstraintAvailability(autoConstraintsCheck_->isChecked());
    connect(languageCombo_, &QComboBox::currentIndexChanged, this, [this](int) { emit settingsChanged(); });
    connect(solverCombo_, &QComboBox::currentIndexChanged, this, [this](int) { emit settingsChanged(); });
    connect(gridStepSlider_, &QSlider::valueChanged, this, [this](int value) {
        const QSignalBlocker blocker(gridStepEdit_);
        gridStepEdit_->setText(formatStep(value / double(kSliderScale)));
        commitGridStep(value / double(kSliderScale));
    });
    connect(snapStepSlider_, &QSlider::valueChanged, this, [this](int value) {
        const QSignalBlocker blocker(snapStepEdit_);
        snapStepEdit_->setText(formatStep(value / double(kSliderScale)));
        commitSnapStep(value / double(kSliderScale));
    });
    connect(gridStepEdit_, &QLineEdit::textEdited, this, [this](const QString& text) {
        bool ok = false;
        const double value = text.toDouble(&ok);
        if (!ok || value < 0.0) {
            return;
        }
        const QSignalBlocker blocker(gridStepSlider_);
        gridStepSlider_->setValue(qBound(0, int(value * kSliderScale), kSliderMax));
        commitGridStep(value);
    });
    connect(snapStepEdit_, &QLineEdit::textEdited, this, [this](const QString& text) {
        bool ok = false;
        const double value = text.toDouble(&ok);
        if (!ok || value < 0.0) {
            return;
        }
        const QSignalBlocker blocker(snapStepSlider_);
        snapStepSlider_->setValue(qBound(0, int(value * kSliderScale), kSliderMax));
        commitSnapStep(value);
    });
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

void UI::SettingsWidget::commitGridStep(double) { emit settingsChanged(); }

void UI::SettingsWidget::commitSnapStep(double) { emit settingsChanged(); }

void UI::SettingsWidget::showPage(int index) {
    pages_->setCurrentIndex(index);
    generalButton_->setChecked(index == 0);
    snapButton_->setChecked(index == 1);
}
