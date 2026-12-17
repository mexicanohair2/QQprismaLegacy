// SPDX-License-Identifier: GPL-3.0-only AND Apache-2.0

#include <QTest>

#include <bedrock/BedrockLauncherService.h>

#include <type_traits>

namespace {

class FakeBedrockLauncherService final : public Bedrock::BedrockLauncherService {
public:
    Bedrock::BedrockDetectionResult detection{
        Bedrock::BedrockAvailability::Unknown,
        QStringLiteral("Detection has not been configured"),
    };
    Bedrock::BedrockLaunchResult launchResult{
        Bedrock::BedrockLaunchStatus::ActivationFailed,
        QStringLiteral("Launch has not been configured"),
    };

    Bedrock::BedrockDetectionResult detect() const override { return detection; }
    Bedrock::BedrockLaunchResult launch() override { return launchResult; }
};

static_assert(!std::is_abstract_v<FakeBedrockLauncherService>);

}  // namespace

class BedrockLauncherServiceTest : public QObject {
    Q_OBJECT

private slots:
    void detectionPreservesAllAvailabilityStates()
    {
        FakeBedrockLauncherService service;

        service.detection = {
            Bedrock::BedrockAvailability::Installed,
            {},
        };
        QCOMPARE(static_cast<int>(service.detect().availability),
                 static_cast<int>(Bedrock::BedrockAvailability::Installed));
        QVERIFY(service.detect().diagnostic.isEmpty());

        service.detection = {
            Bedrock::BedrockAvailability::NotInstalled,
            {},
        };
        QCOMPARE(static_cast<int>(service.detect().availability),
                 static_cast<int>(Bedrock::BedrockAvailability::NotInstalled));

        service.detection = {
            Bedrock::BedrockAvailability::Unknown,
            QStringLiteral("Package enumeration failed"),
        };
        const auto unknown = service.detect();
        QCOMPARE(static_cast<int>(unknown.availability),
                 static_cast<int>(Bedrock::BedrockAvailability::Unknown));
        QCOMPARE(unknown.diagnostic, QStringLiteral("Package enumeration failed"));
    }

    void launchPreservesAllOutcomes()
    {
        FakeBedrockLauncherService service;

        const Bedrock::BedrockLaunchStatus statuses[] = {
            Bedrock::BedrockLaunchStatus::Started,
            Bedrock::BedrockLaunchStatus::NotInstalled,
            Bedrock::BedrockLaunchStatus::ActivationFailed,
            Bedrock::BedrockLaunchStatus::UnsupportedPlatform,
        };

        for (const auto status : statuses) {
            service.launchResult = { status, {} };
            QCOMPARE(static_cast<int>(service.launch().status), static_cast<int>(status));
            QVERIFY(service.launch().diagnostic.isEmpty());
        }

        service.launchResult = {
            Bedrock::BedrockLaunchStatus::ActivationFailed,
            QStringLiteral("App activation returned an error"),
        };
        const auto failed = service.launch();
        QCOMPARE(static_cast<int>(failed.status),
                 static_cast<int>(Bedrock::BedrockLaunchStatus::ActivationFailed));
        QCOMPARE(failed.diagnostic, QStringLiteral("App activation returned an error"));
    }
};

QTEST_GUILESS_MAIN(BedrockLauncherServiceTest)

#include "BedrockLauncherService_test.moc"
