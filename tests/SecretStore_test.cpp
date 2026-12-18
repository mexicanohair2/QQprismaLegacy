// SPDX-License-Identifier: GPL-3.0-only
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include "security/WindowsDPAPISecretStore.h"

class SecretStoreTest : public QObject {
    Q_OBJECT

private slots:
    void rejectsMalformedReferences()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        WindowsDPAPISecretStore store(directory.path());

        const auto result = store.write(QStringLiteral("../outside"), QByteArrayLiteral("secret"));
        QVERIFY(!result);
        QCOMPARE(result.error().code, SecretStoreErrorCode::InvalidReference);
    }

    void rejectsOversizedPayloads()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        WindowsDPAPISecretStore store(directory.path());

        const QByteArray payload(1024 * 1024 + 1, 'x');
        const auto result = store.write(makeSecretReference(), payload);
        QVERIFY(!result);
        QCOMPARE(result.error().code, SecretStoreErrorCode::TooLarge);
    }

#ifndef Q_OS_WIN
    void reportsUnavailableOnUnsupportedPlatforms()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        WindowsDPAPISecretStore store(directory.path());

        QVERIFY(!store.isAvailable());
        const auto reference = makeSecretReference();
        const auto writeResult = store.write(reference, QByteArrayLiteral("secret"));
        QVERIFY(!writeResult);
        QCOMPARE(writeResult.error().code, SecretStoreErrorCode::Unavailable);
        const auto readResult = store.read(reference);
        QVERIFY(!readResult);
        QCOMPARE(readResult.error().code, SecretStoreErrorCode::Unavailable);
    }
#else
    void roundTripsSecretForCurrentUser()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        WindowsDPAPISecretStore store(directory.path());
        QVERIFY(store.isAvailable());

        const auto reference = makeSecretReference();
        const QByteArray payload = QByteArrayLiteral("complete-token-bundle-fixture");
        QVERIFY(store.write(reference, payload));

        const auto restored = store.read(reference);
        QVERIFY(restored);
        QCOMPARE(restored.value(), payload);
    }

    void reportsMissingSecret()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        WindowsDPAPISecretStore store(directory.path());

        const auto result = store.read(makeSecretReference());
        QVERIFY(!result);
        QCOMPARE(result.error().code, SecretStoreErrorCode::NotFound);
    }

    void rejectsTamperedCiphertext()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        WindowsDPAPISecretStore store(directory.path());

        const auto reference = makeSecretReference();
        QVERIFY(store.write(reference, QByteArrayLiteral("tamper-detection-fixture")));

        QFile file(QDir(directory.path()).filePath(reference + QStringLiteral(".qqps")));
        QVERIFY(file.open(QIODevice::ReadWrite));
        const auto lastByteOffset = file.size() - 1;
        QVERIFY(lastByteOffset >= 12);
        QVERIFY(file.seek(lastByteOffset));
        char lastByte = 0;
        QCOMPARE(file.read(&lastByte, 1), qint64(1));
        lastByte = static_cast<char>(lastByte ^ 0x01);
        QVERIFY(file.seek(lastByteOffset));
        QCOMPARE(file.write(&lastByte, 1), qint64(1));
        file.close();

        const auto result = store.read(reference);
        QVERIFY(!result);
    }

    void rejectsCiphertextCopiedToAnotherSecretReference()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        WindowsDPAPISecretStore store(directory.path());

        const auto sourceReference = makeSecretReference();
        const auto destinationReference = makeSecretReference();
        QVERIFY(sourceReference != destinationReference);
        QVERIFY(store.write(sourceReference, QByteArrayLiteral("source-secret-fixture")));
        QVERIFY(store.write(destinationReference, QByteArrayLiteral("destination-secret-fixture")));

        const auto sourcePath = QDir(directory.path()).filePath(sourceReference + QStringLiteral(".qqps"));
        const auto destinationPath = QDir(directory.path()).filePath(destinationReference + QStringLiteral(".qqps"));
        QFile sourceFile(sourcePath);
        QVERIFY(sourceFile.open(QIODevice::ReadOnly));
        const auto sourceRecord = sourceFile.readAll();
        QVERIFY(!sourceRecord.isEmpty());
        sourceFile.close();

        QFile destinationFile(destinationPath);
        QVERIFY(destinationFile.open(QIODevice::WriteOnly | QIODevice::Truncate));
        QCOMPARE(destinationFile.write(sourceRecord), qint64(sourceRecord.size()));
        destinationFile.close();

        const auto result = store.read(destinationReference);
        QVERIFY(!result);
    }

    void rejectsCorruptEnvelope()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        WindowsDPAPISecretStore store(directory.path());

        const auto reference = makeSecretReference();
        QFile file(QDir(directory.path()).filePath(reference + QStringLiteral(".qqps")));
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(QByteArrayLiteral("bad")), qint64(3));
        file.close();

        const auto result = store.read(reference);
        QVERIFY(!result);
        QCOMPARE(result.error().code, SecretStoreErrorCode::CorruptRecord);
    }

    void removesProtectedSecret()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        WindowsDPAPISecretStore store(directory.path());

        const auto reference = makeSecretReference();
        QVERIFY(store.write(reference, QByteArrayLiteral("secret")));
        QVERIFY(store.remove(reference));
        const auto result = store.read(reference);
        QVERIFY(!result);
        QCOMPARE(result.error().code, SecretStoreErrorCode::NotFound);
    }

    void rejectsUnsupportedEnvelopeVersion()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        WindowsDPAPISecretStore store(directory.path());

        const auto reference = makeSecretReference();
        QByteArray envelope("QQPSEC", 6);
        envelope.append(char(0));
        envelope.append(char(2));
        envelope.append(QByteArray(4, char(0)));
        QFile file(QDir(directory.path()).filePath(reference + QStringLiteral(".qqps")));
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(envelope), qint64(envelope.size()));
        file.close();

        const auto result = store.read(reference);
        QVERIFY(!result);
        QCOMPARE(result.error().code, SecretStoreErrorCode::UnsupportedVersion);
    }
#endif
};

QTEST_GUILESS_MAIN(SecretStoreTest)
#include "SecretStore_test.moc"
