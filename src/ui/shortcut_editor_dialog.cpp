#include "shortcut_editor_dialog.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QMessageBox>

#include "interface_settings.h"
#include "style_tokens.h"

namespace fasthub::ui {

ShortcutEditorDialog::ShortcutEditorDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle(QStringLiteral("Keyboard Shortcuts"));
    resize(420, 320);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(tokens::kSpace5Px, tokens::kSpace4Px, tokens::kSpace5Px,
                               tokens::kSpace4Px);
    layout->setSpacing(tokens::kSpace3Px);
    layout->addWidget(new QLabel(QStringLiteral("Press a key combination, then Save."), this));

    auto *form = new QFormLayout();
    for (const QString &action : InterfaceSettings::shortcutActions()) {
        auto *editor = new QKeySequenceEdit(InterfaceSettings::instance().shortcut(action), this);
        const QString label =
            action == QStringLiteral("search")           ? QStringLiteral("Global search")
            : action == QStringLiteral("commandPalette") ? QStringLiteral("Command palette")
            : action == QStringLiteral("developer")      ? QStringLiteral("Developer mode")
                                                         : action;
        form->addRow(label, editor);
        m_editors.insert(action, editor);
    }
    layout->addLayout(form);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &ShortcutEditorDialog::save);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

void ShortcutEditorDialog::save() {
    auto &settings = InterfaceSettings::instance();
    for (auto it = m_editors.constBegin(); it != m_editors.constEnd(); ++it) {
        if (!settings.setShortcut(it.key(), it.value()->keySequence())) {
            QMessageBox::warning(this, QStringLiteral("Shortcut conflict"),
                                 QStringLiteral("The combination for '%1' is empty or already "
                                                "used by another action.")
                                     .arg(it.key()));
            return;
        }
    }
    accept();
}

} // namespace fasthub::ui
