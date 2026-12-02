#include "backup_dialog.h"

#include <QFileDialog>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardPaths>
#include <QVBoxLayout>

#include "workspace/backup_service.h"
#include "style_tokens.h"

namespace fasthub::ui {

BackupDialog::BackupDialog(const QString &workspacePath, QWidget *parent) : QDialog(parent) {
    setWindowTitle(QStringLiteral("Backup & Restore"));
    resize(560, 260);

    const QString defaultBackups =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) +
        QStringLiteral("/backups");

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(tokens::kSpace5Px, tokens::kSpace4Px, tokens::kSpace5Px,
                               tokens::kSpace4Px);
    layout->setSpacing(tokens::kSpace3Px);
    auto *form = new QFormLayout();
    m_source = new QLineEdit(workspacePath, this);
    m_backups = new QLineEdit(defaultBackups, this);
    m_target = new QLineEdit(workspacePath, this);
    form->addRow(QStringLiteral("Vault folder"), m_source);
    form->addRow(QStringLiteral("Backups folder"), m_backups);
    form->addRow(QStringLiteral("Restore into"), m_target);
    layout->addLayout(form);

    auto *buttons = new QHBoxLayout();
    auto *browseBackups = new QPushButton(QStringLiteral("Backups folder..."), this);
    connect(browseBackups, &QPushButton::clicked, this, &BackupDialog::browseBackups);
    auto *browseTarget = new QPushButton(QStringLiteral("Target folder..."), this);
    connect(browseTarget, &QPushButton::clicked, this, &BackupDialog::browseTarget);
    buttons->addWidget(browseBackups);
    buttons->addWidget(browseTarget);
    buttons->addStretch();
    layout->addLayout(buttons);

    m_status = new QLabel(QStringLiteral("Ready."), this);
    m_status->setWordWrap(true);
    layout->addWidget(m_status);

    auto *actions = new QHBoxLayout();
    auto *create = new QPushButton(QStringLiteral("Create backup"), this);
    auto *restore = new QPushButton(QStringLiteral("Restore backup"), this);
    connect(create, &QPushButton::clicked, this, &BackupDialog::createBackup);
    connect(restore, &QPushButton::clicked, this, &BackupDialog::restoreBackup);
    actions->addWidget(create);
    actions->addWidget(restore);
    actions->addStretch();
    layout->addLayout(actions);

    m_service = new fasthub::workspace::BackupService(this);
    connect(m_service, &fasthub::workspace::BackupService::backupFinished, this,
            &BackupDialog::onBackupFinished);
    connect(m_service, &fasthub::workspace::BackupService::restoreFinished, this,
            &BackupDialog::onRestoreFinished);
}

void BackupDialog::browseBackups() {
    const QString dir = QFileDialog::getExistingDirectory(this, QStringLiteral("Backups folder"),
                                                          m_backups->text());
    if (!dir.isEmpty()) {
        m_backups->setText(dir);
    }
}

void BackupDialog::browseTarget() {
    const QString dir =
        QFileDialog::getExistingDirectory(this, QStringLiteral("Restore into"), m_target->text());
    if (!dir.isEmpty()) {
        m_target->setText(dir);
    }
}

void BackupDialog::createBackup() {
    if (m_source->text().trimmed().isEmpty() || m_backups->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Backup"),
                             QStringLiteral("Select both folders."));
        return;
    }
    m_status->setText(QStringLiteral("Creating backup..."));
    m_service->createBackup(m_source->text().trimmed(), m_backups->text().trimmed());
}

void BackupDialog::restoreBackup() {
    const QString backup = QFileDialog::getExistingDirectory(
        this, QStringLiteral("Select backup folder"), m_backups->text());
    if (backup.isEmpty()) {
        return;
    }
    const auto answer =
        QMessageBox::warning(this, QStringLiteral("Restore"),
                             QStringLiteral("Existing files in '%1' will be overwritten. Continue?")
                                 .arg(m_target->text()),
                             QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }
    m_status->setText(QStringLiteral("Restoring..."));
    m_service->restoreBackup(backup, m_target->text().trimmed());
}

void BackupDialog::onBackupFinished(bool ok, const QString &message) {
    m_status->setText(ok ? QStringLiteral("Backup created: ") + message
                         : QStringLiteral("Backup failed: ") + message);
}

void BackupDialog::onRestoreFinished(bool ok, const QString &message) {
    m_status->setText(ok ? message : QStringLiteral("Restore failed: ") + message);
}

} // namespace fasthub::ui
