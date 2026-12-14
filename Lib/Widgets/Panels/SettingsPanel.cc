#include "SettingsPanel.h"

#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics.h"
#include "../../Controls/ToolButton.h"
#include "../../Controls/WidgetName.h"
#include "../../Diagnostics/ApplicationLogger.h"
#include "../../Localization/TranslationManager.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSlider>
#include <QStandardPaths>
#include <QStackedWidget>
#include <QVBoxLayout>

#include <utility>

namespace {
    namespace Metrics = UI::Metrics;

    constexpr int STEP_SCALE = 10;

    QScrollArea *makeScrollArea(QWidget *parent) {
        auto *scrollArea = new QScrollArea(parent);
        scrollArea->setFrameShape(QFrame::NoFrame);
        scrollArea->setWidgetResizable(true);
        scrollArea->setAutoFillBackground(false);
        scrollArea->viewport()->setAutoFillBackground(false);
        return scrollArea;
    }

    QWidget *makeScrollContent(QScrollArea *scrollArea, QVBoxLayout **layout) {
        auto *content = new QWidget(scrollArea);
        *layout = new QVBoxLayout(content);
        (*layout)->setContentsMargins(Metrics::ITEM_SPACING, Metrics::ITEM_SPACING,
                                       Metrics::ITEM_SPACING, Metrics::ITEM_SPACING);
        (*layout)->setSpacing(Metrics::ITEM_SPACING);
        scrollArea->setWidget(content);
        content->setAutoFillBackground(false);
        return content;
    }

    QLabel *makeTranslatedLabel(const UI::TextId textId, QWidget *parent) {
        auto *label = new QLabel(parent);
        UI::TranslationManager::instance().registerLabel(*label, textId);
        return label;
    }

    void setComboData(QComboBox *combo, const int data) {
        if (!combo) {
            return;
        }
        const QSignalBlocker blocker(combo);
        const int index = combo->findData(data);
        if (index >= 0) {
            combo->setCurrentIndex(index);
        }
    }

}

UI::SettingsPanel::SettingsPanel(QWidget *parent)
    : BaseFramelessPanel(TextId::EditorSettingsTooltip, parent) {
    setWidgetName(*this, WidgetName::SettingsPanel);
    resize(Metrics::SETTINGS_PANEL_WIDTH, Metrics::SETTINGS_PANEL_HEIGHT);

    auto *columnsLayout = new QHBoxLayout;
    columnsLayout->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                     Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    columnsLayout->setSpacing(Metrics::ITEM_SPACING);
    centralLayout()->addLayout(columnsLayout);

    auto *categoriesScrollArea = makeScrollArea(this);
    setWidgetName(*categoriesScrollArea, WidgetName::SettingsCategories);
    categoriesScrollArea->setMinimumWidth(Metrics::SETTINGS_CATEGORY_MINIMUM_WIDTH);
    columnsLayout->addWidget(categoriesScrollArea, 0);

    QVBoxLayout *categoriesLayout = nullptr;
    makeScrollContent(categoriesScrollArea, &categoriesLayout);
    auto *categoryButtonsGroup = new QButtonGroup(this);
    categoryButtonsGroup->setExclusive(true);

    auto *columnSeparator = new QFrame(this);
    columnSeparator->setFrameShape(QFrame::VLine);
    columnSeparator->setFrameShadow(QFrame::Plain);
    columnSeparator->setFixedWidth(Metrics::SETTINGS_SEPARATOR_WIDTH);
    columnSeparator->setProperty("uiSettingsSeparator", true);
    columnsLayout->addWidget(columnSeparator);

    auto *informationScrollArea = makeScrollArea(this);
    setWidgetName(*informationScrollArea, WidgetName::SettingsInformation);
    columnsLayout->addWidget(informationScrollArea, 1);

    QVBoxLayout *informationLayout = nullptr;
    makeScrollContent(informationScrollArea, &informationLayout);
    informationTitle_ = new QLabel;
    informationTitle_->setFont(AppTheme::font(TypographyRole::SectionTitle));
    TranslationManager::instance().registerLabel(*informationTitle_, TextId::SettingsGeneralCategory);
    informationLayout->addWidget(informationTitle_);

    settingsPages_ = new QStackedWidget(informationScrollArea);
    setWidgetName(*settingsPages_, WidgetName::SettingsContentStack);
    informationLayout->addWidget(settingsPages_, 1);

    QWidget *generalPage = createGeneralSettingsPage();
    QWidget *snapPage = createSnapSettingsPage();
    settingsPages_->addWidget(generalPage);
    settingsPages_->addWidget(snapPage);
    settingsPages_->setCurrentWidget(generalPage);

    QPushButton *generalButton = addCategoryButton(TextId::SettingsGeneralCategory,
                                                   WidgetName::SettingsGeneralCategoryButton,
                                                   SettingsCategory::General,
                                                   categoryButtonsGroup, categoriesLayout);
    addCategoryButton(TextId::SettingsSnapCategory, WidgetName::SettingsSnapCategoryButton,
                      SettingsCategory::Snap, categoryButtonsGroup, categoriesLayout);
    categoriesLayout->addStretch(1);
    generalButton->setChecked(true);
    setSettings(settingsData_);
}

