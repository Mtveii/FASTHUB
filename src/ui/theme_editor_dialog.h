#pragma once

#include <QDialog>
#include <QHash>

class QCheckBox;
class QLineEdit;
class QVBoxLayout;

namespace fasthub::ui {

/// @brief Creates a custom theme from a 7-role palette via native color dialogs.
class ThemeEditorDialog : public QDialog {
    Q_OBJECT
public:
    explicit ThemeEditorDialog(QWidget *parent = nullptr);

private slots:
    void pickColor(const QString &role);
    void save();

private:
    QLineEdit *m_name = nullptr;
    QCheckBox *m_dark = nullptr;
    QHash<QString, QString> m_colors;
    QHash<QString, class QPushButton *> m_buttons;
};

} // namespace fasthub::ui
