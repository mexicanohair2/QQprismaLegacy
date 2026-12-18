// SPDX-License-Identifier: GPL-3.0-only AND Apache-2.0

#include <algorithm>

#include <QCryptographicHash>
#include <QDateTime>
#include <QJsonArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#ifdef Q_OS_WIN
#include <QProcess>
#endif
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

    static QQSystems::InstanceDNARequest requestFor(
        const QTemporaryDir& root,
        const QList<QQSystems::InstanceDNAArtifactRoot>& roots)
    {
        QQSystems::InstanceDNARequest request;
        request.instanceRoot = root.path();
        request.instanceUuid = QStringLiteral("instance-uuid");
        request.minecraftVersion = QStringLiteral("1.21.1");
        request.capturedAtUtc = QDateTime::fromString(
            QStringLiteral("2026-12-18T00:00:00.000Z"), Qt::ISODateWithMs);
        request.artifactRoots = roots;
        return request;
    }

private slots:
    void scansOnlyExplicitlyAllowlistedRoots()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(writeFile(root.filePath("minecraft/mods/example.jar"), "mod"));
        QVERIFY(writeFile(root.filePath("config/private.toml"), "private config"));
        QVERIFY(writeFile(root.filePath("saves/world/level.dat"), "world"));
        QVERIFY(writeFile(root.filePath("documents/notes.txt"), "personal"));

        auto request = requestFor(root, {
            { QQSystems::InstanceDNAArtifactCategory::Mods, root.filePath("minecraft/mods") },
        });
        auto manifest = QQSystems::createInstanceDNAManifest(request);

        QVERIFY(manifest.has_value());
        QCOMPARE(manifest->artifacts.size(), 1);
        QCOMPARE(manifest->artifacts.first().relativePath, QStringLiteral("minecraft/mods/example.jar"));
        QCOMPARE(
            static_cast<int>(manifest->artifacts.first().category),
            static_cast<int>(QQSystems::InstanceDNAArtifactCategory::Mods));
    }

    void createsDeterministicSortedManifest()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(writeFile(root.filePath("minecraft/mods/zeta.jar"), "z"));
        QVERIFY(writeFile(root.filePath("minecraft/mods/alpha.jar"), "a"));

        auto request = requestFor(root, {
            { QQSystems::InstanceDNAArtifactCategory::Mods, root.filePath("minecraft/mods") },
        });
        auto first = QQSystems::createInstanceDNAManifest(request);
        auto second = QQSystems::createInstanceDNAManifest(request);

        QVERIFY(first.has_value());
        QVERIFY(second.has_value());
        QCOMPARE(first->artifacts.size(), 2);
        QCOMPARE(first->artifacts.at(0).relativePath, QStringLiteral("minecraft/mods/alpha.jar"));
        QCOMPARE(first->artifacts.at(1).relativePath, QStringLiteral("minecraft/mods/zeta.jar"));
        QCOMPARE(first->fingerprint, second->fingerprint);
        QCOMPARE(first->toJson(), second->toJson());
    }

    void canonicalSerializationSortsCallerProvidedRecords()
    {
        using namespace QQSystems;
        InstanceDNAManifest first;
        first.instanceUuid = QStringLiteral("uuid");
        first.components = {
            { QStringLiteral("z-loader"), QStringLiteral("2"), true, false },
            { QStringLiteral("a-loader"), QStringLiteral("1"), true, false },
        };
        first.artifacts = {
            { InstanceDNAArtifactCategory::Mods, QStringLiteral("mods/z.jar"), 1, QString(64, 'b') },
            { InstanceDNAArtifactCategory::Mods, QStringLiteral("mods/a.jar"), 1, QString(64, 'a') },
        };
        first.warnings = {
            { QStringLiteral("z-warning"), QStringLiteral("mods"), QStringLiteral("mods/z.jar") },
            { QStringLiteral("a-warning"), QStringLiteral("mods"), QStringLiteral("mods/a.jar") },
        };

        InstanceDNAManifest second = first;
        std::reverse(second.components.begin(), second.components.end());
        std::reverse(second.artifacts.begin(), second.artifacts.end());
        std::reverse(second.warnings.begin(), second.warnings.end());

        QCOMPARE(first.toJson(), second.toJson());
        QCOMPARE(
            first.toJson().value(QStringLiteral("components")).toArray().first().toObject()
                .value(QStringLiteral("uid")).toString(),
            QStringLiteral("a-loader"));
        QCOMPARE(
            first.toJson().value(QStringLiteral("artifacts")).toArray().first().toObject()
                .value(QStringLiteral("path")).toString(),
            QStringLiteral("mods/a.jar"));
    }

    void captureTimestampDoesNotChangeFingerprint()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(writeFile(root.filePath("minecraft/mods/example.jar"), "mod"));

        auto request = requestFor(root, {
            { QQSystems::InstanceDNAArtifactCategory::Mods, root.filePath("minecraft/mods") },
        });
        auto first = QQSystems::createInstanceDNAManifest(request);
        request.capturedAtUtc = request.capturedAtUtc.addDays(1);
        auto second = QQSystems::createInstanceDNAManifest(request);

        QVERIFY(first.has_value());
        QVERIFY(second.has_value());
        QVERIFY(first->capturedAtUtc != second->capturedAtUtc);
        QCOMPARE(first->fingerprint, second->fingerprint);
    }

    void contentChangesFingerprint()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        const auto filePath = root.filePath("minecraft/mods/example.jar");
        QVERIFY(writeFile(filePath, "before"));

        auto request = requestFor(root, {
            { QQSystems::InstanceDNAArtifactCategory::Mods, root.filePath("minecraft/mods") },
        });
        auto before = QQSystems::createInstanceDNAManifest(request);
        QVERIFY(before.has_value());

        QVERIFY(writeFile(filePath, "after"));
        auto after = QQSystems::createInstanceDNAManifest(request);
        QVERIFY(after.has_value());
        QVERIFY(before->fingerprint != after->fingerprint);
    }

    void acceptsPrismDotMinecraftGameRootWhenItIsActive()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir().mkpath(root.filePath(".minecraft/mods")));
        QVERIFY(writeFile(root.filePath(".minecraft/mods/example.jar"), "mod"));

        auto request = requestFor(root, {
            { QQSystems::InstanceDNAArtifactCategory::Mods, root.filePath(".minecraft/mods") },
        });
        const auto result = QQSystems::createInstanceDNAManifest(request);
        QVERIFY(result.has_value());
        QCOMPARE(result->artifacts.size(), 1);
        QCOMPARE(result->artifacts.first().relativePath, QStringLiteral(".minecraft/mods/example.jar"));
    }

    void rejectsCategoryRelabelingOfConfigDirectory()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(writeFile(root.filePath("config/private.toml"), "private config"));

        auto request = requestFor(root, {
            { QQSystems::InstanceDNAArtifactCategory::Mods, root.filePath("config") },
        });
        const auto result = QQSystems::createInstanceDNAManifest(request);
        QVERIFY(!result.has_value());
        QVERIFY(result.error().contains(QStringLiteral("approved Prism directory")));
    }

    void rejectsRootsOutsideInstance()
    {
        QTemporaryDir root;
        QTemporaryDir outside;
        QVERIFY(root.isValid());
        QVERIFY(outside.isValid());
        QVERIFY(writeFile(outside.filePath("mods/outside.jar"), "outside"));

        auto request = requestFor(root, {
            { QQSystems::InstanceDNAArtifactCategory::Mods, outside.filePath("mods") },
        });
        auto result = QQSystems::createInstanceDNAManifest(request);
        QVERIFY(!result.has_value());
        QVERIFY(result.error().contains(QStringLiteral("escapes")));
    }

    void recordsUnavailableAllowlistedRootsAsWarnings()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());

        auto request = requestFor(root, {
            { QQSystems::InstanceDNAArtifactCategory::Mods, root.filePath("minecraft/mods") },
        });
        auto result = QQSystems::createInstanceDNAManifest(request);

        QVERIFY(result.has_value());
        QVERIFY(result->artifacts.isEmpty());
        QCOMPARE(result->warnings.size(), 1);
        QCOMPARE(result->warnings.first().code, QStringLiteral("artifact-root-unavailable"));
    }

