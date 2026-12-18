// SPDX-License-Identifier: GPL-3.0-only
#include "WindowsDPAPISecretStore.h"

#include <QDir>
#include <QFile>
#include <QFileDevice>
#include <QFileInfo>
#include <QSaveFile>

#include <utility>

#ifdef Q_OS_WIN
#include <windows.h>
#include <dpapi.h>
#endif

namespace {
constexpr qsizetype MaxPayloadSize = 1024 * 1024;

SecretStoreError makeError(SecretStoreErrorCode code, const QString& message)
{
    return { code, message };
}

#ifdef Q_OS_WIN
constexpr char RecordMagic[] = { 'Q', 'Q', 'P', 'S', 'E', 'C' };
constexpr qsizetype MagicSize = sizeof(RecordMagic);
constexpr quint16 RecordVersion = 1;
constexpr qsizetype HeaderSize = MagicSize + 2 + 4;
constexpr qsizetype MaxCiphertextSize = MaxPayloadSize + 64 * 1024;
constexpr char RecordExtension[] = ".qqps";

void appendUInt16(QByteArray& output, quint16 value)
{
    output.append(static_cast<char>((value >> 8) & 0xff));
    output.append(static_cast<char>(value & 0xff));
}

void appendUInt32(QByteArray& output, quint32 value)
{
    output.append(static_cast<char>((value >> 24) & 0xff));
    output.append(static_cast<char>((value >> 16) & 0xff));
    output.append(static_cast<char>((value >> 8) & 0xff));
    output.append(static_cast<char>(value & 0xff));
}

quint16 readUInt16(const QByteArray& input, qsizetype offset)
{
    return (static_cast<quint16>(static_cast<unsigned char>(input.at(offset))) << 8) |
           static_cast<quint16>(static_cast<unsigned char>(input.at(offset + 1)));
}

quint32 readUInt32(const QByteArray& input, qsizetype offset)
{
    return (static_cast<quint32>(static_cast<unsigned char>(input.at(offset))) << 24) |
           (static_cast<quint32>(static_cast<unsigned char>(input.at(offset + 1))) << 16) |
           (static_cast<quint32>(static_cast<unsigned char>(input.at(offset + 2))) << 8) |
           static_cast<quint32>(static_cast<unsigned char>(input.at(offset + 3)));
}

QByteArray makeEnvelope(const QByteArray& ciphertext)
{
    QByteArray envelope;
    envelope.reserve(HeaderSize + ciphertext.size());
    envelope.append(RecordMagic, MagicSize);
    appendUInt16(envelope, RecordVersion);
    appendUInt32(envelope, static_cast<quint32>(ciphertext.size()));
    envelope.append(ciphertext);
    return envelope;
}

SecretStoreError dpapiError(DWORD error)
{
    if (error == ERROR_ACCESS_DENIED) {
        return makeError(SecretStoreErrorCode::AccessDenied,
                         QStringLiteral("Windows denied access to the protected secret."));
    }
    if (error == ERROR_INVALID_DATA) {
        return makeError(SecretStoreErrorCode::CorruptRecord,
                         QStringLiteral("The protected-secret record could not be validated for this user."));
    }
    return makeError(SecretStoreErrorCode::CryptoFailure,
                     QStringLiteral("Windows could not protect or unprotect the secret."));
}

QByteArray entropyForReference(const QString& secretReference)
{
    return QByteArrayLiteral("QQPrisma.SecretStore.v1:") + secretReference.toLower().toUtf8();
}

SecretStoreResult<QByteArray> protectPayload(const QByteArray& payload, const QString& secretReference)
{
    const auto entropyBytes = entropyForReference(secretReference);
    DATA_BLOB input{
        static_cast<DWORD>(payload.size()),
        reinterpret_cast<BYTE*>(const_cast<char*>(payload.constData()))
    };
    DATA_BLOB entropy{
        static_cast<DWORD>(entropyBytes.size()),
        reinterpret_cast<BYTE*>(const_cast<char*>(entropyBytes.constData()))
    };
    DATA_BLOB output{};

    if (!CryptProtectData(&input, L"QQPrisma protected secret", &entropy, nullptr, nullptr,
                          CRYPTPROTECT_UI_FORBIDDEN, &output)) {
        const auto error = GetLastError();
        return std::unexpected(dpapiError(error));
    }

    QByteArray ciphertext(reinterpret_cast<const char*>(output.pbData),
                           static_cast<qsizetype>(output.cbData));
    if (output.pbData != nullptr) {
        LocalFree(output.pbData);
    }
    if (ciphertext.isEmpty() || ciphertext.size() > MaxCiphertextSize) {
        return std::unexpected(makeError(SecretStoreErrorCode::TooLarge,
                                         QStringLiteral("The protected secret exceeds the storage limit.")));
    }
    return ciphertext;
}

SecretStoreResult<QByteArray> unprotectPayload(const QByteArray& ciphertext, const QString& secretReference)
{
    const auto entropyBytes = entropyForReference(secretReference);
    DATA_BLOB input{
        static_cast<DWORD>(ciphertext.size()),
        reinterpret_cast<BYTE*>(const_cast<char*>(ciphertext.constData()))
    };
    DATA_BLOB entropy{
        static_cast<DWORD>(entropyBytes.size()),
        reinterpret_cast<BYTE*>(const_cast<char*>(entropyBytes.constData()))
    };
    DATA_BLOB output{};

    if (!CryptUnprotectData(&input, nullptr, &entropy, nullptr, nullptr,
                            CRYPTPROTECT_UI_FORBIDDEN, &output)) {
        const auto error = GetLastError();
        return std::unexpected(dpapiError(error));
    }

    QByteArray plaintext(reinterpret_cast<const char*>(output.pbData),
                         static_cast<qsizetype>(output.cbData));
    if (output.pbData != nullptr) {
        SecureZeroMemory(output.pbData, output.cbData);
        LocalFree(output.pbData);
    }
    if (plaintext.size() > MaxPayloadSize) {
        if (!plaintext.isEmpty()) {
            SecureZeroMemory(plaintext.data(), static_cast<size_t>(plaintext.size()));
        }
        return std::unexpected(makeError(SecretStoreErrorCode::TooLarge,
                                         QStringLiteral("The unprotected secret exceeds the storage limit.")));
    }
    return plaintext;
}

SecretStoreError fileError(QFileDevice::FileError error, const QString& action)
{
    if (error == QFileDevice::PermissionsError) {
        return makeError(SecretStoreErrorCode::AccessDenied,
                         QStringLiteral("Windows denied access while %1 the protected secret.").arg(action));
    }
    return makeError(SecretStoreErrorCode::StorageFailure,
                     QStringLiteral("Could not complete protected-secret storage operation: %1.").arg(action));
}
#endif
} // namespace

