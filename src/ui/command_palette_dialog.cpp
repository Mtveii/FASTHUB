#include "command_palette_dialog.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QVBoxLayout>

namespace fasthub::ui {

CommandPaletteDialog::CommandPaletteDialog(const QVector<CommandAction> &actions, QWidget *parent)
    : QDialog(parent), m_actions(actions) {
    setWindowTitle(QStringLiteral("Command Palette"));
    resize(560, 380);

    auto *layout = new QVBoxLayout(this);
    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(QStringLiteral("Type a command..."));
    layout->addWidget(m_search);

    m_list = new QListWidget(this);
    layout->addWidget(m_list);

    m_search->installEventFilter(this);
    connect(m_search, &QLineEdit::textChanged, this, &CommandPaletteDialog::filterActions);
    connect(m_list, &QListWidget::itemDoubleClicked, this, [this]() { runCurrent(); });
    filterActions(QString());
    m_search->setFocus();
}

void CommandPaletteDialog::filterActions(const QString &text) {
    const QString needle = text.trimmed();
    m_list->clear();
    for (const auto &action : m_actions) {
        if (needle.isEmpty() || action.title.contains(needle, Qt::CaseInsensitive) ||
            action.description.contains(needle, Qt::CaseInsensitive)) {
            auto *item = new QListWidgetItem(
                QStringLiteral("%1  —  %2").arg(action.title, action.description), m_list);
            item->setData(Qt::UserRole, action.title);
        }
    }
    if (m_list->count() > 0) {
        m_list->setCurrentRow(0);
    }
}

void CommandPaletteDialog::runCurrent() {
    const auto *item = m_list->currentItem();
    if (!item) {
        return;
    }
    const QString title = item->data(Qt::UserRole).toString();
    for (const auto &action : m_actions) {
        if (action.title == title) {
            accept();
            if (action.invoke) {
                action.invoke();
            }
            return;
        }
    }
}

bool CommandPaletteDialog::eventFilter(QObject *obj, QEvent *event) {
    if (obj == m_search && event->type() == QEvent::KeyPress) {
        const auto *key = static_cast<QKeyEvent *>(event);
        const int count = m_list->count();
        if (key->key() == Qt::Key_Down && count > 0) {
            m_list->setCurrentRow(qMin(m_list->currentRow() + 1, count - 1));
            return true;
        }
        if (key->key() == Qt::Key_Up && count > 0) {
            m_list->setCurrentRow(qMax(m_list->currentRow() - 1, 0));
            return true;
        }
        if ((key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter) && count > 0) {
            runCurrent();
            return true;
        }
    }
    return QDialog::eventFilter(obj, event);
}

} // namespace fasthub::ui
