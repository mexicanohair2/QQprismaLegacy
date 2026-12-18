// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QString>

#include "security/SecretStore.h"

class WindowsDPAPISecretStore final : public SecretStore {
public:
    explicit WindowsDPAPISecretStore(QString storageDirectory);

    SecretStoreResult<> write(const QString& secretReference, const QByteArray& payload) override;
    SecretStoreResult<QByteArray> read(const QString& secretReference) const override;
    SecretStoreResult<> remove(const QString& secretReference) override;
    bool isAvailable() const noexcept override;

private:
    SecretStoreResult<QString> pathForReference(const QString& secretReference) const;

    QString m_storageDirectory;
};
