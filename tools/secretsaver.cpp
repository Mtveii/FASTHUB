#include <QCoreApplication>
#include <iostream>

#include "infrastructure/secure_storage.h"

/// @brief One-shot secret writer: secretsaver <key> <value>
///        Stores into the DPAPI-protected secrets.ini used by SecureStorage.
int main(int argc, char* argv[]) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QCoreApplication app(argc, argv);

    if (argc < 3) {
        std::cerr << "usage: secretsaver <key> <value>\n";
        return 2;
    }

    fasthub::infrastructure::SecureStorage storage;
    const std::string key = argv[1];
    const std::string value = argv[2];

    if (!storage.setSecret(key, value)) {
        std::cerr << "failed to store secret\n";
        return 1;
    }
    std::cout << "secret stored: " << key << "\n";
    return 0;
}
