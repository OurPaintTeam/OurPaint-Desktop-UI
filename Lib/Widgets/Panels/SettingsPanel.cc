#include "SettingsPanel.h"

#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics.h"
#ifndef OURPAINT_WASM
#include "../../Controls/ToolButton.h"
#endif
#include "../../Controls/WidgetName.h"
#include "../../Diagnostics/ApplicationLogger.h"
#include "../../Localization/TranslationManager.h"

#include <QAbstractItemView>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#ifndef OURPAINT_WASM
#include <QDir>
#endif
#include <QDoubleSpinBox>
#ifndef OURPAINT_WASM
#include <QFileDialog>
#endif
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListView>
#include <QPaintEvent>
#include <QPainterPath>
#include <QPalette>
#include <QPainter>
#include <QPushButton>
#include <QResizeEvent>
#include <QRegion>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QSlider>
#include <QStyleOptionButton>
#ifndef OURPAINT_WASM
#include <QStandardPaths>
#endif
#include <QStackedWidget>
#include <QVBoxLayout>

#include <utility>

namespace {
    namespace Metrics = UI::Metrics;

    class SettingsCard final : public QFrame {
    public:
        explicit SettingsCard(QWidget *parent = nullptr)
            : QFrame(parent) {
            setFrameShape(QFrame::NoFrame);
        }

    protected:
        void paintEvent(QPaintEvent *event) override {
            QFrame::paintEvent(event);
            QPainter painter(this);
            painter.setRenderHint(QPainter::Antialiasing);
            const auto& colors = UI::AppTheme::currentPalette();
            painter.setPen(colors.panelBorder);
            painter.setBrush(isEnabled() ? colors.mainWidgetBackground : colors.disabledSurface);
            painter.drawRoundedRect(rect().adjusted(Metrics::HALF_PIXEL, Metrics::HALF_PIXEL,
                                                    -Metrics::HALF_PIXEL, -Metrics::HALF_PIXEL),
                                    Metrics::SETTINGS_CARD_RADIUS, Metrics::SETTINGS_CARD_RADIUS);
        }
    };

    class SettingsCheckBox final : public QCheckBox {
    public:
        explicit SettingsCheckBox(QWidget *parent = nullptr)
            : QCheckBox(parent) {
            setMouseTracking(true);
            setAttribute(Qt::WA_Hover);
            setMinimumHeight(Metrics::SETTINGS_CHECKBOX_CARD_HEIGHT);
            setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        }

        void setCardBackgroundEnabled(const bool enabled) {
            cardBackgroundEnabled_ = enabled;
            update();
        }

    protected:
        bool hitButton(const QPoint& position) const override {
            return rect().contains(position);
        }

        void paintEvent(QPaintEvent *) override {
            QPainter painter(this);
            if (cardBackgroundEnabled_) {
                painter.setRenderHint(QPainter::Antialiasing);
                const auto& colors = UI::AppTheme::currentPalette();
                const QRectF cardRect = QRectF(rect()).adjusted(Metrics::HALF_PIXEL, Metrics::HALF_PIXEL,
                                                                -Metrics::HALF_PIXEL, -Metrics::HALF_PIXEL);
                painter.setPen(Qt::NoPen);
                painter.setBrush(isEnabled() ? colors.mainWidgetBackground : colors.disabledSurface);
                painter.drawRoundedRect(cardRect, Metrics::SETTINGS_CARD_RADIUS, Metrics::SETTINGS_CARD_RADIUS);
                if (isEnabled() && (isDown() || isChecked() || underMouse())) {
                    const QColor overlay = isDown() ? colors.surfacePressed
                                                    : (isChecked() ? colors.surfaceSelected : colors.surfaceHover);
                    painter.setBrush(overlay);
                    painter.drawRoundedRect(cardRect, Metrics::SETTINGS_CARD_RADIUS, Metrics::SETTINGS_CARD_RADIUS);
                }
                painter.setPen(colors.panelBorder);
                painter.setBrush(Qt::NoBrush);
                painter.drawRoundedRect(cardRect, Metrics::SETTINGS_CARD_RADIUS, Metrics::SETTINGS_CARD_RADIUS);
            }
            QStyleOptionButton option;
            initStyleOption(&option);
            if (cardBackgroundEnabled_) {
                option.rect.adjust(Metrics::SETTINGS_CHECKBOX_HORIZONTAL_INSET, Metrics::ZERO_INSET,
                                   -Metrics::SETTINGS_CHECKBOX_HORIZONTAL_INSET, Metrics::ZERO_INSET);
            }
            style()->drawControl(QStyle::CE_CheckBox, &option, &painter, this);
        }

