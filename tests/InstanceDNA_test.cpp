// SPDX-License-Identifier: GPL-3.0-only AND Apache-2.0

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QTest>

#include <qqsystems/InstanceDNA.h>

class InstanceDNATest : public QObject {
    Q_OBJECT

private:
    static bool writeFile(const QString& path, const QByteArray& data)
    {
        if (!QDir().mkpath(QFileInfo(path).absolutePath()))
            return false;
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly))
            return false;
        return file.write(data) == data.size();
    }

private slots:
    void createsDeterministicSortedManifest()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(writeFile(root.filePath("zeta.txt"), "z"));
        QVERIFY(writeFile(root.filePath("alpha.txt"), "a"));

        auto first = QQSystems::createInstanceDNAManifest(root.path(), "instance-1");
        auto second = QQSystems::createInstanceDNAManifest(root.path(), "instance-1");

        QVERIFY(first.has_value());
        QVERIFY(second.has_value());
        QCOMPARE(first->files.size(), 2);
        QCOMPARE(first->files.at(0).relativePath, QStringLiteral("alpha.txt"));
        QCOMPARE(first->files.at(1).relativePath, QStringLiteral("zeta.txt"));
        QCOMPARE(first->fingerprint, second->fingerprint);
        QCOMPARE(first->toJson(), second->toJson());
    }

    void contentChangesFingerprint()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        const auto filePath = root.filePath("config/settings.txt");
        QVERIFY(writeFile(filePath, "before"));

        auto before = QQSystems::createInstanceDNAManifest(root.path(), "instance-1");
        QVERIFY(before.has_value());

        QVERIFY(writeFile(filePath, "after"));
        auto after = QQSystems::createInstanceDNAManifest(root.path(), "instance-1");
        QVERIFY(after.has_value());
        QVERIFY(before->fingerprint != after->fingerprint);
    }

    void excludesWorldsLogsAndCaches()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(writeFile(root.filePath("saves/world/level.dat"), "world"));
        QVERIFY(writeFile(root.filePath("logs/latest.log"), "log"));
        QVERIFY(writeFile(root.filePath(".cache/state.bin"), "cache"));
        QVERIFY(writeFile(root.filePath("config/mod.toml"), "config"));

        auto manifest = QQSystems::createInstanceDNAManifest(root.path(), "instance-1");
        QVERIFY(manifest.has_value());
        QCOMPARE(manifest->files.size(), 1);
        QCOMPARE(manifest->files.first().relativePath, QStringLiteral("config/mod.toml"));
    }

    void rejectsMissingRootAndInvalidLimits()
    {
        auto missing = QQSystems::createInstanceDNAManifest("/path/that/does/not/exist", "instance-1");
        QVERIFY(!missing.has_value());

        QTemporaryDir root;
        QVERIFY(root.isValid());
        QQSystems::InstanceDNAScanOptions options;
        options.maxFileCount = 0;
        auto invalid = QQSystems::createInstanceDNAManifest(root.path(), "instance-1", {}, options);
        QVERIFY(!invalid.has_value());
    }

    void refusesToCreatePartialFingerprintWhenLimitExceeded()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(writeFile(root.filePath("one.txt"), "1"));
        QVERIFY(writeFile(root.filePath("two.txt"), "2"));

        QQSystems::InstanceDNAScanOptions options;
        options.maxFileCount = 1;
        auto result = QQSystems::createInstanceDNAManifest(root.path(), "instance-1", {}, options);
        QVERIFY(!result.has_value());
        QVERIFY(result.error().contains(QStringLiteral("file-count")));
    }

    void refusesToCreatePartialFingerprintWhenByteLimitExceeded()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(writeFile(root.filePath("payload.bin"), QByteArray(16, 'x')));

        QQSystems::InstanceDNAScanOptions options;
        options.maxTotalBytes = 8;
        auto result = QQSystems::createInstanceDNAManifest(root.path(), "instance-1", {}, options);
        QVERIFY(!result.has_value());
        QVERIFY(result.error().contains(QStringLiteral("total-size")));
    }

    void rejectsEmptyInstanceId()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        auto result = QQSystems::createInstanceDNAManifest(root.path(), "  ");
        QVERIFY(!result.has_value());
    }

    void serializesSchemaAndFingerprint()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(writeFile(root.filePath("config.txt"), "data"));

        auto manifest = QQSystems::createInstanceDNAManifest(
            root.path(), "instance-1", QJsonObject{ { QStringLiteral("minecraft"), QStringLiteral("1.21.1") } });
        QVERIFY(manifest.has_value());

        const auto json = manifest->toJson();
        QCOMPARE(json.value(QStringLiteral("schemaVersion")).toInt(), 1);
        QCOMPARE(json.value(QStringLiteral("instanceId")).toString(), QStringLiteral("instance-1"));
        QCOMPARE(json.value(QStringLiteral("fingerprint")).toString(), manifest->fingerprint);
        QVERIFY(!QJsonDocument(json).toJson(QJsonDocument::Compact).isEmpty());
    }
};

QTEST_GUILESS_MAIN(InstanceDNATest)

#include "InstanceDNA_test.moc"
