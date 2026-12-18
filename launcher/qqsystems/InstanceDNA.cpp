// SPDX-License-Identifier: GPL-3.0-only AND Apache-2.0

#include "InstanceDNA.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QDirIterator>
#include <QJsonArray>
#include <QMap>
#include <QMutexLocker>
#include <QJsonDocument>
#include <QSet>
#include <QStringList>

#include <algorithm>
#include <utility>

#include "minecraft/Component.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace QQSystems {
namespace {

constexpr qint64 HashChunkSize = 1024 * 1024;

QString categoryName(InstanceDNAArtifactCategory category)
{
    switch (category) {
        case InstanceDNAArtifactCategory::Mods:
            return QStringLiteral("mods");
        case InstanceDNAArtifactCategory::JarMods:
            return QStringLiteral("jarMods");
        case InstanceDNAArtifactCategory::ResourcePacks:
            return QStringLiteral("resourcePacks");
        case InstanceDNAArtifactCategory::ShaderPacks:
            return QStringLiteral("shaderPacks");
        case InstanceDNAArtifactCategory::TexturePacks:
            return QStringLiteral("texturePacks");
    }
    return QStringLiteral("unknown");
}

QString normalizeRelativePath(QString path)
{
    path = QDir::cleanPath(path);
    path.replace(QDir::separator(), '/');
    return path;
}

bool isWithin(const QString& canonicalParent, const QString& canonicalChild)
{
    QString prefix = canonicalParent;
    if (!prefix.endsWith(QDir::separator()))
        prefix += QDir::separator();
#ifdef Q_OS_WIN
    return canonicalChild.startsWith(prefix, Qt::CaseInsensitive);
#else
    return canonicalChild.startsWith(prefix, Qt::CaseSensitive);
#endif
}

Result<bool> isLinkOrReparsePoint(const QFileInfo& info)
{
    if (info.isSymLink())
        return true;
#ifdef Q_OS_WIN
    const auto path = info.absoluteFilePath();
    const DWORD attributes = GetFileAttributesW(reinterpret_cast<LPCWSTR>(path.utf16()));
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        return std::unexpected(QStringLiteral("Cannot inspect filesystem attributes for '%1'").arg(path));
    }
    return (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
#else
    return false;
#endif
}

bool isCancelled(const InstanceDNAScanOptions& options)
{
    return options.isCancelled && options.isCancelled();
}

QJsonObject componentToJson(const InstanceDNAComponent& component)
{
    return {
        { QStringLiteral("uid"), component.uid },
        { QStringLiteral("version"), component.version },
        { QStringLiteral("enabled"), component.enabled },
        { QStringLiteral("dependencyOnly"), component.dependencyOnly },
    };
}

QJsonObject javaToJson(const InstanceDNAJava& java)
{
    return {
        { QStringLiteral("available"), java.available },
        { QStringLiteral("version"), java.version },
        { QStringLiteral("majorVersion"), java.majorVersion },
    };
}

QJsonObject canonicalPayload(const InstanceDNAManifest& manifest)
{
    QJsonArray components;
    for (const auto& component : manifest.components)
        components.append(componentToJson(component));

    QJsonArray artifacts;
    for (const auto& artifact : manifest.artifacts) {
        artifacts.append(QJsonObject{
            { QStringLiteral("category"), categoryName(artifact.category) },
            { QStringLiteral("path"), artifact.relativePath },
            { QStringLiteral("size"), static_cast<double>(artifact.size) },
            { QStringLiteral("sha256"), artifact.sha256 },
        });
    }

    return {
        { QStringLiteral("schemaVersion"), manifest.schemaVersion },
        { QStringLiteral("instanceUuid"), manifest.instanceUuid },
        { QStringLiteral("minecraftVersion"), manifest.minecraftVersion },
        { QStringLiteral("components"), components },
        { QStringLiteral("java"), javaToJson(manifest.java) },
        { QStringLiteral("artifacts"), artifacts },
    };
}

QJsonObject warningToJson(const InstanceDNAWarning& warning)
{
    return {
        { QStringLiteral("code"), warning.code },
        { QStringLiteral("category"), categoryName(warning.category) },
        { QStringLiteral("path"), warning.relativePath },
    };
}

Result<QString> hashFile(
    const QString& filePath,
    const QString& canonicalPath,
    qint64 expectedSize,
    const QDateTime& expectedModified,
    const InstanceDNAScanOptions& options)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return std::unexpected(QStringLiteral("Cannot open selected artifact '%1': %2").arg(filePath, file.errorString()));
    }

    QCryptographicHash hash(QCryptographicHash::Sha256);
    while (true) {
        if (isCancelled(options))
            return std::unexpected(QStringLiteral("Instance DNA scan cancelled"));

        const QByteArray chunk = file.read(HashChunkSize);
        if (!chunk.isEmpty())
            hash.addData(chunk);

        if (file.error() != QFileDevice::NoError) {
            return std::unexpected(QStringLiteral("Read failed for selected artifact '%1': %2").arg(filePath, file.errorString()));
        }

        if (chunk.isEmpty()) {
            if (file.atEnd())
                break;
            return std::unexpected(QStringLiteral("Unexpected empty read while hashing '%1'").arg(filePath));
        }
    }

    const QFileInfo after(filePath);
    auto linkState = isLinkOrReparsePoint(after);
    if (!linkState)
        return std::unexpected(linkState.error());
    if (*linkState || !after.exists() || after.canonicalFilePath() != canonicalPath ||
        after.size() != expectedSize || after.lastModified() != expectedModified) {
        return std::unexpected(QStringLiteral("Selected artifact changed during DNA capture: '%1'").arg(filePath));
    }

    return QString::fromLatin1(hash.result().toHex());
}

