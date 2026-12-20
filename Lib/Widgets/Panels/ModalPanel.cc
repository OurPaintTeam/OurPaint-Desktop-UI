#include "ModalPanel.h"

#include "../../Appearance/Metrics.h"

#include "../../Controls/WidgetName.h"
#include "../../Localization/TranslationManager.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QPushButton>
#include <QScreen>

namespace {
    constexpr qsizetype ACCEPT_CANCEL_BUTTON_COUNT = 2;
}

UI::ModalPanel::ModalPanel(const TextId title, const QSize& size, QWidget *parent)
    : BaseFramelessPanel(title, parent) {
    setResizeEnabled(false);
    setFixedSize(size);
    setWindowModality(Qt::ApplicationModal);
    setAttribute(Qt::WA_DeleteOnClose);
    centralLayout()->setContentsMargins(Metrics::MODAL_PANEL_INSET_LEFT,
                                        Metrics::MODAL_PANEL_INSET_TOP,
                                        Metrics::MODAL_PANEL_INSET_RIGHT,
                                        Metrics::MODAL_PANEL_INSET_BOTTOM);
    centralLayout()->setSpacing(Metrics::MODAL_PANEL_SPACING);
}

void UI::ModalPanel::present() {
    if (!isVisible()) {
        if (const auto *owner = parentWidget() ? parentWidget()->window() : nullptr) {
            QPoint position = owner->mapToGlobal(owner->rect().center() - rect().center());
            if (const auto *display = owner->screen()) {
                const auto area = display->availableGeometry();
                position.setX(qBound(area.x(), position.x(), qMax(area.x(), area.right() - width() + Metrics::ONE_PIXEL)));
                position.setY(qBound(area.y(), position.y(), qMax(area.y(), area.bottom() - height() + Metrics::ONE_PIXEL)));
            }
            move(position);
        }
        show();
    }
    raise();
    activateWindow();
}

QPushButton *UI::ModalPanel::addButtons(const TextId acceptText, const TextId cancelText) {
    const auto buttons = addButtonRow(
        {acceptText, cancelText},
        {QStringLiteral("ui.dialog.accept"), QStringLiteral("ui.dialog.cancel")});
    if (buttons.size() != ACCEPT_CANCEL_BUTTON_COUNT) {
        return nullptr;
    }
    connect(buttons.at(1), &QPushButton::clicked, this, &QWidget::close);
    return buttons.at(0);
}

QVector<QPushButton *> UI::ModalPanel::addButtonRow(const QVector<TextId>& buttonTexts,
                                                    const QStringList& objectNames) {
    QVector<QPushButton *> buttons;
    if (buttonTexts.isEmpty() || buttonTexts.size() != objectNames.size()) {
        return buttons;
    }

    auto *row = new QHBoxLayout;
    row->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                            Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    row->setSpacing(Metrics::MODAL_PANEL_SPACING);
    row->addStretch(1);
    for (qsizetype index = 0; index < buttonTexts.size(); ++index) {
        auto *button = new QPushButton(this);
        assignObjectName(*button, objectNames.at(index));
        button->setMinimumWidth(Metrics::MODAL_BUTTON_MINIMUM_WIDTH);
        button->setAttribute(Qt::WA_Hover, true);
        button->setMouseTracking(true);
        button->setAutoDefault(false);
        TranslationManager::instance().registerButtonText(*button, buttonTexts.at(index));
        row->addWidget(button);
        buttons.append(button);
    }
    centralLayout()->addLayout(row);
    return buttons;
}

void UI::ModalPanel::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape) {
        event->accept();
        close();
        return;
    }
    BaseFramelessPanel::keyPressEvent(event);
}
