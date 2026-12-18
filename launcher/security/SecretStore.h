// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QByteArray>
#include <QString>
#include <QUuid>

#include "Result.h"

enum class SecretStoreErrorCode {
    Unavailable,
    AccessDenied,
    NotFound,
    CorruptRecord,
    UnsupportedVersion,
    TooLarge,
    CryptoFailure,
    StorageFailure,
    InvalidReference,
};

struct SecretStoreError {
    SecretStoreErrorCode code;
    QString message;
};

template <typename T = void>
using SecretStoreResult = Result<T, SecretStoreError>;

// Secret references are non-secret metadata. Persist this value alongside the
// account record; never derive it from a display name, provider ID, or token.
inline QString makeSecretReference()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

class SecretStore {
public:
    virtual ~SecretStore() = default;

    // Writes or replaces one complete opaque secret bundle. Partial updates
    // are intentionally not part of this interface.
    virtual SecretStoreResult<> write(const QString& secretReference, const QByteArray& payload) = 0;
    virtual SecretStoreResult<QByteArray> read(const QString& secretReference) const = 0;
    virtual SecretStoreResult<> remove(const QString& secretReference) = 0;
    virtual bool isAvailable() const noexcept = 0;
};