QString artifactKey(InstanceDNAArtifactCategory category, const QString& path)
{
    return categoryName(category) + QLatin1Char('|') + path;
}

}  // namespace

QString instanceDNAArtifactCategoryName(InstanceDNAArtifactCategory category)
{
    return categoryName(category);
}

QJsonObject InstanceDNAManifest::toJson() const
{
    auto object = canonicalPayload(*this);
    object.insert(QStringLiteral("capturedAtUtc"), capturedAtUtc.toUTC().toString(Qt::ISODateWithMs));

    QJsonArray warningsArray;
    for (const auto& warning : warnings)
        warningsArray.append(warningToJson(warning));
    object.insert(QStringLiteral("warnings"), warningsArray);
    object.insert(QStringLiteral("fingerprint"), fingerprint);
    return object;
}

InstanceDNARequest makeInstanceDNARequest(MinecraftInstance& instance, const InstanceDNAScanOptions& options)
{
    InstanceDNARequest request;
    request.instanceRoot = instance.instanceRoot();
    request.instanceUuid = instance.uuid();
    request.options = options;
    request.capturedAtUtc = QDateTime::currentDateTimeUtc();

    auto* profile = instance.getPackProfile();
    if (profile) {
        request.minecraftVersion = profile->getComponentVersion(QStringLiteral("net.minecraft"));
        for (int i = 0; i < profile->rowCount(); ++i) {
            auto component = profile->getComponent(static_cast<size_t>(i));
            if (!component)
                continue;
            request.components.append({
                component->getID(),
                component->getVersion(),
                component->isEnabled(),
                component->m_dependencyOnly,
            });
        }
    } else {
        request.initialWarnings.append({
            QStringLiteral("component-profile-unavailable"),
            InstanceDNAArtifactCategory::Mods,
            {},
        });
    }

    const JavaVersion javaVersion = instance.getJavaVersion();
    request.java.available = !javaVersion.toString().isEmpty();
    request.java.version = request.java.available ? javaVersion.toString() : QString();
    request.java.majorVersion = request.java.available ? javaVersion.major() : 0;

    request.artifactRoots = {
        { InstanceDNAArtifactCategory::Mods, instance.modsRoot() },
        { InstanceDNAArtifactCategory::JarMods, instance.jarModsDir() },
        { InstanceDNAArtifactCategory::ResourcePacks, instance.resourcePacksDir() },
        { InstanceDNAArtifactCategory::ShaderPacks, instance.shaderPacksDir() },
        { InstanceDNAArtifactCategory::TexturePacks, instance.texturePacksDir() },
    };

    std::sort(request.components.begin(), request.components.end(), [](const auto& left, const auto& right) {
        return left.uid < right.uid;
    });
    return request;
}