    private:
        bool cardBackgroundEnabled_{true};
    };

#ifndef OURPAINT_WASM
    class SettingsPathLabel final : public QLabel {
    public:
        explicit SettingsPathLabel(QWidget *parent = nullptr)
            : QLabel(parent) {
            setTextFormat(Qt::PlainText);
            setWordWrap(false);
        }

        void setFullPath(const QString& path) {
            fullPath_ = path;
            setToolTip(fullPath_);
            setAccessibleDescription(fullPath_);
            updateDisplayedPath();
        }

        QString fullPath() const {
            return fullPath_;
        }

    protected:
        void resizeEvent(QResizeEvent *event) override {
            QLabel::resizeEvent(event);
            updateDisplayedPath();
        }

    private:
        void updateDisplayedPath() {
            const QFontMetrics metrics(font());
            setText(metrics.elidedText(fullPath_, Qt::ElideMiddle, contentsRect().width()));
        }

        QString fullPath_;
    };

    void setPathLabelText(QLabel *label, const QString& path) {
        if (auto *settingsPathLabel = dynamic_cast<SettingsPathLabel *>(label)) {
            settingsPathLabel->setFullPath(path);
        } else if (label) {
            label->setText(path);
            label->setToolTip(path);
        }
    }

    QString pathLabelFullPath(const QLabel *label) {
        if (const auto *settingsPathLabel = dynamic_cast<const SettingsPathLabel *>(label)) {
            return settingsPathLabel->fullPath();
        }
        return label ? label->text() : QString();
    }

#endif
    class SettingsComboBox final : public QComboBox {
    public:
        explicit SettingsComboBox(QWidget *parent = nullptr)
            : QComboBox(parent) {
        }

    protected:
        void showPopup() override {
            configurePopup();
            QComboBox::showPopup();
            configurePopup();
        }

    private:
        void configurePopup() {
            QAbstractItemView *popupView = view();
            if (!popupView) {
                return;
            }

            QWidget *popup = popupView->window();
            if (!popup || popup == this) {
                return;
            }

            popup->setProperty("uiSettingsComboPopup", true);
            popup->setProperty("uiSettingsComboPopupSurface", true);
            popup->setAttribute(Qt::WA_StyledBackground);
            popup->setAttribute(Qt::WA_TranslucentBackground);
            QPalette popupPalette = UI::AppTheme::currentPalette().toQPalette();
            popupPalette.setColor(QPalette::Window, UI::AppTheme::currentPalette().panelBackground);
            popupPalette.setColor(QPalette::Base, UI::AppTheme::currentPalette().panelBackground);
            popup->setPalette(popupPalette);
            popupView->setPalette(popupPalette);
            popupView->viewport()->setPalette(popupPalette);
            if (auto *popupFrame = qobject_cast<QFrame *>(popup)) {
                popupFrame->setFrameShape(QFrame::NoFrame);
            }
            QPainterPath popupShape;
            popupShape.addRoundedRect(QRectF(popup->rect()), Metrics::MENU_RADIUS, Metrics::MENU_RADIUS);
            popup->setMask(QRegion(popupShape.toFillPolygon().toPolygon()));
            popupView->setProperty("uiSettingsComboPopup", true);
            popupView->setAttribute(Qt::WA_StyledBackground);
            popupView->setFrameShape(QFrame::NoFrame);
            popupView->viewport()->setProperty("uiSettingsComboPopup", true);
            popupView->viewport()->setAttribute(Qt::WA_StyledBackground);
            popupView->viewport()->setAutoFillBackground(false);
            popup->update();
        }
    };