UI::SettingsData UI::SettingsPanel::getSettings() const {
    return settingsData_;
}

void UI::SettingsPanel::setSettings(const SettingsData& settings) {
    settingsData_ = settings;
    if (scriptsPathLabel_) {
        scriptsPathLabel_->setText(settingsData_.defaultScriptsDirectory());
        scriptsPathLabel_->setToolTip(settingsData_.defaultScriptsDirectory());
    }
    if (projectsPathLabel_) {
        projectsPathLabel_->setText(settingsData_.defaultProjectsDirectory());
        projectsPathLabel_->setToolTip(settingsData_.defaultProjectsDirectory());
    }

    for (const auto& [field, control] : std::as_const(flags_).asKeyValueRange()) {
        const QSignalBlocker blocker(control.button);
        const bool enabled = settings.value(field).toBool();
        control.button->setChecked(enabled);
        if (control.dependent) {
            control.dependent->setEnabled(enabled);
        }
    }
    if (constraintSettings_) {
        constraintSettings_->setEnabled(settings.snapEnabled());
    }
    for (const auto& [field, control] : std::as_const(steps_).asKeyValueRange()) {
        const QSignalBlocker blockSlider(control.slider);
        const QSignalBlocker blockInput(control.input);
        const double value = settings.value(field).toDouble();
        control.slider->setValue(qRound(value * STEP_SCALE));
        control.input->setValue(value);
    }
    setComboData(solverCombo_, static_cast<int>(settings.solver()));
    setComboData(languageCombo_, static_cast<int>(settings.language()));
    setComboData(themeCombo_, static_cast<int>(settings.theme()));
}

QCheckBox *UI::SettingsPanel::createFlag(const SettingsField field, const WidgetName name,
                                        const TextId text, QWidget *parent, QWidget *dependent) {
    auto *button = new QCheckBox(parent);
    setWidgetName(*button, name);
    button->setProperty("uiSettingsCheckBox", true);
    TranslationManager::instance().registerButtonText(*button, text);
    flags_.insert(field, {button, dependent});
    connect(button, &QCheckBox::toggled, this, [this, field, dependent](const bool enabled) {
        if (!settingsData_.setFlag(field, enabled)) {
            return;
        }
        if (dependent) {
            dependent->setEnabled(enabled);
        }
        commitChange(field);
    });
    return button;
}

