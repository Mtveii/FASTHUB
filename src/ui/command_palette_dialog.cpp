#include "command_palette_dialog.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QVBoxLayout>

#include "style_tokens.h"

namespace fasthub::ui {

CommandPaletteDialog::CommandPaletteDialog(const QVector<CommandAction> &actions, QWidget *parent)
    : QDialog(parent), m_actions(actions) {
    setWindowTitle(QStringLiteral("Command Palette"));
    resize(560, 380);
    setStyleSheet(QStringLiteral("QDialog { background-color: palette(base); }"));

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(tokens::kSpace5Px, tokens::kSpace4Px, tokens::kSpace5Px,
                               tokens::kSpace4Px);
    layout->setSpacing(tokens::kSpace3Px);

    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(QStringLiteral("Type a command..."));
    m_search->setStyleSheet(
        QStringLiteral("QLineEdit { font-size: 15px; padding: %1; border-radius: %2; "
                       "background-color: palette(base); color: palette(text); "
                       "border: 1px solid palette(mid); }")
            .arg(tokens::kSpace2, tokens::kRadiusSm));
    layout->addWidget(m_search);

    m_list = new QListWidget(this);
    m_list->setStyleSheet(
        QStringLiteral("QListWidget { background-color: palette(base); "
                       "border: 1px solid palette(mid); border-radius: %1; outline: 0; }"
                       "QListWidget::item { padding: %2 %3; border-radius: %1; }"
                       "QListWidget::item:selected { background-color: palette(highlight); "
                       "color: palette(highlighted-text); }")
            .arg(tokens::kRadiusSm, tokens::kSpace2, tokens::kSpace4));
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
