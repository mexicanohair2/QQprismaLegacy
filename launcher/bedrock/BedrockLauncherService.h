// SPDX-License-Identifier: GPL-3.0-only AND Apache-2.0
/*
 * QQPrisma native Bedrock integration.
 *
 * This file is part of QQPrisma and is distributed under the licenses above.
 */

#pragma once

#include <QString>

namespace Bedrock {

/**
 * Availability of the official Bedrock application for the current user.
 *
 * Unknown is deliberately distinct from NotInstalled: a failed package query
 * must never be presented as proof that the game is absent.
 */
enum class BedrockAvailability {
    Installed,
    NotInstalled,
    Unknown,
};

/**
 * Outcome of requesting activation of the registered Bedrock application.
 */
enum class BedrockLaunchStatus {
    Started,
    NotInstalled,
    ActivationFailed,
    UnsupportedPlatform,
};

struct BedrockDetectionResult {
    BedrockAvailability availability;
    // Empty when detection completed without an error.
    QString diagnostic;
};

struct BedrockLaunchResult {
    BedrockLaunchStatus status;
    // Empty when activation was successfully requested.
    QString diagnostic;
};

/**
 * Platform-neutral boundary for detecting and launching official Bedrock.
 *
 * Implementations must operate on the current user's registered application.
 * They must not treat Bedrock as a Java instance or modify game/user data.
 */
class BedrockLauncherService {
public:
    virtual ~BedrockLauncherService() = default;

    virtual BedrockDetectionResult detect() const = 0;
    virtual BedrockLaunchResult launch() = 0;
};

}  // namespace Bedrock