QPushButton *UI::SettingsPanel::addCategoryButton(const TextId textId, const WidgetName widgetName,
                                                  const SettingsCategory category, QButtonGroup *group,
                                                  QVBoxLayout *layout) {
    auto *button = new QPushButton;
    setWidgetName(*button, widgetName);
    button->setProperty("uiSettingsCategoryButton", true);
    button->setMinimumHeight(Metrics::SETTINGS_CATEGORY_BUTTON_MINIMUM_HEIGHT);
    button->setCheckable(true);
    button->setFlat(true);
    button->setFocusPolicy(Qt::NoFocus);
    button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    TranslationManager::instance().registerButtonText(*button, textId);
    group->addButton(button);
    layout->addWidget(button);
    connect(button, &QPushButton::clicked, this, [this, textId, category]() {
        TranslationManager::instance().registerLabel(*informationTitle_, textId);
        settingsPages_->setCurrentIndex(category == SettingsCategory::General ? 0 : 1);
    });
    return button;
}

QWidget *UI::SettingsPanel::createGeneralSettingsPage() {
    auto *page = new QWidget;
    setWidgetName(*page, WidgetName::SettingsGeneralPage);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(Metrics::ITEM_SPACING, Metrics::ITEM_SPACING,
                                   Metrics::ITEM_SPACING, Metrics::ITEM_SPACING);
    layout->setSpacing(Metrics::SETTINGS_SECTION_SPACING);

    const auto addDirectoryField = [this, layout, page](const SettingsField field, const TextId titleId,
                                                         const WidgetName titleName, const WidgetName pathName,
                                                         const WidgetName buttonName, const ButtonName iconButtonName) {
        auto *title = makeTranslatedLabel(titleId, page);
        setWidgetName(*title, titleName);
        title->setFont(AppTheme::font(TypographyRole::Body));
        layout->addWidget(title);

        auto *row = new QHBoxLayout;
        row->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                Metrics::ZERO_INSET, Metrics::ZERO_INSET);
        row->setSpacing(Metrics::ITEM_SPACING);

        auto *pathLabel = new QLabel(page);
        pathLabel->setTextFormat(Qt::PlainText);
        setWidgetName(*pathLabel, pathName);
        pathLabel->setWordWrap(true);
        pathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        row->addWidget(pathLabel, 1);

        auto *openDirectoryButton = new ToolButton(iconButtonName, page);
        setWidgetName(*openDirectoryButton, buttonName);
        openDirectoryButton->setIconSize(QSize(Metrics::SETTINGS_PATH_ICON_SIZE, Metrics::SETTINGS_PATH_ICON_SIZE));
        openDirectoryButton->setFixedSize(Metrics::SETTINGS_PATH_BUTTON_SIZE,
                                          Metrics::SETTINGS_PATH_BUTTON_SIZE);
        openDirectoryButton->setAccessibleName(TranslationManager::translatedText(TextId::SettingsSelectDirectory));
        row->addWidget(openDirectoryButton, 0, Qt::AlignTop);
        connect(openDirectoryButton, &QToolButton::clicked, this, [this, pathLabel, field] {
            browseForDirectory(field, pathLabel);
        });
        layout->addLayout(row);
        return pathLabel;
    };

    scriptsPathLabel_ = addDirectoryField(
        SettingsField::DefaultScriptsDirectory, TextId::SettingsDefaultScriptsDirectory,
        WidgetName::SettingsScriptsDirectoryTitle, WidgetName::SettingsScriptsPathLabel,
        WidgetName::SettingsScriptsDirectoryButton, ButtonName::SettingsScriptsDirectory);
    projectsPathLabel_ = addDirectoryField(
        SettingsField::DefaultProjectsDirectory, TextId::SettingsDefaultProjectsDirectory,
        WidgetName::SettingsProjectsDirectoryTitle, WidgetName::SettingsProjectsPathLabel,
        WidgetName::SettingsProjectsDirectoryButton, ButtonName::SettingsProjectsDirectory);

    layout->addWidget(createFlag(SettingsField::NotificationsEnabled, WidgetName::SettingsNotificationsCheckBox,
                                 TextId::SettingsNotifications, page));
    layout->addWidget(createFlag(SettingsField::HideConstraintRendering,
                                 WidgetName::SettingsHideConstraintRenderingCheckBox,
                                 TextId::SettingsHideConstraintRendering, page));

    auto *form = new QFormLayout;
    form->setContentsMargins(Metrics::ZERO_INSET, Metrics::SETTINGS_FORM_TOP_INSET,
                             Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    form->setHorizontalSpacing(Metrics::SETTINGS_FORM_HORIZONTAL_SPACING);
    form->setVerticalSpacing(Metrics::SETTINGS_FORM_VERTICAL_SPACING);
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    const auto addCombo = [this, form, page]<typename Value>(
        const SettingsField field, const TextId text, const WidgetName labelName,
        const WidgetName comboName, void (SettingsData::*setter)(Value)) {
        auto *label = makeTranslatedLabel(text, page);
        setWidgetName(*label, labelName);
        auto *combo = new QComboBox(page);
        setWidgetName(*combo, comboName);
        combo->setProperty("uiSettingsInput", true);
        form->addRow(label, combo);
        connect(combo, &QComboBox::currentIndexChanged, this, [this, combo, setter, field](const int index) {
            if (index < 0 || !combo->currentData().isValid()) {
                return;
            }
            const int value = combo->currentData().toInt();
            if (settingsData_.value(field).toInt() != value) {
                (settingsData_.*setter)(static_cast<Value>(value));
                commitChange(field);
            }
        });
        return combo;
    };
    const auto addChoice = [](QComboBox *combo, const auto value, const TextId text) {
        combo->addItem(QString(), static_cast<int>(value));
        TranslationManager::instance().registerComboBoxItem(*combo, combo->count() - 1, text);
    };

    solverCombo_ = addCombo(SettingsField::Solver, TextId::SettingsSolver, WidgetName::SettingsSolverLabel,
                            WidgetName::SettingsSolverCombo, &SettingsData::setSolver);
    const QSignalBlocker blockSolver(solverCombo_);
    solverCombo_->addItem(QStringLiteral("ML"), static_cast<int>(SolverAlgorithm::ML));
    solverCombo_->addItem(QStringLiteral("LM"), static_cast<int>(SolverAlgorithm::LM));
    solverCombo_->addItem(QStringLiteral("DogLeg"), static_cast<int>(SolverAlgorithm::DogLeg));
    addChoice(solverCombo_, SolverAlgorithm::Newton, TextId::SolverNewton);
    addChoice(solverCombo_, SolverAlgorithm::NewtonGauss, TextId::SolverNewtonGauss);

    languageCombo_ = addCombo(SettingsField::Language, TextId::SettingsLanguage,
                              WidgetName::SettingsLanguageLabel, WidgetName::SettingsLanguageCombo,
                              &SettingsData::setLanguage);
    const QSignalBlocker blockLanguage(languageCombo_);
    languageCombo_->addItem(QStringLiteral("Русский"), static_cast<int>(UiLanguage::Russian));
    languageCombo_->addItem(QStringLiteral("Беларуская"), static_cast<int>(UiLanguage::Belarusian));
    languageCombo_->addItem(QStringLiteral("English"), static_cast<int>(UiLanguage::English));

    themeCombo_ = addCombo(SettingsField::Theme, TextId::SettingsTheme, WidgetName::SettingsThemeLabel,
                           WidgetName::SettingsThemeCombo, &SettingsData::setTheme);
    const QSignalBlocker blockTheme(themeCombo_);
    addChoice(themeCombo_, ThemeVariant::Main, TextId::SettingsThemeMain);
    addChoice(themeCombo_, ThemeVariant::Dark, TextId::SettingsThemeDark);
    addChoice(themeCombo_, ThemeVariant::Light, TextId::SettingsThemeLight);
    layout->addLayout(form);
    layout->addStretch(1);
    return page;
}

