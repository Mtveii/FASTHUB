#pragma once

#include <QDialog>

class QLineEdit;
class QLabel;

namespace fasthub::workspace {
class BackupService;
}

namespace fasthub::ui {

/// @brief Creates/restores local vault backups with SHA-256 verification.
class BackupDialog : public QDialog {
    Q_OBJECT
public:
    explicit BackupDialog(const QString &workspacePath, QWidget *parent = nullptr);

private slots:
    void browseBackups();
    void browseTarget();
    void createBackup();
    void restoreBackup();
    void onBackupFinished(bool ok, const QString &message);
    void onRestoreFinished(bool ok, const QString &message);

private:
    QLineEdit *m_source = nullptr;
    QLineEdit *m_backups = nullptr;
    QLineEdit *m_target = nullptr;
    QLabel *m_status = nullptr;
    fasthub::workspace::BackupService *m_service = nullptr;
};

} // namespace fasthub::ui
