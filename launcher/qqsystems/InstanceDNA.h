// SPDX-License-Identifier: GPL-3.0-only AND Apache-2.0

#pragma once

#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QMutex>
#include <QString>

#include <atomic>
#include <functional>
#include <optional>

#include "Result.h"
#include "tasks/Task.h"

class MinecraftInstance;

namespace QQSystems {

enum class InstanceDNAArtifactCategory {
    Mods,
    JarMods,
    ResourcePacks,
    ShaderPacks,
    TexturePacks,
};

enum class InstanceDNAChangeKind {
    Added,
    Removed,
    Changed,
};

struct InstanceDNAComponent {
    QString uid;
    QString version;
    bool enabled = true;
    bool dependencyOnly = false;
};

struct InstanceDNAJava {
    bool available = false;
    QString version;
    int majorVersion = 0;
};

struct InstanceDNAArtifactRoot {
    InstanceDNAArtifactCategory category;
    QString absolutePath;
};

struct InstanceDNAWarning {
    QString code;
    QString category;
    QString relativePath;
};

struct InstanceDNAArtifact {
    InstanceDNAArtifactCategory category;
    QString relativePath;
    qint64 size = 0;
    QString sha256;
};

struct InstanceDNAScanOptions {
    qint64 maxFileCount = 100000;
    qint64 maxDirectoryCount = 100000;
    qint64 maxEntryCount = 250000;
    qint64 maxTotalBytes = 8LL * 1024 * 1024 * 1024;
    std::function<bool()> isCancelled;
};

struct InstanceDNARequest {
    QString instanceRoot;
    QString instanceUuid;
    QString minecraftVersion;
    QList<InstanceDNAComponent> components;
    InstanceDNAJava java;
    QList<InstanceDNAArtifactRoot> artifactRoots;
    QList<InstanceDNAWarning> initialWarnings;
    QDateTime capturedAtUtc;
    InstanceDNAScanOptions options;
};

struct InstanceDNAManifest {
    int schemaVersion = 1;
    QString instanceUuid;
    QDateTime capturedAtUtc;
    QString minecraftVersion;
    QList<InstanceDNAComponent> components;
    InstanceDNAJava java;
    QList<InstanceDNAArtifact> artifacts;
    QList<InstanceDNAWarning> warnings;
    QString fingerprint;

    QJsonObject toJson() const;
};

struct InstanceDNAComponentChange {
    InstanceDNAChangeKind kind;
    QString uid;
    QString previousVersion;
    QString currentVersion;
    bool previousEnabled = true;
    bool currentEnabled = true;
    bool previousDependencyOnly = false;
    bool currentDependencyOnly = false;
};

struct InstanceDNAArtifactChange {
    InstanceDNAChangeKind kind;
    InstanceDNAArtifactCategory category;
    QString relativePath;
    QString previousSha256;
    QString currentSha256;
    qint64 previousSize = 0;
    qint64 currentSize = 0;
};

struct InstanceDNAComparison {
    bool instanceIdentityChanged = false;
    bool minecraftVersionChanged = false;
    bool javaChanged = false;
    QList<InstanceDNAComponentChange> components;
    QList<InstanceDNAArtifactChange> artifacts;
};

QString instanceDNAArtifactCategoryName(InstanceDNAArtifactCategory category);

/**
 * Builds typed DNA inputs from Prism's existing instance, component and Java APIs.
 * Only dedicated mod/resource directories are included; config roots are not scanned.
 */
InstanceDNARequest makeInstanceDNARequest(
    MinecraftInstance& instance,
    const InstanceDNAScanOptions& options = {});

/**
 * Creates a read-only deterministic manifest from Prism's category-specific artifact directories.
 * The service enforces category-to-directory mapping; callers cannot relabel config or other paths.
 */
Result<InstanceDNAManifest> createInstanceDNAManifest(const InstanceDNARequest& request);

Result<InstanceDNAManifest> parseInstanceDNAManifest(const QJsonObject& json);

Result<InstanceDNAComparison> compareInstanceDNAManifests(
    const InstanceDNAManifest& before,
    const InstanceDNAManifest& after);

/**
 * Task adapter with cooperative cancellation.
 * Submit it through Prism's task runner for background execution; calling start()
 * directly executes on the calling thread. The result is available after finished/succeeded.
 */
class InstanceDNATask final : public Task {
    Q_OBJECT

public:
    using Ptr = shared_qobject_ptr<InstanceDNATask>;

    explicit InstanceDNATask(InstanceDNARequest request);

    bool abort() override;
    std::optional<InstanceDNAManifest> result() const;

protected:
    void executeTask() override;

private:
    InstanceDNARequest m_request;
    std::atomic_bool m_cancelRequested{ false };
    mutable QMutex m_resultMutex;
    std::optional<InstanceDNAManifest> m_result;
};

}  // namespace QQSystems