QWidget *UI::SettingsPanel::createSnapSettingsPage() {
    auto *page = new QWidget;
    setWidgetName(*page, WidgetName::SettingsSnapPage);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(Metrics::ITEM_SPACING, Metrics::ITEM_SPACING,
                                   Metrics::ITEM_SPACING, Metrics::ITEM_SPACING);
    layout->setSpacing(Metrics::SETTINGS_SECTION_SPACING);

    const auto addStep = [this, page, layout](const SettingsField toggleField,
                                               const SettingsField stepField, const TextId toggleText,
                                               const TextId stepText, const WidgetName checkName,
                                               const WidgetName labelName, const WidgetName controlsName,
                                               const WidgetName sliderName, const WidgetName inputName) {
        auto *controls = new QWidget(page);
        setWidgetName(*controls, controlsName);
        layout->addWidget(createFlag(toggleField, checkName, toggleText, page, controls));

        auto *row = new QHBoxLayout(controls);
        row->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                Metrics::ZERO_INSET, Metrics::ZERO_INSET);
        row->setSpacing(Metrics::ITEM_SPACING);
        auto *slider = new QSlider(Qt::Horizontal, controls);
        setWidgetName(*slider, sliderName);
        slider->setProperty("uiSettingsSlider", true);
        slider->setMinimumHeight(Metrics::SETTINGS_SLIDER_MINIMUM_HEIGHT);
        slider->setRange(qRound(SettingsData::MINIMUM_STEP * STEP_SCALE),
                         qRound(SettingsData::MAXIMUM_STEP * STEP_SCALE));
        row->addWidget(slider, 1);
        auto *input = new QDoubleSpinBox(controls);
        setWidgetName(*input, inputName);
        input->setProperty("uiSettingsInput", true);
        input->setDecimals(1);
        input->setRange(SettingsData::MINIMUM_STEP, SettingsData::MAXIMUM_STEP);
        input->setSingleStep(1.0 / STEP_SCALE);
        input->setFixedWidth(Metrics::SETTINGS_NUMERIC_INPUT_WIDTH);
        row->addWidget(input);
        steps_.insert(stepField, {slider, input});

        connect(slider, &QSlider::valueChanged, input, [input](const int value) {
            input->setValue(static_cast<double>(value) / STEP_SCALE);
        });
        connect(input, &QDoubleSpinBox::valueChanged, this, [this, slider, stepField](const double value) {
            slider->setValue(qRound(value * STEP_SCALE));
            if (stepField == SettingsField::GridStep) {
                settingsData_.setGridStep(value);
            } else {
                settingsData_.setSnapStep(value);
            }
            commitChange(stepField);
        });

        auto *form = new QFormLayout;
        form->setContentsMargins(Metrics::SETTINGS_NESTED_LEFT_INSET, Metrics::ZERO_INSET,
                                 Metrics::ZERO_INSET, Metrics::SETTINGS_FORM_BOTTOM_INSET);
        form->setHorizontalSpacing(Metrics::SETTINGS_FORM_HORIZONTAL_SPACING);
        auto *label = makeTranslatedLabel(stepText, page);
        setWidgetName(*label, labelName);
        form->addRow(label, controls);
        layout->addLayout(form);
    };

    addStep(SettingsField::GridEnabled, SettingsField::GridStep, TextId::SettingsGrid,
            TextId::SettingsGridStep, WidgetName::SettingsGridCheckBox, WidgetName::SettingsGridStepLabel,
            WidgetName::SettingsGridStepControls, WidgetName::SettingsGridStepSlider, WidgetName::SettingsGridStepInput);
    addStep(SettingsField::SnapEnabled, SettingsField::SnapStep, TextId::SettingsSnap,
            TextId::SettingsSnapStep, WidgetName::SettingsSnapCheckBox, WidgetName::SettingsSnapStepLabel,
            WidgetName::SettingsSnapStepControls, WidgetName::SettingsSnapStepSlider, WidgetName::SettingsSnapStepInput);

    constraintSettings_ = new QWidget(page);
    setWidgetName(*constraintSettings_, WidgetName::SettingsConstraintControls);
    auto *constraintSettingsLayout = new QVBoxLayout(constraintSettings_);
    constraintSettingsLayout->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                                 Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    constraintSettingsLayout->setSpacing(Metrics::ITEM_SPACING);
    constraintSettingsLayout->addWidget(createFlag(
        SettingsField::AutomaticConstraintsEnabled, WidgetName::SettingsAutoConstraintsCheckBox,
        TextId::SettingsAutoConstraints, constraintSettings_));

    auto *constraintOptions = new QWidget(constraintSettings_);
    auto *constraintsLayout = new QGridLayout(constraintOptions);
    constraintsLayout->setContentsMargins(Metrics::SETTINGS_NESTED_LEFT_INSET, Metrics::ZERO_INSET,
                                          Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    constraintsLayout->setHorizontalSpacing(Metrics::SETTINGS_CONSTRAINT_COLUMN_SPACING);
    constraintsLayout->setVerticalSpacing(Metrics::ITEM_SPACING);
    const auto addConstraint = [this, constraintOptions, constraintsLayout](
        const TextId textId, const WidgetName name, const SettingsField field, const int row, const int column) {
        constraintsLayout->addWidget(createFlag(field, name, textId, constraintOptions), row, column);
    };
    addConstraint(TextId::SettingsCoincident, WidgetName::SettingsCoincidentCheckBox,
                  SettingsField::CoincidentEnabled, 0, 0);
    addConstraint(TextId::SettingsRays, WidgetName::SettingsRaysCheckBox,
                  SettingsField::RaysEnabled, 0, 1);
    addConstraint(TextId::SettingsParallel, WidgetName::SettingsParallelCheckBox,
                  SettingsField::ParallelEnabled, 1, 0);
    addConstraint(TextId::SettingsPerpendicular, WidgetName::SettingsPerpendicularCheckBox,
                  SettingsField::PerpendicularEnabled, 1, 1);
    constexpr int TANGENT_CONSTRAINT_ROW = 2;
    addConstraint(TextId::SettingsTangent, WidgetName::SettingsTangentCheckBox,
                  SettingsField::TangentEnabled, TANGENT_CONSTRAINT_ROW, 0);
    constraintSettingsLayout->addWidget(constraintOptions);
    layout->addWidget(constraintSettings_);

    const auto snapCheckBox = flags_.value(SettingsField::SnapEnabled).button;
    connect(snapCheckBox, &QCheckBox::toggled, constraintSettings_, &QWidget::setEnabled);
    layout->addStretch(1);
    return page;
}

