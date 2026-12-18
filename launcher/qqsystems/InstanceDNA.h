// SPDX-License-Identifier: GPL-3.0-only AND Apache-2.0

#pragma once

#include <QJsonObject>
#include <QList>
#include <QString>

#include "Result.h"

namespace QQSystems {

struct InstanceDNAFile {
    QString relativePath;
    qint64 size = 0;
    QString sha256;
};

struct InstanceDNAManifest {
    int schemaVersion = 1;
    QString instanceId;
    QJsonObject metadata;
    QList<InstanceDNAFile> files;
    QString fingerprint;

    QJsonObject toJson() const;
};

struct InstanceDNAScanOptions {
    // Refuse to produce a partial fingerprint when these safety bounds are exceeded.
    qint64 maxFileCount = 100000;
    qint64 maxTotalBytes = 8LL * 1024 * 1024 * 1024;
};

/**
 * Creates a read-only, deterministic fingerprint of stable instance files.
 *
 * World saves, logs, screenshots, caches and temporary data are excluded.
 * Symlinks and files resolving outside the canonical instance root are skipped.
 * Any unreadable or concurrently modified included file fails the whole scan.
 *
 * The digest identifies bytes; it is not a security or trust assessment.
 */
Result<InstanceDNAManifest> createInstanceDNAManifest(
    const QString& instanceRoot,
    const QString& instanceId,
    const QJsonObject& metadata = {},
    const InstanceDNAScanOptions& options = {});

}  // namespace QQSystems