WindowsDPAPISecretStore::WindowsDPAPISecretStore(QString storageDirectory)
    : m_storageDirectory(std::move(storageDirectory))
{}

SecretStoreResult<QString> WindowsDPAPISecretStore::pathForReference(const QString& secretReference) const
{
    if (secretReference.size() != 36) {
        return std::unexpected(makeError(SecretStoreErrorCode::InvalidReference,
                                         QStringLiteral("The protected-secret reference is invalid.")));
    }
    const auto uuid = QUuid::fromString(secretReference);
    if (uuid.isNull() || uuid.toString(QUuid::WithoutBraces).compare(secretReference, Qt::CaseInsensitive) != 0) {
        return std::unexpected(makeError(SecretStoreErrorCode::InvalidReference,
                                         QStringLiteral("The protected-secret reference is invalid.")));
    }
    if (m_storageDirectory.isEmpty()) {
        return std::unexpected(makeError(SecretStoreErrorCode::StorageFailure,
                                         QStringLiteral("The protected-secret storage directory is unavailable.")));
    }
#ifdef Q_OS_WIN
    return QDir(m_storageDirectory).filePath(secretReference.toLower() + QString::fromLatin1(RecordExtension));
#else
    return QDir(m_storageDirectory).filePath(secretReference.toLower() + QStringLiteral(".qqps"));
#endif
}

bool WindowsDPAPISecretStore::isAvailable() const noexcept
{
#ifdef Q_OS_WIN
    return true;
#else
    return false;
#endif
}

SecretStoreResult<> WindowsDPAPISecretStore::write(const QString& secretReference, const QByteArray& payload)
{
    auto path = pathForReference(secretReference);
    if (!path) {
        return std::unexpected(path.error());
    }
    if (payload.size() > MaxPayloadSize) {
        return std::unexpected(makeError(SecretStoreErrorCode::TooLarge,
                                         QStringLiteral("The secret bundle exceeds the storage limit.")));
    }
#ifndef Q_OS_WIN
    Q_UNUSED(payload);
    return std::unexpected(makeError(SecretStoreErrorCode::Unavailable,
                                     QStringLiteral("Protected secret storage is unavailable on this platform.")));
#else
    auto ciphertext = protectPayload(payload, secretReference);
    if (!ciphertext) {
        return std::unexpected(ciphertext.error());
    }

    const QFileInfo directoryInfo(m_storageDirectory);
    if (directoryInfo.exists() && !directoryInfo.isDir()) {
        return std::unexpected(makeError(SecretStoreErrorCode::StorageFailure,
                                         QStringLiteral("The protected-secret storage location is not a directory.")));
    }
    if (!QDir().mkpath(m_storageDirectory)) {
        return std::unexpected(makeError(SecretStoreErrorCode::StorageFailure,
                                         QStringLiteral("Could not create the protected-secret storage directory.")));
    }

    QSaveFile file(*path);
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly)) {
        return std::unexpected(fileError(file.error(), QStringLiteral("opening")));
    }

    const auto envelope = makeEnvelope(*ciphertext);
    if (file.write(envelope) != envelope.size()) {
        file.cancelWriting();
        return std::unexpected(fileError(file.error(), QStringLiteral("writing")));
    }
    if (!file.commit()) {
        return std::unexpected(fileError(file.error(), QStringLiteral("committing")));
    }
    return {};
