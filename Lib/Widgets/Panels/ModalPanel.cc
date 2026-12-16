#include "ModalPanel.h"

#include "../../Appearance/Metrics.h"

#include "../../Controls/WidgetName.h"
#include "../../Localization/TranslationManager.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QPushButton>
#include <QScreen>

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
    auto *row = new QHBoxLayout;
    row->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                            Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    row->setSpacing(Metrics::MODAL_PANEL_SPACING);
    row->addStretch(1);
    const auto addButton = [this, row](const TextId text, const QString& name) {
        auto *button = new QPushButton(this);
        assignObjectName(*button, name);
        button->setMinimumWidth(Metrics::MODAL_BUTTON_MINIMUM_WIDTH);
        button->setProperty("uiModalButton", true);
        button->setAttribute(Qt::WA_Hover, true);
        button->setMouseTracking(true);
        button->setAutoDefault(false);
        TranslationManager::instance().registerButtonText(*button, text);
        row->addWidget(button);
        return button;
    };
    auto *accept = addButton(acceptText, QStringLiteral("ui.dialog.accept"));
    auto *cancel = addButton(cancelText, QStringLiteral("ui.dialog.cancel"));
    connect(cancel, &QPushButton::clicked, this, &QWidget::close);
    centralLayout()->addLayout(row);
    return accept;
}

void UI::ModalPanel::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape) {
        event->accept();
        close();
        return;
    }
    BaseFramelessPanel::keyPressEvent(event);
}