    QScrollArea *makeScrollArea(QWidget *parent, const UI::WidgetName scrollBarName) {
        auto *scrollArea = new QScrollArea(parent);
        scrollArea->setFrameShape(QFrame::NoFrame);
        scrollArea->setWidgetResizable(true);
        scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        scrollArea->setProperty("uiDocumentListScrollArea", true);
        UI::setWidgetName(*scrollArea->verticalScrollBar(), scrollBarName);
        scrollArea->verticalScrollBar()->setProperty("uiDocumentListScrollBar", true);
        scrollArea->setAutoFillBackground(false);
        scrollArea->viewport()->setAutoFillBackground(false);
        return scrollArea;
    }

    QWidget *makeScrollContent(QScrollArea *scrollArea, QVBoxLayout **layout) {
        auto *content = new QWidget(scrollArea);
        *layout = new QVBoxLayout(content);
        (*layout)->setContentsMargins(Metrics::SETTINGS_CARD_INSET, Metrics::SETTINGS_CARD_INSET,
                                       Metrics::SETTINGS_CARD_INSET, Metrics::SETTINGS_CARD_INSET);
        (*layout)->setSpacing(Metrics::SETTINGS_SECTION_SPACING);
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
#ifndef OURPAINT_WASM
    setResizeEnabled(false);
#endif

    auto *columnsLayout = new QHBoxLayout;
    columnsLayout->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                     Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    columnsLayout->setSpacing(Metrics::SETTINGS_ROW_SPACING);
    centralLayout()->addLayout(columnsLayout);

    auto *categoriesScrollArea = makeScrollArea(this, WidgetName::SettingsCategoriesScrollBar);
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

    auto *informationScrollArea = makeScrollArea(this, WidgetName::SettingsInformationScrollBar);
    setWidgetName(*informationScrollArea, WidgetName::SettingsInformation);
    columnsLayout->addWidget(informationScrollArea, 1);

    QVBoxLayout *informationLayout = nullptr;
    makeScrollContent(informationScrollArea, &informationLayout);
    informationTitle_ = new QLabel;
    QFont informationTitleFont = AppTheme::font(TypographyRole::Body);
    informationTitleFont.setWeight(QFont::DemiBold);
    informationTitle_->setFont(informationTitleFont);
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
#ifndef OURPAINT_WASM
    if (scriptsPathLabel_) {
        setPathLabelText(scriptsPathLabel_, settingsData_.defaultScriptsDirectory());
    }
    if (projectsPathLabel_) {
        setPathLabelText(projectsPathLabel_, settingsData_.defaultProjectsDirectory());
    }

#endif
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
        control.slider->setValue(qRound(value));
        control.input->setValue(value);
    }
    setComboData(solverCombo_, static_cast<int>(settings.solver()));
    setComboData(languageCombo_, static_cast<int>(settings.language()));
    setComboData(themeCombo_, static_cast<int>(settings.theme()));
}

