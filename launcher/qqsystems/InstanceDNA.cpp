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
#include <QRegularExpression>
#include <QStringList>

#include <algorithm>
#include <cmath>
#include <limits>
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
    path.replace('\\', '/');
    return path;
}

Result<InstanceDNAArtifactCategory> categoryFromName(const QString& name)
{
    if (name == QStringLiteral("mods"))
        return InstanceDNAArtifactCategory::Mods;
    if (name == QStringLiteral("jarMods"))
        return InstanceDNAArtifactCategory::JarMods;
    if (name == QStringLiteral("resourcePacks"))
        return InstanceDNAArtifactCategory::ResourcePacks;
    if (name == QStringLiteral("shaderPacks"))
        return InstanceDNAArtifactCategory::ShaderPacks;
    if (name == QStringLiteral("texturePacks"))
        return InstanceDNAArtifactCategory::TexturePacks;
    return std::unexpected(QStringLiteral("Unsupported Instance DNA artifact category"));
}

bool isSafeRelativePath(const QString& path, bool allowEmpty = false)
{
    if (path.isEmpty())
        return allowEmpty;
    if (QDir::isAbsolutePath(path) || normalizeRelativePath(path) != path)
        return false;
    const auto parts = path.split('/', Qt::SkipEmptyParts);
    return !parts.isEmpty() && std::none_of(parts.cbegin(), parts.cend(), [](const QString& part) {
        return part == QStringLiteral(".") || part == QStringLiteral("..");
    });
}

