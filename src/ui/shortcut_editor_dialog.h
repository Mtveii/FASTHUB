#pragma once

#include <QDialog>
#include <QHash>

class QKeySequenceEdit;
class QVBoxLayout;

namespace fasthub::ui {

/// @brief Edits every global shortcut through QKeySequenceEdit widgets.
class ShortcutEditorDialog : public QDialog {
    Q_OBJECT
public:
    explicit ShortcutEditorDialog(QWidget *parent = nullptr);

private slots:
    void save();

private:
    QHash<QString, QKeySequenceEdit *> m_editors;
};

} // namespace fasthub::ui
