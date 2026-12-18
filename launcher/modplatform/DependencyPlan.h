// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QList>
#include <QString>
#include <QStringList>
#include <QSet>
#include <optional>

#include "Result.h"
#include "modplatform/ModIndex.h"

namespace QQPrisma::Content {

struct DependencyPlanLimits {
    qsizetype maxNodes = 256;
    qsizetype maxEdges = 1024;
    qsizetype maxDepth = 32;
};

struct DependencyPlanNode {
    QString id;
    ModPlatform::ResourceProvider provider;
    ModPlatform::IndexedVersion version;
    bool installed = false;
};

struct DependencyPlanEdge {
    QString sourceNodeId;
    ModPlatform::Dependency declaration;
    std::optional<QString> targetNodeId;
};

enum class DependencyPlanDiagnosticCode {
    MissingRequired,
    IncompatibleArtifact,
    UnknownCompatibility,
    ConflictingIncompatibleDependency,
    DependencyCycle,
    NodeBudgetExceeded,
    EdgeBudgetExceeded,
    DepthBudgetExceeded,
    UnclassifiedDependencyType
};

struct DependencyPlanDiagnostic {
    DependencyPlanDiagnosticCode code;
    bool blocking = true;
    QString sourceNodeId;
    QString targetNodeId;
    QString message;
};

struct DependencyPlanInput {
    QStringList rootNodeIds;
    QList<DependencyPlanNode> nodes;
    QList<DependencyPlanEdge> edges;
    QString minecraftVersion;
    QSet<ModLoaderType> loaders;
    DependencyPlanLimits limits;
};

struct DependencyPlan {
    QList<DependencyPlanNode> nodes;
    QList<DependencyPlanEdge> edges;
    QStringList installOrder;
    QList<DependencyPlanDiagnostic> diagnostics;

    [[nodiscard]] bool isExecutable() const;
};

} // namespace QQPrisma::Content