QCheckBox *UI::SettingsPanel::createFlag(const SettingsField field, const WidgetName name,
                                        const TextId text, QWidget *parent, QWidget *dependent,
                                        const bool card) {
    auto *button = new SettingsCheckBox(parent);
    setWidgetName(*button, name);
    button->setProperty("uiSettingsCheckBox", true);
    button->setCardBackgroundEnabled(card);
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
    layout->setContentsMargins(Metrics::SETTINGS_SECTION_INSET, Metrics::SETTINGS_SECTION_INSET,
                               Metrics::SETTINGS_SECTION_INSET, Metrics::SETTINGS_SECTION_INSET);
    layout->setSpacing(Metrics::SETTINGS_SECTION_SPACING);

#ifndef OURPAINT_WASM
    const auto addDirectoryField = [this, layout, page](const SettingsField field, const TextId titleId,
                                                         const WidgetName titleName, const WidgetName cardName,
                                                         const WidgetName pathName,
                                                         const WidgetName buttonName, const ButtonName iconButtonName) {
        auto *card = new SettingsCard(page);
        setWidgetName(*card, cardName);
        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(Metrics::SETTINGS_CARD_INSET, Metrics::SETTINGS_CARD_INSET,
                                       Metrics::SETTINGS_CARD_INSET, Metrics::SETTINGS_CARD_INSET);
        cardLayout->setSpacing(Metrics::SETTINGS_ROW_SPACING);

        auto *title = makeTranslatedLabel(titleId, card);
        setWidgetName(*title, titleName);
        QFont titleFont = AppTheme::font(TypographyRole::Body);
        titleFont.setWeight(QFont::DemiBold);
        title->setFont(titleFont);
        cardLayout->addWidget(title);

        auto *row = new QHBoxLayout;
        row->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                Metrics::ZERO_INSET, Metrics::ZERO_INSET);
        row->setSpacing(Metrics::ITEM_SPACING);

        auto *pathLabel = new SettingsPathLabel(card);
        setWidgetName(*pathLabel, pathName);
        pathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        pathLabel->setFont(AppTheme::font(TypographyRole::ToolTip));
        pathLabel->setForegroundRole(QPalette::PlaceholderText);
        row->addWidget(pathLabel, 1);

        auto *openDirectoryButton = new ToolButton(iconButtonName, card);
        setWidgetName(*openDirectoryButton, buttonName);
        openDirectoryButton->setIconSize(QSize(Metrics::SETTINGS_PATH_ICON_SIZE, Metrics::SETTINGS_PATH_ICON_SIZE));
        openDirectoryButton->setFixedSize(Metrics::SETTINGS_PATH_BUTTON_SIZE,
                                          Metrics::SETTINGS_PATH_BUTTON_SIZE);
        openDirectoryButton->setAccessibleName(TranslationManager::translatedText(TextId::SettingsSelectDirectory));
        row->addWidget(openDirectoryButton, 0, Qt::AlignTop);
        connect(openDirectoryButton, &QToolButton::clicked, this, [this, pathLabel, field] {
            browseForDirectory(field, pathLabel);
        });
        cardLayout->addLayout(row);
        layout->addWidget(card);
        return pathLabel;
    };

    scriptsPathLabel_ = addDirectoryField(
        SettingsField::DefaultScriptsDirectory, TextId::SettingsDefaultScriptsDirectory,
        WidgetName::SettingsScriptsDirectoryTitle, WidgetName::SettingsScriptsDirectoryCard,
        WidgetName::SettingsScriptsPathLabel,
        WidgetName::SettingsScriptsDirectoryButton, ButtonName::SettingsScriptsDirectory);
    projectsPathLabel_ = addDirectoryField(
        SettingsField::DefaultProjectsDirectory, TextId::SettingsDefaultProjectsDirectory,
        WidgetName::SettingsProjectsDirectoryTitle, WidgetName::SettingsProjectsDirectoryCard,
        WidgetName::SettingsProjectsPathLabel,
        WidgetName::SettingsProjectsDirectoryButton, ButtonName::SettingsProjectsDirectory);

