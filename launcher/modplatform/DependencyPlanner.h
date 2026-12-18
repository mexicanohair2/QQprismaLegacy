// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "DependencyPlan.h"

namespace QQPrisma::Content {

class DependencyPlanner final {
public:
    [[nodiscard]] static Result<QString> makeNodeId(
        ModPlatform::ResourceProvider provider,
        const ModPlatform::IndexedVersion& version);

    [[nodiscard]] static Result<DependencyPlan> build(
        const DependencyPlanInput& input);
};

} // namespace QQPrisma::Content
