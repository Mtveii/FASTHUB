#include "td_client.h"

#if defined(Q_OS_WIN)
#include <windows.h>
#else
#include <QLibrary>
#endif

#include <QJsonDocument>
#include <QJsonObject>
#include <QThread>

#include "infrastructure/logger.h"

namespace fasthub::providers::telegram {

namespace {

// tdjson C API signatures (https://core.telegram.org/tdlib/docs/td__json__client_8h.html)
using td_create_client_id_fn = int();
using td_send_fn = void(int, const char *);
using td_receive_fn = const char *(double);
using td_receive_timeout_fn = const char *(double);
using td_execute_fn = const char *(const char *);

constexpr const char *kTdJsonDllName = "tdjson.dll";

} // namespace

TdClient::TdClient() {
    m_available.store(loadLibrary());
    if (!isAvailable()) {
        infrastructure::Logger::instance().warn(
            "Telegram",
            "tdjson.dll not found - TDLib integration disabled, provider stays in mock mode.");
    }
}

TdClient::~TdClient() {
    // TDLib requires an explicit close and authorizationStateClosed before
    // its database is unloaded, otherwise the local cache can be corrupted.
    if (isAvailable() && m_running.load()) {
        send(QStringLiteral("{\"@type\":\"close\"}"));
        for (int i = 0; i < 100 && !m_closed.load(); ++i) {
            QThread::msleep(50); // bounded 5 s wait, never indefinite
        }
        if (!m_closed.load()) {
            infrastructure::Logger::instance().warn(
                "Telegram", "TDLib did not report authorizationStateClosed before shutdown.");
        }
    }
    m_running.store(false);
    // The receive loop uses a 2.5s timeout, so the thread exits promptly.
    if (m_receiveThread && m_receiveThread->joinable()) {
        m_receiveThread->join();
    }
#if defined(Q_OS_WIN)
    if (m_lib) {
        FreeLibrary(static_cast<HMODULE>(m_lib));
    }
#else
    m_library.reset();
    m_lib = nullptr;
#endif
}

bool TdClient::loadLibrary() {
#if defined(Q_OS_WIN)
    HMODULE lib = ::LoadLibraryA(kTdJsonDllName);
    if (!lib) {
        return false;
    }
    auto resolve = [lib](const char *name) -> void * {
        void *fn = reinterpret_cast<void *>(::GetProcAddress(lib, name));
        if (!fn) {
            infrastructure::Logger::instance().error(
                "Telegram", QString("tdjson export missing: %1").arg(name));
        }
        return fn;
    };
#else
    auto library = std::make_unique<QLibrary>(QStringLiteral("tdjson"));
    if (!library->load()) {
        infrastructure::Logger::instance().warn(
            "Telegram", "libtdjson not found - TDLib integration disabled.");
        return false;
    }
    auto resolve = [&library](const char *name) -> void * {
        QFunctionPointer fn = library->resolve(name);
        void *result = reinterpret_cast<void *>(fn);
        if (!result) {
            infrastructure::Logger::instance().error(
                "Telegram", QStringLiteral("tdjson export missing: %1").arg(name));
        }
        return result;
    };
#endif

    m_createClientId = resolve("td_create_client_id");
    m_sendFn = resolve("td_send");
    m_receiveFn = resolve("td_receive");
    m_executeFn = resolve("td_execute");

    if (!m_createClientId || !m_sendFn || !m_receiveFn || !m_executeFn) {
#if defined(Q_OS_WIN)
        FreeLibrary(lib);
#else
        library->unload();
#endif
        return false;
    }

#if defined(Q_OS_WIN)
    m_lib = lib;
#else
    m_library = std::move(library);
    m_lib = m_library.get();
#endif
    return true;
}

void TdClient::start(std::function<void(const QJsonObject &)> updateCallback) {
    if (!isAvailable() || m_running.load()) {
        return;
    }
    m_updateCallback = std::move(updateCallback);

    const int clientId = reinterpret_cast<td_create_client_id_fn *>(m_createClientId)();
    m_clientIdValue = clientId;

    m_closed.store(false);
    m_running.store(true);
    m_receiveThread = std::make_unique<std::thread>([this]() { receiveLoop(); });
}

void TdClient::send(const QString &jsonRequest) {
    if (!isAvailable())
        return;
    std::lock_guard<std::mutex> lock(m_sendMutex);
    const QByteArray payload = jsonRequest.toUtf8();
    reinterpret_cast<td_send_fn *>(m_sendFn)(m_clientIdValue, payload.constData());
}

void TdClient::execute(const QString &jsonRequest) {
    if (!isAvailable())
        return;
    const QByteArray payload = jsonRequest.toUtf8();
    reinterpret_cast<td_execute_fn *>(m_executeFn)(payload.constData());
}

void TdClient::receiveLoop() {
    auto receive = reinterpret_cast<td_receive_timeout_fn *>(m_receiveFn);
    while (m_running.load()) {
        // 2.5s timeout reduces wakeups while keeping shutdown latency bounded.
        const char *raw = receive(2.5);
        if (!raw) {
            continue;
        }

        const QJsonObject update = QJsonDocument::fromJson(QByteArray(raw)).object();
        if (update.value(QStringLiteral("@type")).toString() ==
                QStringLiteral("updateAuthorizationState") &&
            update.value(QStringLiteral("authorization_state"))
                    .toObject()
                    .value(QStringLiteral("@type"))
                    .toString() == QStringLiteral("authorizationStateClosed")) {
            m_closed.store(true);
            break;
        }
        if (m_updateCallback) {
            try {
                m_updateCallback(update);
            } catch (const std::exception &e) {
                infrastructure::Logger::instance().error(
                    "Telegram", QString("Update handler exception: %1").arg(e.what()));
            } catch (...) {
                infrastructure::Logger::instance().error("Telegram",
                                                         "Update handler unknown exception.");
            }
        }
    }
}

} // namespace fasthub::providers::telegram