#endif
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
        auto *combo = new SettingsComboBox(page);
        setWidgetName(*combo, comboName);
        combo->setProperty("uiSettingsInput", true);
        combo->setMaximumWidth(Metrics::SETTINGS_COMBO_MAXIMUM_WIDTH);
        auto *popupView = new QListView(combo);
        popupView->setFrameShape(QFrame::NoFrame);
        popupView->setMouseTracking(true);
        combo->setView(popupView);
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
    layout->setContentsMargins(Metrics::SETTINGS_CARD_INSET, Metrics::SETTINGS_CARD_INSET,
                               Metrics::SETTINGS_CARD_INSET, Metrics::SETTINGS_CARD_INSET);
    layout->setSpacing(Metrics::SETTINGS_SECTION_SPACING);

    const auto addStep = [this, page, layout](const SettingsField toggleField,
                                               const SettingsField stepField, const TextId toggleText,
                                               const TextId stepText, const WidgetName checkName,
                                               const WidgetName cardName, const WidgetName labelName,
                                               const WidgetName controlsName, const WidgetName sliderName,
                                               const WidgetName inputName) {
        auto *card = new SettingsCard(page);
        setWidgetName(*card, cardName);
        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(Metrics::SETTINGS_CARD_INSET, Metrics::SETTINGS_CARD_INSET,
                                       Metrics::SETTINGS_CARD_INSET, Metrics::SETTINGS_CARD_INSET);
        cardLayout->setSpacing(Metrics::SETTINGS_ROW_SPACING);

        auto *controls = new QWidget(card);
        setWidgetName(*controls, controlsName);
        cardLayout->addWidget(createFlag(toggleField, checkName, toggleText, card, controls, false));

        auto *row = new QHBoxLayout(controls);
        row->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                Metrics::ZERO_INSET, Metrics::ZERO_INSET);
        row->setSpacing(Metrics::ITEM_SPACING);
        auto *slider = new QSlider(Qt::Horizontal, controls);
        setWidgetName(*slider, sliderName);
        slider->setProperty("uiSettingsSlider", true);
        slider->setMinimumHeight(Metrics::SETTINGS_SLIDER_MINIMUM_HEIGHT);
        slider->setRange(qRound(SettingsData::MINIMUM_STEP), qRound(SettingsData::MAXIMUM_STEP));
        row->addWidget(slider, 1);
        auto *input = new QDoubleSpinBox(controls);
        setWidgetName(*input, inputName);
        input->setProperty("uiSettingsInput", true);
        input->setDecimals(0);
        input->setRange(SettingsData::MINIMUM_STEP, SettingsData::MAXIMUM_STEP);
        input->setSingleStep(1.0);
        input->setFixedWidth(Metrics::SETTINGS_NUMERIC_INPUT_WIDTH);
        row->addWidget(input);
        steps_.insert(stepField, {slider, input});

        connect(slider, &QSlider::valueChanged, input, [input](const int value) {
            input->setValue(static_cast<double>(value));
        });
        connect(input, &QDoubleSpinBox::valueChanged, this, [this, slider, stepField](const double value) {
            slider->setValue(qRound(value));
            if (stepField == SettingsField::GridStep) {
                settingsData_.setGridStep(value);
            } else {
                settingsData_.setSnapStep(value);
            }
            commitChange(stepField);
        });

        auto *form = new QFormLayout;
        form->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                 Metrics::ZERO_INSET, Metrics::ZERO_INSET);
        form->setHorizontalSpacing(Metrics::SETTINGS_FORM_HORIZONTAL_SPACING);
        auto *label = makeTranslatedLabel(stepText, page);
        setWidgetName(*label, labelName);
        form->addRow(label, controls);
        cardLayout->addLayout(form);
        layout->addWidget(card);
    };

    addStep(SettingsField::GridEnabled, SettingsField::GridStep, TextId::SettingsGrid,
            TextId::SettingsGridStep, WidgetName::SettingsGridCheckBox, WidgetName::SettingsGridStepCard,
            WidgetName::SettingsGridStepLabel, WidgetName::SettingsGridStepControls,
            WidgetName::SettingsGridStepSlider, WidgetName::SettingsGridStepInput);
    addStep(SettingsField::SnapEnabled, SettingsField::SnapStep, TextId::SettingsSnap,
            TextId::SettingsSnapStep, WidgetName::SettingsSnapCheckBox, WidgetName::SettingsSnapStepCard,
            WidgetName::SettingsSnapStepLabel, WidgetName::SettingsSnapStepControls,
            WidgetName::SettingsSnapStepSlider, WidgetName::SettingsSnapStepInput);

    constraintSettings_ = new SettingsCard(page);
    setWidgetName(*constraintSettings_, WidgetName::SettingsConstraintControls);
    auto *constraintSettingsLayout = new QVBoxLayout(constraintSettings_);
    constraintSettingsLayout->setContentsMargins(Metrics::SETTINGS_CARD_INSET, Metrics::SETTINGS_CARD_INSET,
                                                 Metrics::SETTINGS_CARD_INSET, Metrics::SETTINGS_CARD_INSET);
    constraintSettingsLayout->setSpacing(Metrics::SETTINGS_ROW_SPACING);
    auto *constraintOptions = new SettingsCard(constraintSettings_);
    setWidgetName(*constraintOptions, WidgetName::SettingsConstraintOptionsCard);
    auto *constraintsLayout = new QGridLayout(constraintOptions);
    constraintsLayout->setContentsMargins(Metrics::SETTINGS_CARD_INSET, Metrics::SETTINGS_CARD_INSET,
                                          Metrics::SETTINGS_CARD_INSET, Metrics::SETTINGS_CARD_INSET);
    constraintsLayout->setHorizontalSpacing(Metrics::SETTINGS_CONSTRAINT_COLUMN_SPACING);
    constraintsLayout->setVerticalSpacing(Metrics::SETTINGS_ROW_SPACING);
    constexpr int CONSTRAINT_COLUMN_COUNT = 2;
    int constraintIndex = 0;
    const auto addConstraint = [this, constraintOptions, constraintsLayout, &constraintIndex](
        const TextId textId, const WidgetName name, const SettingsField field) {
        const int row = constraintIndex / CONSTRAINT_COLUMN_COUNT;
        const int column = constraintIndex % CONSTRAINT_COLUMN_COUNT;
        constraintsLayout->addWidget(createFlag(field, name, textId, constraintOptions), row, column);
        ++constraintIndex;
    };
    addConstraint(TextId::SettingsCoincident, WidgetName::SettingsCoincidentCheckBox,
                  SettingsField::CoincidentEnabled);
    addConstraint(TextId::SettingsRays, WidgetName::SettingsRaysCheckBox,
                  SettingsField::RaysEnabled);
    addConstraint(TextId::SettingsConcentric, WidgetName::SettingsConcentricCheckBox,
                  SettingsField::ConcentricEnabled);
    addConstraint(TextId::SettingsCollinear, WidgetName::SettingsCollinearCheckBox,
                  SettingsField::CollinearEnabled);
    addConstraint(TextId::SettingsMidpoint, WidgetName::SettingsMidpointCheckBox,
                  SettingsField::MidpointEnabled);
    addConstraint(TextId::SettingsQuadrants, WidgetName::SettingsQuadrantsCheckBox,
                  SettingsField::QuadrantsEnabled);
    addConstraint(TextId::SettingsParallel, WidgetName::SettingsParallelCheckBox,
                  SettingsField::ParallelEnabled);
    addConstraint(TextId::SettingsPerpendicular, WidgetName::SettingsPerpendicularCheckBox,
                  SettingsField::PerpendicularEnabled);
    addConstraint(TextId::SettingsTangent, WidgetName::SettingsTangentCheckBox,
                  SettingsField::TangentEnabled);
    addConstraint(TextId::SettingsHorizontal, WidgetName::SettingsHorizontalCheckBox,
                  SettingsField::HorizontalEnabled);
    addConstraint(TextId::SettingsVertical, WidgetName::SettingsVerticalCheckBox,
                  SettingsField::VerticalEnabled);
    constraintSettingsLayout->addWidget(constraintOptions);
    constraintSettingsLayout->addWidget(createFlag(
        SettingsField::AutomaticConstraintsEnabled, WidgetName::SettingsAutoConstraintsCheckBox,
        TextId::SettingsAutoConstraints, constraintSettings_, nullptr, false));
    layout->addWidget(constraintSettings_);
    const auto snapCheckBox = flags_.value(SettingsField::SnapEnabled).button;
    connect(snapCheckBox, &QCheckBox::toggled, constraintSettings_, &QWidget::setEnabled);
    layout->addStretch(1);
    return page;
}