void UI::SettingsPanel::browseForDirectory(const SettingsField field, QLabel *pathLabel) {
    if (!pathLabel) {
        return;
    }
    QString currentPath = pathLabel->text();
    if (!QDir(currentPath).exists()) {
        currentPath = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        if (currentPath.isEmpty()) {
            currentPath = QDir::homePath();
        }
    }
    const QString selectedPath = QFileDialog::getExistingDirectory(
        this, TranslationManager::translatedText(TextId::SettingsSelectDirectory), currentPath,
        QFileDialog::ShowDirsOnly | QFileDialog::DontUseNativeDialog);
    if (selectedPath.isEmpty()) {
        return;
    }

    const QString normalizedPath = QDir::cleanPath(selectedPath);
    pathLabel->setText(normalizedPath);
    pathLabel->setToolTip(normalizedPath);
    if (field == SettingsField::DefaultScriptsDirectory) {
        settingsData_.setDefaultScriptsDirectory(normalizedPath);
    } else if (field == SettingsField::DefaultProjectsDirectory) {
        settingsData_.setDefaultProjectsDirectory(normalizedPath);
    } else {
        return;
    }
    commitChange(field);
}

void UI::SettingsPanel::commitChange(const SettingsField field) {
    const auto category = SettingsData::categoryFor(field);
    ApplicationLogger::write(LogLevel::Info, LogCategory::Settings, this,
                             QStringLiteral("Changed setting field %1 in category %2")
                                 .arg(static_cast<int>(field))
                                 .arg(static_cast<int>(category)));
    emit settingChanged(category, field, settingsData_.value(field));
}
