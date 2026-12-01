#include "plugin_manager.h"
#include "infrastructure/logger.h"

namespace fasthub::plugins {

PluginManager &PluginManager::instance() {
    static PluginManager s_instance;
    return s_instance;
}

bool PluginManager::registerPlugin(std::shared_ptr<core::IPlugin> plugin, bool approvedByUser) {
    if (!plugin || !approvedByUser) {
        infrastructure::Logger::instance().warn(
            "Plugins", "Plugin registration rejected or not approved by user.");
        return false;
    }

    // A misbehaving plugin must never take the whole application down
    // (AGENTS.md §2.3): read the manifest inside try and cache it, so later
    // logging / UI listing never calls into plugin code again.
    core::PluginManifest manifest;
    try {
        manifest = plugin->getManifest();
    } catch (const std::exception &e) {
        infrastructure::Logger::instance().error(
            "Plugins", QStringLiteral("Plugin getManifest() threw: %1").arg(e.what()));
        return false;
    } catch (...) {
        infrastructure::Logger::instance().error("Plugins",
                                                 "Plugin getManifest() threw unknown exception.");
        return false;
    }

    try {
        plugin->initialize();
    } catch (const std::exception &e) {
        infrastructure::Logger::instance().error(
            "Plugins",
            QStringLiteral("Plugin '%1' threw during initialize(): %2")
                .arg(QString::fromStdString(manifest.name), QString::fromUtf8(e.what())));
        return false;
    } catch (...) {
        infrastructure::Logger::instance().error(
            "Plugins", QStringLiteral("Plugin '%1' threw unknown exception during initialize().")
                           .arg(QString::fromStdString(manifest.name)));
        return false;
    }

    m_plugins.push_back(plugin);
    m_manifests.push_back(std::move(manifest));
    infrastructure::Logger::instance().info(
        "Plugins", QStringLiteral("Plugin registered successfully: %1")
                       .arg(QString::fromStdString(m_manifests.back().name)));
    return true;
}

void PluginManager::shutdownAll() {
    for (size_t i = 0; i < m_plugins.size(); ++i) {
        const auto &plugin = m_plugins[i];
        if (!plugin)
            continue;
        const QString name = i < m_manifests.size() ? QString::fromStdString(m_manifests[i].name)
                                                    : QStringLiteral("unknown");
        try {
            plugin->shutdown();
        } catch (const std::exception &e) {
            infrastructure::Logger::instance().error(
                "Plugins", QStringLiteral("Plugin '%1' threw during shutdown(): %2")
                               .arg(name, QString::fromUtf8(e.what())));
        } catch (...) {
            infrastructure::Logger::instance().error(
                "Plugins",
                QStringLiteral("Plugin '%1' threw unknown exception during shutdown().").arg(name));
        }
    }
    m_plugins.clear();
    m_manifests.clear();
}

std::vector<core::PluginManifest> PluginManager::getLoadedPlugins() const { return m_manifests; }

} // namespace fasthub::plugins