#ifndef Q_OS_WIN
    void omitsFileSymlinksAndRecordsWarning()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(writeFile(root.filePath("minecraft/mods/real.jar"), "real"));
        QVERIFY(writeFile(root.filePath("outside.jar"), "outside"));
        QVERIFY(QFile::link(root.filePath("outside.jar"), root.filePath("minecraft/mods/linked.jar")));

        auto request = requestFor(root, {
            { QQSystems::InstanceDNAArtifactCategory::Mods, root.filePath("minecraft/mods") },
        });
        auto result = QQSystems::createInstanceDNAManifest(request);

        QVERIFY(result.has_value());
        QCOMPARE(result->artifacts.size(), 1);
        QVERIFY(std::any_of(result->warnings.cbegin(), result->warnings.cend(), [](const auto& warning) {
            return warning.code == QStringLiteral("filesystem-link-omitted");
        }));
    }

#else
    void omitsWindowsDirectoryJunctionsAndRecordsWarning()
    {
        QTemporaryDir root;
        QTemporaryDir outside;
        QVERIFY(root.isValid());
        QVERIFY(outside.isValid());
        QVERIFY(writeFile(root.filePath("minecraft/mods/real.jar"), "real"));
        QVERIFY(writeFile(outside.filePath("linked/secret.jar"), "outside"));

        const QString junctionPath = root.filePath("minecraft/mods/linked");
        const QString targetPath = outside.filePath("linked");
        QProcess process;
        const QString command = QStringLiteral("mklink /J \\"%1\\" \\"%2\\"")
                                    .arg(junctionPath, targetPath);
        process.start(QStringLiteral("cmd.exe"), { QStringLiteral("/C"), command });
        QVERIFY2(process.waitForStarted(), qPrintable(process.errorString()));
        QVERIFY2(process.waitForFinished(), qPrintable(process.errorString()));
        QVERIFY2(process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0,
                 qPrintable(QString::fromLocal8Bit(process.readAllStandardError())
                            + QString::fromLocal8Bit(process.readAllStandardOutput())));

        auto request = requestFor(root, {
            { QQSystems::InstanceDNAArtifactCategory::Mods, root.filePath("minecraft/mods") },
        });
        const auto result = QQSystems::createInstanceDNAManifest(request);

        QVERIFY(result.has_value());
        QCOMPARE(result->artifacts.size(), 1);
        QCOMPARE(result->artifacts.first().relativePath, QStringLiteral("minecraft/mods/real.jar"));
        QVERIFY(std::any_of(result->warnings.cbegin(), result->warnings.cend(), [](const auto& warning) {
            return warning.code == QStringLiteral("filesystem-link-omitted");
        }));
    }
