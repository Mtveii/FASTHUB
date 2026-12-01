#include <QtTest/QtTest>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QDir>
#include <QFile>

#include "notifications/notification_center.h"
#include "workspace/backup_service.h"

using fasthub::notifications::NotificationCenter;
using fasthub::workspace::BackupService;

class MiscTest : public QObject {
    Q_OBJECT

private slots:
    void notificationHistoryAndSignal();
    void backupRestoresFiles();

private:
    QTemporaryDir m_temp;
};

void MiscTest::notificationHistoryAndSignal() {
    auto &center = NotificationCenter::instance();
    const int before = center.history().size();
    QSignalSpy spy(&center, &NotificationCenter::notificationPosted);
    QVERIFY(spy.isValid());

    center.notify("test", "Title", "Message");
    QCOMPARE(spy.count(), 1);
    QCOMPARE(center.history().size(), before + 1);
    QCOMPARE(center.history().last().title, QStringLiteral("Title"));
}

void MiscTest::backupRestoresFiles() {
    QVERIFY(m_temp.isValid());
    const QString vault = m_temp.filePath("vault");
    const QString backups = m_temp.filePath("backups");
    const QString restored = m_temp.filePath("restored");
    QVERIFY(QDir().mkpath(vault + "/sub"));
    QVERIFY(QDir().mkpath(backups));
    QVERIFY(QDir().mkpath(restored));

    QFile file(vault + "/sub/note.txt");
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write("hello backup"), qint64(12));
    file.close();

    BackupService service;
    QSignalSpy backupSpy(&service, &BackupService::backupFinished);
    QVERIFY(backupSpy.isValid());
    service.createBackup(vault, backups);
    QVERIFY(backupSpy.wait(10000));
    QCOMPARE(backupSpy.at(0).at(0).toBool(), true);
    const QString backupDir = backupSpy.at(0).at(1).toString();
    QVERIFY(QFile::exists(backupDir + "/manifest.json"));

    QSignalSpy restoreSpy(&service, &BackupService::restoreFinished);
    QVERIFY(restoreSpy.isValid());
    service.restoreBackup(backupDir, restored);
    QVERIFY(restoreSpy.wait(10000));
    QCOMPARE(restoreSpy.at(0).at(0).toBool(), true);

    QFile restoredFile(restored + "/sub/note.txt");
    QVERIFY(restoredFile.open(QIODevice::ReadOnly));
    QCOMPARE(restoredFile.readAll(), QByteArray("hello backup"));
}

QTEST_MAIN(MiscTest)
#include "misc_tests.moc"
