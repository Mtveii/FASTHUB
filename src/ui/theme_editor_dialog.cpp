#include "theme_editor_dialog.h"

#include <QCheckBox>
#include <QColor>
#include <QColorDialog>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

#include "theme_manager.h"
#include "style_tokens.h"

namespace fasthub::ui {

namespace {

const QHash<QString, QString> &defaultPalette() {
    static const QHash<QString, QString> palette = {
        {QStringLiteral("bg"), QStringLiteral("#1B1E27")},
        {QStringLiteral("panel"), QStringLiteral("#12161F")},
        {QStringLiteral("text"), QStringLiteral("#E6E9F0")},
        {QStringLiteral("muted"), QStringLiteral("#8A93A6")},
        {QStringLiteral("accent"), QStringLiteral("#6E7BFF")},
        {QStringLiteral("accentHover"), QStringLiteral("#8B96FF")},
        {QStringLiteral("border"), QStringLiteral("#334155")},
    };
    return palette;
}

} // namespace

ThemeEditorDialog::ThemeEditorDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle(QStringLiteral("Create Theme"));
    resize(420, 460);

    // Seed the editor from the active theme so a new palette starts from
    // what the user already sees, not from hardcoded brand values.
    m_colors = defaultPalette();
    for (const auto &theme : ThemeManager::instance().themes()) {
        if (theme.id == ThemeManager::instance().currentThemeId() && !theme.colors.isEmpty()) {
            m_colors = theme.colors;
            break;
        }
    }

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(tokens::kSpace5Px, tokens::kSpace4Px, tokens::kSpace5Px,
                               tokens::kSpace4Px);
    layout->setSpacing(tokens::kSpace3Px);
    auto *form = new QFormLayout();
    m_name = new QLineEdit(QStringLiteral("My Theme"), this);
    form->addRow(QStringLiteral("Name"), m_name);
    m_dark = new QCheckBox(QStringLiteral("Dark theme"), this);
    m_dark->setChecked(true);
    form->addRow(QStringLiteral("Mode"), m_dark);

    for (auto it = m_colors.constBegin(); it != m_colors.constEnd(); ++it) {
        auto *button = new QPushButton(it.value(), this);
        m_buttons.insert(it.key(), button);
        connect(button, &QPushButton::clicked, this, [this, key = it.key()]() { pickColor(key); });
        form->addRow(it.key(), button);
    }
    layout->addLayout(form);
    layout->addWidget(new QLabel(
        QStringLiteral("Saved themes appear in Appearance and can be deleted there."), this));

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &ThemeEditorDialog::save);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

void ThemeEditorDialog::pickColor(const QString &role) {
    const QColor chosen = QColorDialog::getColor(QColor(m_colors.value(role)), this, role);
    if (!chosen.isValid()) {
        return;
    }
    const QString hex = chosen.name();
    m_colors.insert(role, hex);
    if (m_buttons.contains(role)) {
        m_buttons.value(role)->setText(hex);
    }
}

void ThemeEditorDialog::save() {
    if (m_name->text().trimmed().isEmpty()) {
        reject();
        return;
    }
    ThemeInfo info;
    info.id = QStringLiteral("custom-%1").arg(QDateTime::currentMSecsSinceEpoch());
    info.name = m_name->text().trimmed();
    info.isDark = m_dark->isChecked();
    info.colors = m_colors;
    if (!ThemeManager::instance().saveCustomTheme(info) ||
        !ThemeManager::instance().applyTheme(info.id)) {
        reject();
        return;
    }
    accept();
}

} // namespace fasthub::ui
