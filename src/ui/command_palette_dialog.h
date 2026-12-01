#pragma once

#include <QDialog>
#include <QString>
#include <QVector>
#include <functional>

class QLineEdit;
class QListWidget;

namespace fasthub::ui {

struct CommandAction {
    QString title;
    QString description;
    std::function<void()> invoke;
};

/// @brief Ctrl+P quick action launcher (keyboard-first, fuzzy substring filter).
class CommandPaletteDialog : public QDialog {
    Q_OBJECT
public:
    explicit CommandPaletteDialog(const QVector<CommandAction> &actions, QWidget *parent = nullptr);

private slots:
    void filterActions(const QString &text);
    void runCurrent();

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private:
    QLineEdit *m_search = nullptr;
    QListWidget *m_list = nullptr;
    QVector<CommandAction> m_actions;
};

} // namespace fasthub::ui