#endif

    void rejectsInvalidIdentityAndLimits()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        auto request = requestFor(root, {});
        request.instanceUuid = QStringLiteral(" ");
        QVERIFY(!QQSystems::createInstanceDNAManifest(request).has_value());

        request.instanceUuid = QStringLiteral("instance-uuid");
        request.options.maxFileCount = 0;
        QVERIFY(!QQSystems::createInstanceDNAManifest(request).has_value());
        request.options.maxFileCount = 10;
        request.options.maxDirectoryCount = 0;
        QVERIFY(!QQSystems::createInstanceDNAManifest(request).has_value());
    }

    void refusesPartialManifestWhenFileOrByteLimitExceeded()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(writeFile(root.filePath("minecraft/mods/one.jar"), "123456789"));
        QVERIFY(writeFile(root.filePath("minecraft/mods/two.jar"), "2"));

        auto request = requestFor(root, {
            { QQSystems::InstanceDNAArtifactCategory::Mods, root.filePath("minecraft/mods") },
        });
        request.options.maxFileCount = 1;
        auto countLimited = QQSystems::createInstanceDNAManifest(request);
        QVERIFY(!countLimited.has_value());
        QVERIFY(countLimited.error().contains(QStringLiteral("file-count")));

        request.options.maxFileCount = 10;
        request.options.maxTotalBytes = 8;
        auto byteLimited = QQSystems::createInstanceDNAManifest(request);
        QVERIFY(!byteLimited.has_value());
        QVERIFY(byteLimited.error().contains(QStringLiteral("total-size")));
    }

    void cancellationStopsCapture()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(writeFile(root.filePath("minecraft/mods/example.jar"), "mod"));

        auto request = requestFor(root, {
            { QQSystems::InstanceDNAArtifactCategory::Mods, root.filePath("minecraft/mods") },
        });
        request.options.isCancelled = [] { return true; };
        auto result = QQSystems::createInstanceDNAManifest(request);
        QVERIFY(!result.has_value());
        QVERIFY(result.error().contains(QStringLiteral("cancelled")));
    }

    void comparisonClassifiesComponentAndArtifactChanges()
    {
        using namespace QQSystems;
        InstanceDNAManifest before;
        before.instanceUuid = QStringLiteral("uuid");
        before.minecraftVersion = QStringLiteral("1.20.1");
        before.components = {
            { QStringLiteral("fabric"), QStringLiteral("1.0"), true, false },
            { QStringLiteral("forge"), QStringLiteral("47"), true, false },
        };
        before.artifacts = {
            { InstanceDNAArtifactCategory::Mods, QStringLiteral("mods/change.jar"), 3, QStringLiteral("old") },
            { InstanceDNAArtifactCategory::Mods, QStringLiteral("mods/remove.jar"), 4, QStringLiteral("gone") },
        };

        InstanceDNAManifest after;
        after.instanceUuid = QStringLiteral("uuid");
        after.minecraftVersion = QStringLiteral("1.21.1");
        after.components = {
            { QStringLiteral("fabric"), QStringLiteral("2.0"), false, false },
            { QStringLiteral("quilt"), QStringLiteral("0.1"), true, false },
        };
        after.artifacts = {
            { InstanceDNAArtifactCategory::Mods, QStringLiteral("mods/change.jar"), 3, QStringLiteral("new") },
            { InstanceDNAArtifactCategory::Mods, QStringLiteral("mods/add.jar"), 2, QStringLiteral("added") },
        };

        const auto changes = compareInstanceDNAManifests(before, after);
        QVERIFY(changes.has_value());
        QVERIFY(changes->minecraftVersionChanged);
        QCOMPARE(changes->components.size(), 3);
        QCOMPARE(changes->components.at(0).kind == InstanceDNAChangeKind::Changed, true);
        QCOMPARE(changes->components.at(0).previousEnabled, true);
        QCOMPARE(changes->components.at(0).currentEnabled, false);
        QCOMPARE(changes->artifacts.size(), 3);
    }

    void largeArtifactsAreHashedWithoutWholeFileLoading()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        const QByteArray payload(2 * 1024 * 1024 + 17, 'q');
        QVERIFY(writeFile(root.filePath("minecraft/mods/large.jar"), payload));

        auto request = requestFor(root, {
            { QQSystems::InstanceDNAArtifactCategory::Mods, root.filePath("minecraft/mods") },
        });
        auto manifest = QQSystems::createInstanceDNAManifest(request);
        QVERIFY(manifest.has_value());
        QCOMPARE(manifest->artifacts.size(), 1);
        QCOMPARE(
            manifest->artifacts.first().sha256,
            QString::fromLatin1(QCryptographicHash::hash(payload, QCryptographicHash::Sha256).toHex()));
    }

    void parsesManifestAndRejectsTampering()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(writeFile(root.filePath("minecraft/mods/example.jar"), "data"));
        auto request = requestFor(root, {
            { QQSystems::InstanceDNAArtifactCategory::Mods, root.filePath("minecraft/mods") },
        });
        auto manifest = QQSystems::createInstanceDNAManifest(request);
        QVERIFY(manifest.has_value());

        auto parsed = QQSystems::parseInstanceDNAManifest(manifest->toJson());
        QVERIFY(parsed.has_value());
        QCOMPARE(parsed->fingerprint, manifest->fingerprint);

        auto unsupported = manifest->toJson();
        unsupported.insert(QStringLiteral("schemaVersion"), 99);
        QVERIFY(!QQSystems::parseInstanceDNAManifest(unsupported).has_value());

        auto tampered = manifest->toJson();
        tampered.insert(QStringLiteral("fingerprint"), QString(64, QLatin1Char('0')));
        QVERIFY(!QQSystems::parseInstanceDNAManifest(tampered).has_value());

        auto escaped = manifest->toJson();
        auto artifacts = escaped.value(QStringLiteral("artifacts")).toArray();
        auto artifact = artifacts.first().toObject();
        artifact.insert(QStringLiteral("path"), QStringLiteral("../outside.jar"));
        artifacts[0] = artifact;
        escaped.insert(QStringLiteral("artifacts"), artifacts);
        QVERIFY(!QQSystems::parseInstanceDNAManifest(escaped).has_value());
    }

    void taskWrapperPublishesCompletedManifest()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(writeFile(root.filePath("minecraft/mods/example.jar"), "data"));

        auto request = requestFor(root, {
            { QQSystems::InstanceDNAArtifactCategory::Mods, root.filePath("minecraft/mods") },
        });
        QQSystems::InstanceDNATask task(request);
        task.start();

        QVERIFY(task.wasSuccessful());
        QVERIFY(task.result().has_value());
        QCOMPARE(task.result()->artifacts.size(), 1);
    }

    void serializesTypedV1SchemaWithoutAbsolutePaths()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(writeFile(root.filePath("minecraft/mods/example.jar"), "data"));

        auto request = requestFor(root, {
            { QQSystems::InstanceDNAArtifactCategory::Mods, root.filePath("minecraft/mods") },
        });
        request.components = {
            { QStringLiteral("fabric"), QStringLiteral("0.16"), true, false },
            { QStringLiteral("net.minecraft"), QStringLiteral("1.21.1"), true, false },
        };
        request.java = { true, QStringLiteral("21.0.1"), 21 };

        auto manifest = QQSystems::createInstanceDNAManifest(request);
        QVERIFY(manifest.has_value());

        const auto json = manifest->toJson();
        QCOMPARE(json.value(QStringLiteral("schemaVersion")).toInt(), 1);
        QCOMPARE(json.value(QStringLiteral("instanceUuid")).toString(), QStringLiteral("instance-uuid"));
        QCOMPARE(json.value(QStringLiteral("minecraftVersion")).toString(), QStringLiteral("1.21.1"));
        QCOMPARE(json.value(QStringLiteral("components")).toArray().size(), 2);
        QCOMPARE(json.value(QStringLiteral("java")).toObject().value(QStringLiteral("majorVersion")).toInt(), 21);
        QCOMPARE(json.value(QStringLiteral("artifacts")).toArray().size(), 1);
        QCOMPARE(json.value(QStringLiteral("fingerprint")).toString(), manifest->fingerprint);
        QVERIFY(!QJsonDocument(json).toJson(QJsonDocument::Compact).contains(root.path().toUtf8()));
    }
};

QTEST_GUILESS_MAIN(InstanceDNATest)

#include "InstanceDNA_test.moc"