#endif
}

SecretStoreResult<QByteArray> WindowsDPAPISecretStore::read(const QString& secretReference) const
{
    auto path = pathForReference(secretReference);
    if (!path) {
        return std::unexpected(path.error());
    }
#ifndef Q_OS_WIN
    return std::unexpected(makeError(SecretStoreErrorCode::Unavailable,
                                     QStringLiteral("Protected secret storage is unavailable on this platform.")));
#else
    QFile file(*path);
    if (!file.exists()) {
        return std::unexpected(makeError(SecretStoreErrorCode::NotFound,
                                         QStringLiteral("The protected secret was not found.")));
    }
    if (!file.open(QIODevice::ReadOnly)) {
        return std::unexpected(fileError(file.error(), QStringLiteral("opening")));
    }

    const auto fileSize = file.size();
    if (fileSize < HeaderSize) {
        return std::unexpected(makeError(SecretStoreErrorCode::CorruptRecord,
                                         QStringLiteral("The protected-secret record is incomplete.")));
    }
    if (fileSize > HeaderSize + MaxCiphertextSize) {
        return std::unexpected(makeError(SecretStoreErrorCode::TooLarge,
                                         QStringLiteral("The protected-secret record exceeds the storage limit.")));
    }

    const auto envelope = file.read(HeaderSize + MaxCiphertextSize + 1);
    if (file.error() != QFileDevice::NoError) {
        return std::unexpected(fileError(file.error(), QStringLiteral("reading")));
    }
    if (envelope.size() > HeaderSize + MaxCiphertextSize) {
        return std::unexpected(makeError(SecretStoreErrorCode::TooLarge,
                                         QStringLiteral("The protected-secret record exceeds the storage limit.")));
    }
    if (envelope.size() != fileSize) {
        return std::unexpected(makeError(SecretStoreErrorCode::CorruptRecord,
                                         QStringLiteral("The protected-secret record changed while being read.")));
    }
    if (envelope.left(MagicSize) != QByteArray(RecordMagic, MagicSize)) {
        return std::unexpected(makeError(SecretStoreErrorCode::CorruptRecord,
                                         QStringLiteral("The protected-secret record has an invalid header.")));
    }
    if (readUInt16(envelope, MagicSize) != RecordVersion) {
        return std::unexpected(makeError(SecretStoreErrorCode::UnsupportedVersion,
                                         QStringLiteral("The protected-secret record version is not supported.")));
    }

    const auto ciphertextSize = readUInt32(envelope, MagicSize + 2);
    if (ciphertextSize == 0 || ciphertextSize > static_cast<quint32>(MaxCiphertextSize) ||
        static_cast<quint64>(ciphertextSize) != static_cast<quint64>(envelope.size() - HeaderSize)) {
        return std::unexpected(makeError(SecretStoreErrorCode::CorruptRecord,
                                         QStringLiteral("The protected-secret record length is invalid.")));
    }

    return unprotectPayload(envelope.mid(HeaderSize), secretReference);
#endif
}

SecretStoreResult<> WindowsDPAPISecretStore::remove(const QString& secretReference)
{
    auto path = pathForReference(secretReference);
    if (!path) {
        return std::unexpected(path.error());
    }
#ifndef Q_OS_WIN
    return std::unexpected(makeError(SecretStoreErrorCode::Unavailable,
                                     QStringLiteral("Protected secret storage is unavailable on this platform.")));
#else
    QFile file(*path);
    if (!file.exists()) {
        return std::unexpected(makeError(SecretStoreErrorCode::NotFound,
                                         QStringLiteral("The protected secret was not found.")));
    }
    if (!file.remove()) {
        return std::unexpected(fileError(file.error(), QStringLiteral("removing")));
    }
    return {};
#endif
}
