#include "secure_storage.h"

#include <QByteArray>
#include <QDir>
#include <QSettings>
#include <QStandardPaths>

#include "infrastructure/logger.h"

#if defined(Q_OS_WIN)
#include <windows.h>
#include <wincrypt.h>
#endif

namespace fasthub::infrastructure {

SecureStorage::SecureStorage() = default;

QString SecureStorage::getStoragePath() const {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + QStringLiteral("/secrets.ini");
}

bool SecureStorage::setSecret(const std::string &key, const std::string &value) {
    if (key.empty()) {
        return false;
    }
#if defined(Q_OS_WIN)
    DATA_BLOB inBlob;
    inBlob.pbData = const_cast<BYTE *>(reinterpret_cast<const BYTE *>(value.data()));
    inBlob.cbData = static_cast<DWORD>(value.size());

    DATA_BLOB outBlob;
    if (!CryptProtectData(&inBlob, L"FastHub Secret", nullptr, nullptr, nullptr, 0, &outBlob)) {
        return false;
    }
    QByteArray encrypted(reinterpret_cast<const char *>(outBlob.pbData), outBlob.cbData);
    LocalFree(outBlob.pbData);

    QSettings settings(getStoragePath(), QSettings::IniFormat);
    settings.setValue(QString::fromStdString(key), encrypted.toBase64());
    settings.sync();
    if (settings.status() != QSettings::NoError) {
        infrastructure::Logger::instance().error(
            "Storage", QStringLiteral("Failed to persist secret: ") + QString::fromStdString(key));
        return false;
    }
    return true;
#else
    // No approved secure backend on Unix yet. Never fall back to plaintext.
    Q_UNUSED(value);
    static bool warned = false;
    if (!warned) {
        warned = true;
        infrastructure::Logger::instance().warn(
            "Storage", "No secure secret storage on this platform; providers stay in mock mode.");
    }
    return false;
#endif
}

std::optional<std::string> SecureStorage::getSecret(const std::string &key) {
    if (key.empty()) {
        return std::nullopt;
    }
#if defined(Q_OS_WIN)
    QSettings settings(getStoragePath(), QSettings::IniFormat);
    if (!settings.contains(QString::fromStdString(key))) {
        return std::nullopt;
    }
    QByteArray encrypted =
        QByteArray::fromBase64(settings.value(QString::fromStdString(key)).toByteArray());
    if (encrypted.isEmpty()) {
        return std::nullopt;
    }

    DATA_BLOB inBlob;
    inBlob.pbData = reinterpret_cast<BYTE *>(encrypted.data());
    inBlob.cbData = static_cast<DWORD>(encrypted.size());
    DATA_BLOB outBlob;
    if (!CryptUnprotectData(&inBlob, nullptr, nullptr, nullptr, nullptr, 0, &outBlob)) {
        infrastructure::Logger::instance().warn(
            "Storage", QStringLiteral("Failed to decrypt secret '%1' (err %2)")
                           .arg(QString::fromStdString(key))
                           .arg(GetLastError()));
        return std::nullopt;
    }
    std::string result(reinterpret_cast<char *>(outBlob.pbData), outBlob.cbData);
    LocalFree(outBlob.pbData);
    return result;
#else
    Q_UNUSED(key);
    return std::nullopt;
#endif
}

bool SecureStorage::removeSecret(const std::string &key) {
    if (key.empty()) {
        return false;
    }
    QSettings settings(getStoragePath(), QSettings::IniFormat);
    settings.remove(QString::fromStdString(key));
    settings.sync();
    return settings.status() == QSettings::NoError;
}

} // namespace fasthub::infrastructure