Result<InstanceDNAManifest> createInstanceDNAManifest(const InstanceDNARequest& request)
{
    if (request.instanceUuid.trimmed().isEmpty())
        return std::unexpected(QStringLiteral("Instance DNA requires a stable instance UUID"));
    if (request.options.maxFileCount <= 0 || request.options.maxDirectoryCount <= 0 ||
        request.options.maxEntryCount <= 0 || request.options.maxTotalBytes <= 0) {
        return std::unexpected(QStringLiteral("Instance DNA scan limits must be positive"));
    }
    if (isCancelled(request.options))
        return std::unexpected(QStringLiteral("Instance DNA scan cancelled"));

    const QFileInfo instanceInfo(request.instanceRoot);
    if (!instanceInfo.exists() || !instanceInfo.isDir())
        return std::unexpected(QStringLiteral("Instance root does not exist or is not a directory"));
    auto instanceLinkState = isLinkOrReparsePoint(instanceInfo);
    if (!instanceLinkState)
        return std::unexpected(instanceLinkState.error());
    if (*instanceLinkState)
        return std::unexpected(QStringLiteral("Instance root is a symbolic link or reparse point"));

    const QString canonicalInstanceRoot = instanceInfo.canonicalFilePath();
    if (canonicalInstanceRoot.isEmpty())
        return std::unexpected(QStringLiteral("Cannot resolve canonical instance root"));

    InstanceDNAManifest manifest;
    manifest.instanceUuid = request.instanceUuid;
    manifest.capturedAtUtc = request.capturedAtUtc.isValid() ? request.capturedAtUtc.toUTC() : QDateTime::currentDateTimeUtc();
    manifest.minecraftVersion = request.minecraftVersion;
    manifest.components = request.components;
    manifest.java = request.java;
    manifest.warnings = request.initialWarnings;

    QSet<QString> seenArtifacts;
    qint64 totalBytes = 0;
    qint64 directoriesVisited = 0;
    qint64 entriesVisited = 0;

    for (const auto& artifactRoot : request.artifactRoots) {
        if (isCancelled(request.options))
            return std::unexpected(QStringLiteral("Instance DNA scan cancelled"));

        if (!QDir::isAbsolutePath(artifactRoot.absolutePath))
            return std::unexpected(QStringLiteral("Allowlisted artifact roots must be absolute paths"));

        const QFileInfo rootInfo(artifactRoot.absolutePath);
        if (!rootInfo.exists() || !rootInfo.isDir()) {
            manifest.warnings.append({
                QStringLiteral("artifact-root-unavailable"),
                artifactRoot.category,
                {},
            });
            continue;
        }

        auto rootLinkState = isLinkOrReparsePoint(rootInfo);
        if (!rootLinkState)
            return std::unexpected(rootLinkState.error());
        if (*rootLinkState) {
            manifest.warnings.append({
                QStringLiteral("artifact-root-link-omitted"),
                artifactRoot.category,
                {},
            });
            continue;
        }

        const QString canonicalArtifactRoot = rootInfo.canonicalFilePath();
        if (canonicalArtifactRoot.isEmpty() || !isWithin(canonicalInstanceRoot, canonicalArtifactRoot)) {
            return std::unexpected(QStringLiteral("Allowlisted artifact root escapes the instance root"));
        }

        QStringList pendingDirectories{ canonicalArtifactRoot };
        while (!pendingDirectories.isEmpty()) {
            if (isCancelled(request.options))
                return std::unexpected(QStringLiteral("Instance DNA scan cancelled"));

            if (++directoriesVisited > request.options.maxDirectoryCount)
                return std::unexpected(QStringLiteral("Instance DNA directory-count limit exceeded"));

            const QString currentDirectory = pendingDirectories.takeLast();
            QDirIterator entries(
                currentDirectory,
                QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System);
            while (entries.hasNext()) {
                if (isCancelled(request.options))
                    return std::unexpected(QStringLiteral("Instance DNA scan cancelled"));
                if (++entriesVisited > request.options.maxEntryCount)
                    return std::unexpected(QStringLiteral("Instance DNA entry-count limit exceeded"));

                const QFileInfo entry(entries.next());

                auto linkState = isLinkOrReparsePoint(entry);
                if (!linkState)
                    return std::unexpected(linkState.error());

                const QString canonicalEntry = entry.canonicalFilePath();
                const QString relativePath = normalizeRelativePath(
                    QDir(canonicalInstanceRoot).relativeFilePath(entry.absoluteFilePath()));

                if (*linkState) {
                    manifest.warnings.append({
                        QStringLiteral("filesystem-link-omitted"),
                        artifactRoot.category,
                        relativePath,
                    });
                    continue;
                }

                if (canonicalEntry.isEmpty() || !isWithin(canonicalArtifactRoot, canonicalEntry) ||
                    !isWithin(canonicalInstanceRoot, canonicalEntry)) {
                    manifest.warnings.append({
                        QStringLiteral("path-outside-allowlisted-root-omitted"),
                        artifactRoot.category,
                        relativePath,
                    });
                    continue;
                }

                if (entry.isDir()) {
                    pendingDirectories.append(canonicalEntry);
                    continue;
                }
                if (!entry.isFile())
                    continue;

                if (relativePath.isEmpty() || relativePath == QStringLiteral("..") ||
                    relativePath.startsWith(QStringLiteral("../")) || QDir::isAbsolutePath(relativePath)) {
                    return std::unexpected(QStringLiteral("Invalid relative path encountered during DNA scan"));
                }

                const QString key = artifactKey(artifactRoot.category, relativePath);
                if (seenArtifacts.contains(key))
                    return std::unexpected(QStringLiteral("Duplicate normalized artifact path in allowlist"));
                if (manifest.artifacts.size() >= request.options.maxFileCount)
                    return std::unexpected(QStringLiteral("Instance DNA file-count limit exceeded"));

                const qint64 size = entry.size();
                if (size < 0 || totalBytes > request.options.maxTotalBytes - size)
                    return std::unexpected(QStringLiteral("Instance DNA total-size limit exceeded"));

                auto digest = hashFile(
                    entry.absoluteFilePath(), canonicalEntry, size, entry.lastModified(), request.options);
                if (!digest) {
                    if (isCancelled(request.options))
                        return std::unexpected(QStringLiteral("Instance DNA scan cancelled"));
                    return std::unexpected(digest.error());
                }

                seenArtifacts.insert(key);
                manifest.artifacts.append({
                    artifactRoot.category,
                    relativePath,
                    size,
                    *digest,
                });
                totalBytes += size;
            }
        }
    }

    std::sort(manifest.components.begin(), manifest.components.end(), [](const auto& left, const auto& right) {
        return left.uid < right.uid;
    });
    std::sort(manifest.artifacts.begin(), manifest.artifacts.end(), [](const auto& left, const auto& right) {
        const auto leftCategory = categoryName(left.category);
        const auto rightCategory = categoryName(right.category);
        if (leftCategory != rightCategory)
            return leftCategory < rightCategory;
        return left.relativePath < right.relativePath;
    });
    std::sort(manifest.warnings.begin(), manifest.warnings.end(), [](const auto& left, const auto& right) {
        if (left.code != right.code)
            return left.code < right.code;
        if (left.category != right.category)
            return categoryName(left.category) < categoryName(right.category);
        return left.relativePath < right.relativePath;
    });

    const QByteArray payload = QJsonDocument(canonicalPayload(manifest)).toJson(QJsonDocument::Compact);
    manifest.fingerprint = QString::fromLatin1(
        QCryptographicHash::hash(payload, QCryptographicHash::Sha256).toHex());
    return manifest;
}

