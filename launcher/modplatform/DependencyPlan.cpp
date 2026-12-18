// SPDX-License-Identifier: GPL-3.0-only
#include "DependencyPlan.h"

#include <algorithm>

namespace QQPrisma::Content {

bool DependencyPlan::isExecutable() const
{
    return std::ranges::none_of(diagnostics, [](const auto& diagnostic) { return diagnostic.blocking; });
}

} // namespace QQPrisma::Content
