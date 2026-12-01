#include "backup_service.h"

#include <QtConcurrent>

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace fasthub::workspace {

namespace {

constexpr const char *kManifest = "manifest.json";

QString fileChecksum(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    while (!file.atEnd()) {
        hash.addData(file.read(1024 * 1024));
    }
    return QString::fromLatin1(hash.result().toHex());
}

bool safeRelative(const QString &relative) {
    if (relative.isEmpty() || QFileInfo(relative).isAbsolute()) {
        return false;
    }
    const QString cleaned = QDir::cleanPath(relative);
    return !cleaned.startsWith(QStringLiteral("..")) && !cleaned.contains(QStringLiteral("/../"));
}

BackupResult performBackup(const QString &sourceDir, const QString &backupsRoot) {
    if (sourceDir.isEmpty() || !QDir(sourceDir).exists()) {
        return {false, QStringLiteral("Source folder does not exist.")};
    }
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"));
    const QString backupDir = QDir(backupsRoot).filePath(QStringLiteral("backup-") + stamp);
    if (!QDir().mkpath(backupDir)) {
        return {false, QStringLiteral("Cannot create backup folder.")};
    }

    QJsonArray files;
    QDirIterator it(sourceDir, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        const QString relative = QDir(sourceDir).relativeFilePath(path);
        if (!safeRelative(relative)) {
            continue;
        }
        const QString destination = QDir(backupDir).filePath(relative);
        if (!QDir().mkpath(QFileInfo(destination).absolutePath()) ||
            !QFile::copy(path, destination)) {
            return {false, QStringLiteral("Failed to copy: ") + relative};
        }
        QJsonObject entry;
        entry.insert(QStringLiteral("path"), relative);
        entry.insert(QStringLiteral("sha256"), fileChecksum(destination));
        files.append(entry);
    }

    QJsonObject manifest;
    manifest.insert(QStringLiteral("source"), QDir(sourceDir).absolutePath());
    manifest.insert(QStringLiteral("files"), files);
    QSaveFile out(QDir(backupDir).filePath(QString::fromLatin1(kManifest)));
    const QByteArray json = QJsonDocument(manifest).toJson();
    if (!out.open(QIODevice::WriteOnly | QIODevice::Text) || out.write(json) != json.size() ||
        !out.commit()) {
        return {false, QStringLiteral("Failed to write backup manifest.")};
    }
    return {true, backupDir};
}

BackupResult performRestore(const QString &backupDir, const QString &targetDir) {
    QFile manifestFile(QDir(backupDir).filePath(QString::fromLatin1(kManifest)));
    if (!manifestFile.open(QIODevice::ReadOnly)) {
        return {false, QStringLiteral("Backup manifest is missing.")};
    }
    const QJsonObject manifest = QJsonDocument::fromJson(manifestFile.readAll()).object();
    const QJsonArray files = manifest.value(QStringLiteral("files")).toArray();
    for (const auto &value : files) {
        const QJsonObject entry = value.toObject();
        const QString relative = entry.value(QStringLiteral("path")).toString();
        if (!safeRelative(relative)) {
            return {false, QStringLiteral("Unsafe path in manifest: ") + relative};
        }
        const QString source = QDir(backupDir).filePath(relative);
        const QString expected = entry.value(QStringLiteral("sha256")).toString();
        if (!expected.isEmpty() && fileChecksum(source) != expected) {
            return {false, QStringLiteral("Corrupted backup file: ") + relative};
        }
        const QString destination = QDir(targetDir).filePath(relative);
        if (!QDir().mkpath(QFileInfo(destination).absolutePath())) {
            return {false, QStringLiteral("Cannot create target folder for: ") + relative};
        }
        QFile::remove(destination);
        if (!QFile::copy(source, destination)) {
            return {false, QStringLiteral("Failed to restore: ") + relative};
        }
    }
    return {true, QStringLiteral("Restored %1 files.").arg(files.size())};
}

} // namespace

BackupService::BackupService(QObject *parent) : QObject(parent) {}

void BackupService::createBackup(const QString &sourceDir, const QString &backupsRoot) {
    auto *watcher = new QFutureWatcher<BackupResult>(this);
    connect(watcher, &QFutureWatcher<BackupResult>::finished, this, [this, watcher]() {
        const BackupResult result = watcher->future().result();
        watcher->deleteLater();
        emit backupFinished(result.ok, result.message);
    });
    watcher->setFuture(QtConcurrent::run(
        [sourceDir, backupsRoot]() { return performBackup(sourceDir, backupsRoot); }));
}

void BackupService::restoreBackup(const QString &backupDir, const QString &targetDir) {
    auto *watcher = new QFutureWatcher<BackupResult>(this);
    connect(watcher, &QFutureWatcher<BackupResult>::finished, this, [this, watcher]() {
        const BackupResult result = watcher->future().result();
        watcher->deleteLater();
        emit restoreFinished(result.ok, result.message);
    });
    watcher->setFuture(QtConcurrent::run(
        [backupDir, targetDir]() { return performRestore(backupDir, targetDir); }));
}

} // namespace fasthub::workspace