InstanceDNAComparison compareInstanceDNAManifests(
    const InstanceDNAManifest& before,
    const InstanceDNAManifest& after)
{
    InstanceDNAComparison comparison;
    comparison.instanceIdentityChanged = before.instanceUuid != after.instanceUuid;
    comparison.minecraftVersionChanged = before.minecraftVersion != after.minecraftVersion;
    comparison.javaChanged = before.java.available != after.java.available ||
                             before.java.version != after.java.version ||
                             before.java.majorVersion != after.java.majorVersion;

    QMap<QString, InstanceDNAComponent> beforeComponents;
    QMap<QString, InstanceDNAComponent> afterComponents;
    for (const auto& component : before.components)
        beforeComponents.insert(component.uid, component);
    for (const auto& component : after.components)
        afterComponents.insert(component.uid, component);

    QSet<QString> componentIds;
    for (auto it = beforeComponents.cbegin(); it != beforeComponents.cend(); ++it)
        componentIds.insert(it.key());
    for (auto it = afterComponents.cbegin(); it != afterComponents.cend(); ++it)
        componentIds.insert(it.key());

    QStringList sortedComponentIds = componentIds.values();
    std::sort(sortedComponentIds.begin(), sortedComponentIds.end());
    for (const auto& uid : sortedComponentIds) {
        const bool hadBefore = beforeComponents.contains(uid);
        const bool hasAfter = afterComponents.contains(uid);
        if (!hadBefore) {
            comparison.components.append({ InstanceDNAChangeKind::Added, uid, {}, afterComponents.value(uid).version });
        } else if (!hasAfter) {
            comparison.components.append({ InstanceDNAChangeKind::Removed, uid, beforeComponents.value(uid).version, {} });
        } else {
            const auto oldComponent = beforeComponents.value(uid);
            const auto newComponent = afterComponents.value(uid);
            if (oldComponent.version != newComponent.version || oldComponent.enabled != newComponent.enabled ||
                oldComponent.dependencyOnly != newComponent.dependencyOnly) {
                comparison.components.append({
                    InstanceDNAChangeKind::Changed,
                    uid,
                    oldComponent.version,
                    newComponent.version,
                    oldComponent.enabled,
                    newComponent.enabled,
                    oldComponent.dependencyOnly,
                    newComponent.dependencyOnly,
                });
            }
        }
    }

    QMap<QString, InstanceDNAArtifact> beforeArtifacts;
    QMap<QString, InstanceDNAArtifact> afterArtifacts;
    for (const auto& artifact : before.artifacts)
        beforeArtifacts.insert(artifactKey(artifact.category, artifact.relativePath), artifact);
    for (const auto& artifact : after.artifacts)
        afterArtifacts.insert(artifactKey(artifact.category, artifact.relativePath), artifact);

    QSet<QString> artifactIds;
    for (auto it = beforeArtifacts.cbegin(); it != beforeArtifacts.cend(); ++it)
        artifactIds.insert(it.key());
    for (auto it = afterArtifacts.cbegin(); it != afterArtifacts.cend(); ++it)
        artifactIds.insert(it.key());

    QStringList sortedArtifactIds = artifactIds.values();
    std::sort(sortedArtifactIds.begin(), sortedArtifactIds.end());
    for (const auto& key : sortedArtifactIds) {
        const bool hadBefore = beforeArtifacts.contains(key);
        const bool hasAfter = afterArtifacts.contains(key);
        if (!hadBefore) {
            const auto artifact = afterArtifacts.value(key);
            comparison.artifacts.append({
                InstanceDNAChangeKind::Added, artifact.category, artifact.relativePath, {}, artifact.sha256
            });
        } else if (!hasAfter) {
            const auto artifact = beforeArtifacts.value(key);
            comparison.artifacts.append({
                InstanceDNAChangeKind::Removed, artifact.category, artifact.relativePath, artifact.sha256, {}
            });
        } else {
            const auto oldArtifact = beforeArtifacts.value(key);
            const auto newArtifact = afterArtifacts.value(key);
            if (oldArtifact.sha256 != newArtifact.sha256 || oldArtifact.size != newArtifact.size) {
                comparison.artifacts.append({
                    InstanceDNAChangeKind::Changed,
                    newArtifact.category,
                    newArtifact.relativePath,
                    oldArtifact.sha256,
                    newArtifact.sha256,
                });
            }
        }
    }

    return comparison;
}

InstanceDNATask::InstanceDNATask(InstanceDNARequest request)
    : Task(false), m_request(std::move(request))
{
    setAbortable(true);
    m_request.options.isCancelled = [this] {
        return m_cancelRequested.load(std::memory_order_relaxed);
    };
}

bool InstanceDNATask::abort()
{
    if (!isRunning())
        return false;
    m_cancelRequested.store(true, std::memory_order_relaxed);
    return true;
}

std::optional<InstanceDNAManifest> InstanceDNATask::result() const
{
    QMutexLocker locker(&m_resultMutex);
    return m_result;
}

void InstanceDNATask::executeTask()
{
    setStatus(QStringLiteral("Creating Instance DNA manifest"));
    auto manifest = createInstanceDNAManifest(m_request);
    if (m_cancelRequested.load(std::memory_order_relaxed)) {
        emitAborted();
        return;
    }
    if (!manifest) {
        emitFailed(manifest.error());
        return;
    }

    {
        QMutexLocker locker(&m_resultMutex);
        m_result = std::move(*manifest);
    }
    emitSucceeded();
}

}  // namespace QQSystems