bool isWithin(const QString& canonicalParent, const QString& canonicalChild)
{
    QString prefix = QDir::cleanPath(canonicalParent);
    QString child = QDir::cleanPath(canonicalChild);
    prefix.replace('\\', '/');
    child.replace('\\', '/');
    if (!prefix.endsWith(QLatin1Char('/')))
        prefix += QLatin1Char('/');
#ifdef Q_OS_WIN
    return child.startsWith(prefix, Qt::CaseInsensitive);
#else
    return child.startsWith(prefix, Qt::CaseSensitive);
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

QString expectedArtifactRootPath(InstanceDNAArtifactCategory category, const QString& instanceRoot)
{
    const QDir instanceDirectory(instanceRoot);
    switch (category) {
        case InstanceDNAArtifactCategory::JarMods:
            return QDir::cleanPath(instanceDirectory.filePath(QStringLiteral("jarmods")));
        case InstanceDNAArtifactCategory::Mods:
        case InstanceDNAArtifactCategory::ResourcePacks:
        case InstanceDNAArtifactCategory::ShaderPacks:
        case InstanceDNAArtifactCategory::TexturePacks: {
            const QFileInfo minecraftDirectory(instanceDirectory.filePath(QStringLiteral("minecraft")));
            const QFileInfo dotMinecraftDirectory(instanceDirectory.filePath(QStringLiteral(".minecraft")));
            const QString gameDirectory = dotMinecraftDirectory.exists() && !minecraftDirectory.exists()
                ? dotMinecraftDirectory.filePath()
                : minecraftDirectory.filePath();
            QString child;
            switch (category) {
                case InstanceDNAArtifactCategory::Mods: child = QStringLiteral("mods"); break;
                case InstanceDNAArtifactCategory::ResourcePacks: child = QStringLiteral("resourcepacks"); break;
                case InstanceDNAArtifactCategory::ShaderPacks: child = QStringLiteral("shaderpacks"); break;
                case InstanceDNAArtifactCategory::TexturePacks: child = QStringLiteral("texturepacks"); break;
                case InstanceDNAArtifactCategory::JarMods: break;
            }
            return QDir::cleanPath(QDir(gameDirectory).filePath(child));
        }
    }
    return {};
}

bool sameFilesystemPath(const QString& left, const QString& right)
{
#ifdef Q_OS_WIN
    return QDir::cleanPath(QFileInfo(left).absoluteFilePath()).compare(
        QDir::cleanPath(QFileInfo(right).absoluteFilePath()), Qt::CaseInsensitive) == 0;
#else
    return QDir::cleanPath(QFileInfo(left).absoluteFilePath()) ==
        QDir::cleanPath(QFileInfo(right).absoluteFilePath());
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
    auto sortedComponents = manifest.components;
    std::sort(sortedComponents.begin(), sortedComponents.end(), [](const auto& left, const auto& right) {
        return left.uid < right.uid;
    });

    QJsonArray components;
    for (const auto& component : sortedComponents)
        components.append(componentToJson(component));

    auto sortedArtifacts = manifest.artifacts;
    std::sort(sortedArtifacts.begin(), sortedArtifacts.end(), [](const auto& left, const auto& right) {
        const auto leftCategory = categoryName(left.category);
        const auto rightCategory = categoryName(right.category);
        if (leftCategory != rightCategory)
            return leftCategory < rightCategory;
        return left.relativePath < right.relativePath;
    });

    QJsonArray artifacts;
    for (const auto& artifact : sortedArtifacts) {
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
        { QStringLiteral("category"), warning.category },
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
    // Open the already-resolved target, not the original directory entry path.
    // This narrows the window in which a replaced symlink could redirect the read.
    QFile file(canonicalPath);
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

    auto sortedWarnings = warnings;
    std::sort(sortedWarnings.begin(), sortedWarnings.end(), [](const auto& left, const auto& right) {
        if (left.code != right.code)
            return left.code < right.code;
        if (left.category != right.category)
            return left.category < right.category;
        return left.relativePath < right.relativePath;
    });

    QJsonArray warningsArray;
    for (const auto& warning : sortedWarnings)
        warningsArray.append(warningToJson(warning));
    object.insert(QStringLiteral("warnings"), warningsArray);
    object.insert(QStringLiteral("fingerprint"), fingerprint);
    return object;
}

Result<InstanceDNAManifest> parseInstanceDNAManifest(const QJsonObject& json)
{
    const auto schemaValue = json.value(QStringLiteral("schemaVersion"));
    if (!schemaValue.isDouble() || schemaValue.toDouble() != 1.0)
        return std::unexpected(QStringLiteral("Unsupported or missing Instance DNA schema version"));

    const auto stringField = [&json](const QString& key) -> Result<QString> {
        const auto value = json.value(key);
        if (!value.isString())
            return std::unexpected(QStringLiteral("Invalid or missing Instance DNA field: %1").arg(key));
        return value.toString();
    };

    InstanceDNAManifest manifest;
    manifest.schemaVersion = 1;
    TRY_INTO(manifest.instanceUuid, stringField(QStringLiteral("instanceUuid")));
    TRY_INTO(manifest.minecraftVersion, stringField(QStringLiteral("minecraftVersion")));
    QString capturedAt;
    TRY_INTO(capturedAt, stringField(QStringLiteral("capturedAtUtc")));
    if (manifest.instanceUuid.trimmed().isEmpty())
        return std::unexpected(QStringLiteral("Instance DNA UUID is empty"));
    manifest.capturedAtUtc = QDateTime::fromString(capturedAt, Qt::ISODateWithMs);
    if (!manifest.capturedAtUtc.isValid())
        return std::unexpected(QStringLiteral("Invalid Instance DNA capture timestamp"));
    manifest.capturedAtUtc = manifest.capturedAtUtc.toUTC();

    QString fingerprint;
    TRY_INTO(fingerprint, stringField(QStringLiteral("fingerprint")));
    static const QRegularExpression digestPattern(QStringLiteral("^[0-9a-f]{64}$"));
    if (!digestPattern.match(fingerprint).hasMatch())
        return std::unexpected(QStringLiteral("Invalid Instance DNA fingerprint encoding"));
    manifest.fingerprint = fingerprint;

    const auto componentsValue = json.value(QStringLiteral("components"));
    if (!componentsValue.isArray())
        return std::unexpected(QStringLiteral("Instance DNA components must be an array"));
    QSet<QString> componentIds;
    for (const auto& value : componentsValue.toArray()) {
        if (!value.isObject())
            return std::unexpected(QStringLiteral("Invalid Instance DNA component record"));
        const auto object = value.toObject();
        const auto uid = object.value(QStringLiteral("uid"));
        const auto version = object.value(QStringLiteral("version"));
        const auto enabled = object.value(QStringLiteral("enabled"));
        const auto dependencyOnly = object.value(QStringLiteral("dependencyOnly"));
        if (!uid.isString() || uid.toString().trimmed().isEmpty() || !version.isString() ||
            !enabled.isBool() || !dependencyOnly.isBool()) {
            return std::unexpected(QStringLiteral("Malformed Instance DNA component record"));
        }
        if (componentIds.contains(uid.toString()))
            return std::unexpected(QStringLiteral("Duplicate Instance DNA component UID"));
        componentIds.insert(uid.toString());
        manifest.components.append({
            uid.toString(), version.toString(), enabled.toBool(), dependencyOnly.toBool()
        });
    }

    const auto javaValue = json.value(QStringLiteral("java"));
    if (!javaValue.isObject())
        return std::unexpected(QStringLiteral("Instance DNA Java metadata must be an object"));
    const auto javaObject = javaValue.toObject();
    const auto javaAvailable = javaObject.value(QStringLiteral("available"));
    const auto javaVersion = javaObject.value(QStringLiteral("version"));
    const auto javaMajor = javaObject.value(QStringLiteral("majorVersion"));
    if (!javaAvailable.isBool() || !javaVersion.isString() || !javaMajor.isDouble() ||
        javaMajor.toDouble() < 0 || javaMajor.toDouble() > std::numeric_limits<int>::max() ||
        std::floor(javaMajor.toDouble()) != javaMajor.toDouble()) {
        return std::unexpected(QStringLiteral("Malformed Instance DNA Java metadata"));
    }
    manifest.java = {
        javaAvailable.toBool(),
        javaVersion.toString(),
        javaMajor.toInt(),
    };

    const auto artifactsValue = json.value(QStringLiteral("artifacts"));
    if (!artifactsValue.isArray())
        return std::unexpected(QStringLiteral("Instance DNA artifacts must be an array"));
    QSet<QString> artifactIds;
    for (const auto& value : artifactsValue.toArray()) {
        if (!value.isObject())
            return std::unexpected(QStringLiteral("Invalid Instance DNA artifact record"));
        const auto object = value.toObject();
        const auto categoryValue = object.value(QStringLiteral("category"));
        const auto pathValue = object.value(QStringLiteral("path"));
        const auto sizeValue = object.value(QStringLiteral("size"));
        const auto hashValue = object.value(QStringLiteral("sha256"));
        if (!categoryValue.isString() || !pathValue.isString() || !sizeValue.isDouble() ||
            !hashValue.isString() || !isSafeRelativePath(pathValue.toString())) {
            return std::unexpected(QStringLiteral("Malformed Instance DNA artifact record"));
        }
        const double sizeNumber = sizeValue.toDouble();
        if (sizeNumber < 0 || std::floor(sizeNumber) != sizeNumber ||
            sizeNumber >= static_cast<double>(std::numeric_limits<qint64>::max())) {
            return std::unexpected(QStringLiteral("Invalid Instance DNA artifact size"));
        }
        const auto category = categoryFromName(categoryValue.toString());
        if (!category)
            return std::unexpected(category.error());
        const QString digest = hashValue.toString();
        if (!digestPattern.match(digest).hasMatch())
            return std::unexpected(QStringLiteral("Invalid Instance DNA artifact SHA-256"));
        const QString key = artifactKey(*category, pathValue.toString());
        if (artifactIds.contains(key))
            return std::unexpected(QStringLiteral("Duplicate Instance DNA artifact path"));
        artifactIds.insert(key);
        manifest.artifacts.append({
            *category, pathValue.toString(), static_cast<qint64>(sizeNumber), digest
        });
    }

    const auto warningsValue = json.value(QStringLiteral("warnings"));
    if (!warningsValue.isArray())
        return std::unexpected(QStringLiteral("Instance DNA warnings must be an array"));
    for (const auto& value : warningsValue.toArray()) {
        if (!value.isObject())
            return std::unexpected(QStringLiteral("Invalid Instance DNA warning record"));
        const auto object = value.toObject();
        const auto code = object.value(QStringLiteral("code"));
        const auto categoryValue = object.value(QStringLiteral("category"));
        const auto path = object.value(QStringLiteral("path"));
        if (!code.isString() || code.toString().isEmpty() || !categoryValue.isString() ||
            !path.isString() || !isSafeRelativePath(path.toString(), true)) {
            return std::unexpected(QStringLiteral("Malformed Instance DNA warning record"));
        }
        if (categoryValue.toString().isEmpty())
            return std::unexpected(QStringLiteral("Instance DNA warning category is empty"));
        manifest.warnings.append({ code.toString(), categoryValue.toString(), path.toString() });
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

    const QByteArray payload = QJsonDocument(canonicalPayload(manifest)).toJson(QJsonDocument::Compact);
    const QString calculatedFingerprint = QString::fromLatin1(
        QCryptographicHash::hash(payload, QCryptographicHash::Sha256).toHex());
    if (calculatedFingerprint != manifest.fingerprint)
        return std::unexpected(QStringLiteral("Instance DNA fingerprint does not match manifest contents"));

    return manifest;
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
            QStringLiteral("metadata"),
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
    if (!QDir::isAbsolutePath(request.instanceRoot))
        return std::unexpected(QStringLiteral("Instance root must be an absolute path"));
    QSet<QString> componentIds;
    for (const auto& component : request.components) {
        if (component.uid.trimmed().isEmpty() || componentIds.contains(component.uid))
            return std::unexpected(QStringLiteral("Instance DNA component IDs must be non-empty and unique"));
        componentIds.insert(component.uid);
    }
    for (const auto& warning : request.initialWarnings) {
        if (warning.code.isEmpty() || warning.category.isEmpty() || !isSafeRelativePath(warning.relativePath, true))
            return std::unexpected(QStringLiteral("Invalid initial Instance DNA warning"));
    }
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

    QSet<int> seenCategories;
    for (const auto& artifactRoot : request.artifactRoots) {
        if (isCancelled(request.options))
            return std::unexpected(QStringLiteral("Instance DNA scan cancelled"));

        if (!QDir::isAbsolutePath(artifactRoot.absolutePath))
            return std::unexpected(QStringLiteral("Allowlisted artifact roots must be absolute paths"));
        if (categoryName(artifactRoot.category) == QStringLiteral("unknown"))
            return std::unexpected(QStringLiteral("Unknown Instance DNA artifact category"));

        const int categoryId = static_cast<int>(artifactRoot.category);
        if (seenCategories.contains(categoryId))
            return std::unexpected(QStringLiteral("Duplicate Instance DNA artifact category"));
        seenCategories.insert(categoryId);

        const QString expectedRoot = expectedArtifactRootPath(artifactRoot.category, request.instanceRoot);
        if (expectedRoot.isEmpty() || !sameFilesystemPath(artifactRoot.absolutePath, expectedRoot)) {
            return std::unexpected(QStringLiteral("Artifact root does not match the approved Prism directory for category '%1'")
                .arg(categoryName(artifactRoot.category)));
        }

        const QFileInfo rootInfo(artifactRoot.absolutePath);
        if (!rootInfo.exists() || !rootInfo.isDir()) {
            manifest.warnings.append({
                QStringLiteral("artifact-root-unavailable"),
                categoryName(artifactRoot.category),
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
                categoryName(artifactRoot.category),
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
                    QDir(canonicalInstanceRoot).relativeFilePath(canonicalEntry));

                if (*linkState) {
                    manifest.warnings.append({
                        QStringLiteral("filesystem-link-omitted"),
                        categoryName(artifactRoot.category),
                        relativePath,
                    });
                    continue;
                }

                if (canonicalEntry.isEmpty() || !isWithin(canonicalArtifactRoot, canonicalEntry) ||
                    !isWithin(canonicalInstanceRoot, canonicalEntry)) {
                    manifest.warnings.append({
                        QStringLiteral("path-outside-allowlisted-root-omitted"),
                        categoryName(artifactRoot.category),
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
            return left.category < right.category;
        return left.relativePath < right.relativePath;
    });

    const QByteArray payload = QJsonDocument(canonicalPayload(manifest)).toJson(QJsonDocument::Compact);
    manifest.fingerprint = QString::fromLatin1(
        QCryptographicHash::hash(payload, QCryptographicHash::Sha256).toHex());
    return manifest;
}

Result<InstanceDNAComparison> compareInstanceDNAManifests(
    const InstanceDNAManifest& before,
    const InstanceDNAManifest& after)
{
    if (before.schemaVersion != 1 || after.schemaVersion != 1)
        return std::unexpected(QStringLiteral("Cannot compare unsupported Instance DNA schema versions"));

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
            comparison.components.append({
                InstanceDNAChangeKind::Added, uid, {}, afterComponents.value(uid).version,
                false, afterComponents.value(uid).enabled, false, afterComponents.value(uid).dependencyOnly
            });
        } else if (!hasAfter) {
            comparison.components.append({
                InstanceDNAChangeKind::Removed, uid, beforeComponents.value(uid).version, {},
                beforeComponents.value(uid).enabled, false, beforeComponents.value(uid).dependencyOnly, false
            });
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
                InstanceDNAChangeKind::Added, artifact.category, artifact.relativePath, {}, artifact.sha256, 0, artifact.size
            });
        } else if (!hasAfter) {
            const auto artifact = beforeArtifacts.value(key);
            comparison.artifacts.append({
                InstanceDNAChangeKind::Removed, artifact.category, artifact.relativePath, artifact.sha256, {}, artifact.size, 0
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
                    oldArtifact.size,
                    newArtifact.size,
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