#ifndef OURPAINT_WASM
void UI::SettingsPanel::browseForDirectory(const SettingsField field, QLabel *pathLabel) {
    if (!pathLabel) {
        return;
    }
    QString currentPath = pathLabelFullPath(pathLabel);
    if (!QDir(currentPath).exists()) {
        currentPath = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        if (currentPath.isEmpty()) {
            currentPath = QDir::homePath();
        }
    }
    const QString selectedPath = QFileDialog::getExistingDirectory(
        this, TranslationManager::translatedText(TextId::SettingsSelectDirectory), currentPath,
        QFileDialog::ShowDirsOnly);
    if (selectedPath.isEmpty()) {
        return;
    }

    const QString normalizedPath = QDir::cleanPath(selectedPath);
    setPathLabelText(pathLabel, normalizedPath);
    if (field == SettingsField::DefaultScriptsDirectory) {
        settingsData_.setDefaultScriptsDirectory(normalizedPath);
    } else if (field == SettingsField::DefaultProjectsDirectory) {
        settingsData_.setDefaultProjectsDirectory(normalizedPath);
    } else {
        return;
    }
    commitChange(field);
}

#endif
void UI::SettingsPanel::commitChange(const SettingsField field) {
    const auto category = SettingsData::categoryFor(field);
    ApplicationLogger::write(LogLevel::Info, LogCategory::Settings, this,
                             QStringLiteral("Changed setting field %1 in category %2")
                                 .arg(static_cast<int>(field))
                                 .arg(static_cast<int>(category)));
    emit settingChanged(category, field, settingsData_.value(field));
}
