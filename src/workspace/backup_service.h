#pragma once

#include <QFutureWatcher>
#include <QObject>
#include <QString>

namespace fasthub::workspace {

struct BackupResult {
    bool ok = false;
    QString message;
};

/// @brief Local-first vault backup/restore. All work happens off the UI thread.
class BackupService : public QObject {
    Q_OBJECT
public:
    explicit BackupService(QObject *parent = nullptr);

    void createBackup(const QString &sourceDir, const QString &backupsRoot);
    void restoreBackup(const QString &backupDir, const QString &targetDir);

signals:
    void backupFinished(bool success, const QString &message);
    void restoreFinished(bool success, const QString &message);
};

} // namespace fasthub::workspace
