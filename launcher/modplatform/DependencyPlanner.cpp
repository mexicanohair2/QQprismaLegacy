// SPDX-License-Identifier: GPL-3.0-only
#include "DependencyPlanner.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QMap>
#include <QQueue>
#include <algorithm>
#include <functional>
#include <queue>
#include <set>

namespace QQPrisma::Content {
namespace {

QString providerKey(ModPlatform::ResourceProvider provider)
{
    switch (provider) {
        case ModPlatform::ResourceProvider::MODRINTH: return QStringLiteral("modrinth");
        case ModPlatform::ResourceProvider::FLAME: return QStringLiteral("flame");
    }
    return {};
}

QString dependencyTypeKey(const ModPlatform::DependencyType& type)
{
    return type.toString().toUpper();
}

QString variantIdentity(const QVariant& value)
{
    if (!value.isValid() || value.isNull()) {
        return {};
    }
    return value.toString();
}

QString edgeIdentity(const DependencyPlanEdge& edge)
{
    QJsonArray parts;
    parts.append(edge.sourceNodeId);
    parts.append(dependencyTypeKey(edge.declaration.type));
    parts.append(variantIdentity(edge.declaration.addonId));
    parts.append(edge.declaration.version);
    parts.append(edge.targetNodeId.value_or(QString{}));
    return QString::fromLatin1(QJsonDocument(parts).toJson(QJsonDocument::Compact));
}

void addDiagnostic(DependencyPlan& plan,
                   DependencyPlanDiagnosticCode code,
                   const QString& source,
                   const QString& target,
                   const QString& message)
{
    plan.diagnostics.append({ .code = code,
                              .blocking = true,
                              .sourceNodeId = source,
                              .targetNodeId = target,
                              .message = message });
}

void sortDiagnostics(QList<DependencyPlanDiagnostic>& diagnostics)
{
    std::ranges::sort(diagnostics, [](const auto& left, const auto& right) {
        if (left.code != right.code) return left.code < right.code;
        if (left.sourceNodeId != right.sourceNodeId) return left.sourceNodeId < right.sourceNodeId;
        if (left.targetNodeId != right.targetNodeId) return left.targetNodeId < right.targetNodeId;
        return left.message < right.message;
    });
}

enum class Compatibility { Compatible, Incompatible, Unknown };

Compatibility checkCompatibility(const DependencyPlanNode& node, const DependencyPlanInput& input)
{
    if (input.minecraftVersion.isEmpty() || node.version.mcVersion.isEmpty() ||
        input.loaders.isEmpty() || node.version.loaders.isEmpty()) {
        return Compatibility::Unknown;
    }

    if (!node.version.mcVersion.contains(input.minecraftVersion) ||
        !node.version.loaders.intersects(input.loaders)) {
        return Compatibility::Incompatible;
    }
    return Compatibility::Compatible;
}

} // namespace

Result<QString> DependencyPlanner::makeNodeId(
    ModPlatform::ResourceProvider provider,
    const ModPlatform::IndexedVersion& version)
{
    const auto providerName = providerKey(provider);
    const auto projectId = variantIdentity(version.addonId);
    const auto fileId = variantIdentity(version.fileId);
    const auto versionId = version.version;

    if (providerName.isEmpty()) {
        return std::unexpected(QStringLiteral("Unsupported dependency provider."));
    }
    if (projectId.isEmpty() && fileId.isEmpty() && versionId.isEmpty()) {
        return std::unexpected(QStringLiteral("Dependency version has no usable provider identity."));
    }

    // JSON array encoding is unambiguous even when provider IDs contain separators.
    QJsonArray identity;
    identity.append(providerName);
    identity.append(projectId);
    identity.append(fileId);
    identity.append(versionId);
    const auto encoded = QJsonDocument(identity).toJson(QJsonDocument::Compact).toBase64(
        QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals);
    return QStringLiteral("dep:") + QString::fromLatin1(encoded);
}

Result<DependencyPlan> DependencyPlanner::build(const DependencyPlanInput& input)
{
    if (input.limits.maxNodes <= 0 || input.limits.maxEdges <= 0 || input.limits.maxDepth <= 0) {
        return std::unexpected(QStringLiteral("Dependency plan limits must all be positive."));
    }
    if (input.rootNodeIds.isEmpty()) {
        return std::unexpected(QStringLiteral("At least one dependency root is required."));
    }

    DependencyPlan plan;
    plan.nodes = input.nodes;
    plan.edges = input.edges;
    std::ranges::sort(plan.nodes, [](const auto& left, const auto& right) { return left.id < right.id; });
    std::ranges::sort(plan.edges, [](const auto& left, const auto& right) { return edgeIdentity(left) < edgeIdentity(right); });

    QMap<QString, const DependencyPlanNode*> nodesById;
    for (const auto& node : input.nodes) {
        if (node.id.isEmpty()) {
            return std::unexpected(QStringLiteral("Dependency node identity is empty."));
        }
        if (nodesById.contains(node.id)) {
            return std::unexpected(QStringLiteral("Duplicate dependency node identity."));
        }
        auto expectedId = makeNodeId(node.provider, node.version);
        if (!expectedId || expectedId.value() != node.id) {
            return std::unexpected(QStringLiteral("Dependency node identity does not match its provider metadata."));
        }
        nodesById.insert(node.id, &node);
    }

    QSet<QString> roots;
    for (const auto& root : input.rootNodeIds) {
        if (root.isEmpty() || !nodesById.contains(root)) {
            return std::unexpected(QStringLiteral("A dependency root references a missing node."));
        }
        if (roots.contains(root)) {
            return std::unexpected(QStringLiteral("Duplicate dependency root identity."));
        }
        roots.insert(root);
    }

    QSet<QString> edgeIds;
    for (const auto& edge : input.edges) {
        if (edge.sourceNodeId.isEmpty() || !nodesById.contains(edge.sourceNodeId)) {
            return std::unexpected(QStringLiteral("A dependency edge references a missing source node."));
        }
        if (edge.targetNodeId && (edge.targetNodeId->isEmpty() || !nodesById.contains(*edge.targetNodeId))) {
            return std::unexpected(QStringLiteral("A dependency edge references a missing target node."));
        }
        if (edge.targetNodeId) {
            const auto* sourceNode = nodesById.value(edge.sourceNodeId);
            const auto* targetNode = nodesById.value(*edge.targetNodeId);
            if (sourceNode->provider != targetNode->provider) {
                return std::unexpected(QStringLiteral("A dependency edge crosses provider boundaries."));
            }
            const auto declaredProject = variantIdentity(edge.declaration.addonId);
            const auto targetProject = variantIdentity(targetNode->version.addonId);
            const auto declaredVersion = edge.declaration.version;
            const auto targetVersion = targetNode->version.version;
            const auto targetFile = variantIdentity(targetNode->version.fileId);
            if ((!declaredProject.isEmpty() && declaredProject != targetProject) ||
                (!declaredVersion.isEmpty() && declaredVersion != targetVersion && declaredVersion != targetFile)) {
                return std::unexpected(QStringLiteral("A dependency edge target does not match its provider declaration."));
            }
        }
        const auto identity = edgeIdentity(edge);
        if (edgeIds.contains(identity)) {
            return std::unexpected(QStringLiteral("Duplicate dependency edge identity."));
        }
        edgeIds.insert(identity);
    }

    if (input.nodes.size() > input.limits.maxNodes) {
        addDiagnostic(plan, DependencyPlanDiagnosticCode::NodeBudgetExceeded, {}, {},
                      QStringLiteral("Dependency graph exceeds the configured node limit."));
    }
    if (input.edges.size() > input.limits.maxEdges) {
        addDiagnostic(plan, DependencyPlanDiagnosticCode::EdgeBudgetExceeded, {}, {},
                      QStringLiteral("Dependency graph exceeds the configured edge limit."));
    }
    if (input.nodes.size() > input.limits.maxNodes || input.edges.size() > input.limits.maxEdges) {
        sortDiagnostics(plan.diagnostics);
        return plan;
    }

    QMap<QString, QList<const DependencyPlanEdge*>> requiredEdges;
    QMap<QString, QList<const DependencyPlanEdge*>> outgoingEdges;
    for (const auto& edge : input.edges) {
        outgoingEdges[edge.sourceNodeId].append(&edge);
        if (edge.declaration.type == ModPlatform::DependencyType::REQUIRED) {
            requiredEdges[edge.sourceNodeId].append(&edge);
        }
    }

    // Select only roots and their REQUIRED dependency closure. Optional candidates
    // remain in the returned graph but are never pulled into the install order.
    QSet<QString> selected;
    QMap<QString, qsizetype> depth;
    QQueue<QString> queue;
    for (const auto& root : input.rootNodeIds) {
        selected.insert(root);
        depth.insert(root, 0);
        queue.enqueue(root);
    }

    while (!queue.isEmpty()) {
        const auto source = queue.dequeue();
        for (const auto* edge : requiredEdges.value(source)) {
            if (!edge->targetNodeId) {
                addDiagnostic(plan, DependencyPlanDiagnosticCode::MissingRequired, source, {},
                              QStringLiteral("A required dependency could not be resolved."));
                continue;
            }
            const auto target = *edge->targetNodeId;
            if (!selected.contains(target)) {
                const auto targetDepth = depth.value(source) + 1;
                selected.insert(target);
                depth.insert(target, targetDepth);
                if (targetDepth <= input.limits.maxDepth) {
                    queue.enqueue(target);
                }
            }
        }
    }

    for (const auto& node : input.nodes) {
        const auto compatibility = checkCompatibility(node, input);
        if (compatibility == Compatibility::Incompatible) {
            addDiagnostic(plan, DependencyPlanDiagnosticCode::IncompatibleArtifact, node.id, {},
                          QStringLiteral("A selected dependency does not match the target Minecraft version or loader."));
        } else if (compatibility == Compatibility::Unknown) {
            addDiagnostic(plan, DependencyPlanDiagnosticCode::UnknownCompatibility, node.id, {},
                          QStringLiteral("Minecraft version or loader compatibility metadata is unknown."));
        }
    }

    for (const auto& edge : input.edges) {
        if (!selected.contains(edge.sourceNodeId)) {
            continue;
        }
        const auto type = edge.declaration.type;
        if (type == ModPlatform::DependencyType::INCOMPATIBLE && edge.targetNodeId) {
            const auto* target = nodesById.value(*edge.targetNodeId);
            if (selected.contains(*edge.targetNodeId) || target->installed) {
                addDiagnostic(plan, DependencyPlanDiagnosticCode::ConflictingIncompatibleDependency,
                              edge.sourceNodeId, *edge.targetNodeId,
                              QStringLiteral("A selected dependency conflicts with an incompatible dependency declaration."));
            }
        } else if (type == ModPlatform::DependencyType::EMBEDDED ||
                   type == ModPlatform::DependencyType::TOOL ||
                   type == ModPlatform::DependencyType::INCLUDE ||
                   type == ModPlatform::DependencyType::UNKNOWN) {
            addDiagnostic(plan, DependencyPlanDiagnosticCode::UnclassifiedDependencyType,
                          edge.sourceNodeId, edge.targetNodeId.value_or(QString{}),
                          QStringLiteral("A dependency declaration requires an explicit provider-specific policy."));
        }
    }

    for (auto it = depth.cbegin(); it != depth.cend(); ++it) {
        if (it.value() > input.limits.maxDepth) {
            addDiagnostic(plan, DependencyPlanDiagnosticCode::DepthBudgetExceeded, it.key(), {},
                          QStringLiteral("Dependency graph exceeds the configured depth limit."));
        }
    }

    // Detect cycles in the selected REQUIRED graph and retain a stable cycle path.
    QMap<QString, int> color;
    QStringList stack;
    bool hasCycle = false;
    std::function<void(const QString&)> visit = [&](const QString& id) {
        color[id] = 1;
        stack.append(id);
        auto edges = requiredEdges.value(id);
        std::ranges::sort(edges, [](const auto* a, const auto* b) {
            return a->targetNodeId.value_or(QString{}) < b->targetNodeId.value_or(QString{});
        });
        for (const auto* edge : edges) {
            if (!edge->targetNodeId || !selected.contains(*edge->targetNodeId)) continue;
            const auto target = *edge->targetNodeId;
            if (color.value(target, 0) == 0) {
                visit(target);
            } else if (color.value(target) == 1) {
                hasCycle = true;
                const auto start = stack.indexOf(target);
                QStringList cycle = stack.mid(start);
                cycle.append(target);
                addDiagnostic(plan, DependencyPlanDiagnosticCode::DependencyCycle, id, target,
                              QStringLiteral("Required dependency cycle detected: %1").arg(cycle.join(QStringLiteral(" -> "))));
            }
        }
        stack.removeLast();
        color[id] = 2;
    };

    QStringList selectedIds = selected.values();
    selectedIds.sort(Qt::CaseSensitive);
    for (const auto& id : selectedIds) {
        if (color.value(id, 0) == 0) visit(id);
    }

    bool depthExceeded = false;
    for (auto it = depth.cbegin(); it != depth.cend(); ++it) {
        depthExceeded = depthExceeded || it.value() > input.limits.maxDepth;
    }
    const bool overBudget = input.nodes.size() > input.limits.maxNodes ||
                            input.edges.size() > input.limits.maxEdges || depthExceeded;

    if (!hasCycle && !overBudget) {
        // Kahn's algorithm on dependency -> dependent edges.
        QMap<QString, qsizetype> indegree;
        QMap<QString, QStringList> dependents;
        for (const auto& id : selectedIds) indegree.insert(id, 0);
        for (const auto& source : selectedIds) {
            for (const auto* edge : requiredEdges.value(source)) {
                if (!edge->targetNodeId || !selected.contains(*edge->targetNodeId)) continue;
                const auto target = *edge->targetNodeId;
                dependents[target].append(source);
                indegree[source] = indegree.value(source) + 1;
            }
        }
        std::priority_queue<QString, std::vector<QString>, std::greater<>> ready;
        for (auto it = indegree.cbegin(); it != indegree.cend(); ++it) {
            if (it.value() == 0) ready.push(it.key());
        }
        QStringList ordered;
        while (!ready.empty()) {
            const auto id = ready.top();
            ready.pop();
            ordered.append(id);
            auto next = dependents.value(id);
            next.sort(Qt::CaseSensitive);
            for (const auto& dependent : next) {
                const auto nextDegree = indegree.value(dependent) - 1;
                indegree[dependent] = nextDegree;
                if (nextDegree == 0) ready.push(dependent);
            }
        }
        if (ordered.size() == selected.size()) {
            for (const auto& id : ordered) {
                if (!nodesById.value(id)->installed) plan.installOrder.append(id);
            }
        }
    }

    sortDiagnostics(plan.diagnostics);
    return plan;
}

} // namespace QQPrisma::Content
