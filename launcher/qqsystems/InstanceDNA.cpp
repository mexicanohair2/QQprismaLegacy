// SPDX-License-Identifier: GPL-3.0-only AND Apache-2.0

#include "InstanceDNA.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSet>

#include <algorithm>
#include <utility>

namespace QQSystems {
namespace {

constexpr qint64 HashChunkSize = 1024 * 1024;

const QSet<QString>& excludedPathComponents()
{
    static const QSet<QString> excluded{
        QStringLiteral(".git"),
        QStringLiteral(".prism"),
        QStringLiteral(".cache"),
        QStringLiteral("cache"),
        QStringLiteral("logs"),
        QStringLiteral("crash-reports"),
        QStringLiteral("screenshots"),
        QStringLiteral("saves"),
        QStringLiteral("backups"),
        QStringLiteral("temp"),
        QStringLiteral("tmp"),
        QStringLiteral("natives"),
        QStringLiteral("shader-cache"),
        QStringLiteral("webcache"),
    };
    return excluded;
}

bool isExcludedPath(const QString& relativePath)
{
    const auto components = relativePath.split('/', Qt::SkipEmptyParts);
    for (const auto& component : components) {
        if (excludedPathComponents().contains(component.toLower()))
            return true;
    }
    return false;
}

bool isInsideRoot(const QString& canonicalRoot, const QString& canonicalFile)
{
    QString prefix = canonicalRoot;
    if (!prefix.endsWith(QDir::separator()))
        prefix += QDir::separator();

#ifdef Q_OS_WIN
    return canonicalFile.startsWith(prefix, Qt::CaseInsensitive);
#else
    return canonicalFile.startsWith(prefix, Qt::CaseSensitive);
#endif
}

Result<QString> hashFile(const QString& filePath, qint64 expectedSize, const QDateTime& expectedModified)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return std::unexpected(QStringLiteral("Cannot open '%1': %2").arg(filePath, file.errorString()));
    }

    QCryptographicHash hash(QCryptographicHash::Sha256);
    while (true) {
        const QByteArray chunk = file.read(HashChunkSize);
        if (!chunk.isEmpty())
            hash.addData(chunk);

        if (file.error() != QFileDevice::NoError) {
            return std::unexpected(QStringLiteral("Read failed for '%1': %2").arg(filePath, file.errorString()));
        }

        if (chunk.isEmpty()) {
            if (file.atEnd())
                break;
            return std::unexpected(QStringLiteral("Unexpected empty read while hashing '%1'").arg(filePath));
        }
    }

    const QFileInfo after(filePath);
    if (!after.exists() || after.size() != expectedSize || after.lastModified() != expectedModified) {
        return std::unexpected(QStringLiteral("File changed during fingerprint scan: '%1'").arg(filePath));
    }

    return QString::fromLatin1(hash.result().toHex());
}

QJsonObject payloadToJson(const InstanceDNAManifest& manifest)
{
    QJsonArray files;
    for (const auto& file : manifest.files) {
        QJsonObject item;
        item.insert(QStringLiteral("path"), file.relativePath);
        item.insert(QStringLiteral("size"), static_cast<double>(file.size));
        item.insert(QStringLiteral("sha256"), file.sha256);
        files.append(item);
    }

    QJsonObject payload;
    payload.insert(QStringLiteral("schemaVersion"), manifest.schemaVersion);
    payload.insert(QStringLiteral("instanceId"), manifest.instanceId);
    payload.insert(QStringLiteral("metadata"), manifest.metadata);
    payload.insert(QStringLiteral("files"), files);
    return payload;
}

}  // namespace

QJsonObject InstanceDNAManifest::toJson() const
{
    auto object = payloadToJson(*this);
    object.insert(QStringLiteral("fingerprint"), fingerprint);
    return object;
}

Result<InstanceDNAManifest> createInstanceDNAManifest(
    const QString& instanceRoot,
    const QString& instanceId,
    const QJsonObject& metadata,
    const InstanceDNAScanOptions& options)
{
    if (instanceId.trimmed().isEmpty())
        return std::unexpected(QStringLiteral("Instance DNA requires a non-empty instance ID"));
    if (options.maxFileCount <= 0 || options.maxTotalBytes <= 0)
        return std::unexpected(QStringLiteral("Instance DNA scan limits must be positive"));

    const QFileInfo rootInfo(instanceRoot);
    if (!rootInfo.exists() || !rootInfo.isDir())
        return std::unexpected(QStringLiteral("Instance root does not exist or is not a directory"));

    const QString canonicalRoot = rootInfo.canonicalFilePath();
    if (canonicalRoot.isEmpty())
        return std::unexpected(QStringLiteral("Cannot resolve the canonical instance root"));

    const QDir rootDir(canonicalRoot);
    QList<InstanceDNAFile> files;
    qint64 totalBytes = 0;

    QDirIterator iterator(
        canonicalRoot,
        QDir::Files | QDir::NoDotAndDotDot | QDir::NoSymLinks | QDir::Hidden | QDir::System,
        QDirIterator::Subdirectories);

    while (iterator.hasNext()) {
        const QString filePath = iterator.next();
        const QFileInfo before(filePath);

        if (before.isSymLink() || !before.isFile())
            continue;

        const QString canonicalFile = before.canonicalFilePath();
        if (canonicalFile.isEmpty() || !isInsideRoot(canonicalRoot, canonicalFile))
            continue;

        QString relativePath = QDir::cleanPath(rootDir.relativeFilePath(filePath));
        relativePath.replace(QDir::separator(), '/');
        if (relativePath == QStringLiteral(".") || relativePath.startsWith(QStringLiteral("../")) ||
            relativePath == QStringLiteral("..") || isExcludedPath(relativePath)) {
            continue;
        }

        if (files.size() >= options.maxFileCount)
            return std::unexpected(QStringLiteral("Instance DNA file-count limit exceeded"));

        const qint64 size = before.size();
        if (size < 0 || totalBytes > options.maxTotalBytes - size)
            return std::unexpected(QStringLiteral("Instance DNA total-size limit exceeded"));

        auto digest = hashFile(filePath, size, before.lastModified());
        if (!digest)
            return std::unexpected(digest.error());

        files.append({ relativePath, size, *digest });
        totalBytes += size;
    }

    std::sort(files.begin(), files.end(), [](const auto& left, const auto& right) {
        return left.relativePath < right.relativePath;
    });

    InstanceDNAManifest manifest;
    manifest.instanceId = instanceId;
    manifest.metadata = metadata;
    manifest.files = std::move(files);

    const QByteArray canonicalPayload = QJsonDocument(payloadToJson(manifest)).toJson(QJsonDocument::Compact);
    manifest.fingerprint = QString::fromLatin1(
        QCryptographicHash::hash(canonicalPayload, QCryptographicHash::Sha256).toHex());

    return manifest;
}

}  // namespace QQSystems
