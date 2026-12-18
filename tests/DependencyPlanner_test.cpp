// SPDX-License-Identifier: GPL-3.0-only
#include <QTest>
#include <algorithm>

#include "modplatform/DependencyPlanner.h"

using namespace QQPrisma::Content;

namespace {

DependencyPlanNode makeNode(ModPlatform::ResourceProvider provider,
                            const QString& projectId,
                            const QString& fileId,
                            const QString& versionId,
                            bool installed = false)
{
    ModPlatform::IndexedVersion version;
    if (!projectId.isNull()) version.addonId = projectId;
    if (!fileId.isNull()) version.fileId = fileId;
    version.version = versionId;
    version.mcVersion = { QStringLiteral("1.20.1") };
    version.loaders.insert(ModLoaderType::Fabric);

    const auto id = DependencyPlanner::makeNodeId(provider, version);
    Q_ASSERT(id.has_value());
    return { .id = id.value(), .provider = provider, .version = version, .installed = installed };
}

DependencyPlanEdge edge(const DependencyPlanNode& source,
                        const DependencyPlanNode* target,
                        ModPlatform::DependencyType type = ModPlatform::DependencyType::REQUIRED)
{
    ModPlatform::Dependency declaration;
    declaration.type = type;
    if (target) {
        declaration.addonId = target->version.addonId;
        declaration.version = target->version.version;
    }
    return { .sourceNodeId = source.id,
             .declaration = declaration,
             .targetNodeId = target ? std::optional<QString>(target->id) : std::nullopt };
}

DependencyPlanInput inputFor(const DependencyPlanNode& root)
{
    DependencyPlanInput input;
    input.rootNodeIds = { root.id };
    input.nodes = { root };
    input.minecraftVersion = QStringLiteral("1.20.1");
    input.loaders.insert(ModLoaderType::Fabric);
    return input;
}

bool hasDiagnostic(const DependencyPlan& plan, DependencyPlanDiagnosticCode code)
{
    return std::ranges::any_of(plan.diagnostics, [code](const auto& diagnostic) { return diagnostic.code == code; });
}

} // namespace

class DependencyPlannerTest : public QObject {
    Q_OBJECT

private slots:
    void nodeIdentityIsProviderScoped()
    {
        ModPlatform::IndexedVersion version;
        version.addonId = QStringLiteral("same-project");
        version.fileId = QStringLiteral("same-file");
        version.version = QStringLiteral("v1");

        const auto modrinth = DependencyPlanner::makeNodeId(ModPlatform::ResourceProvider::MODRINTH, version);
        const auto flame = DependencyPlanner::makeNodeId(ModPlatform::ResourceProvider::FLAME, version);

        QVERIFY(modrinth);
        QVERIFY(flame);
        QVERIFY(modrinth.value() != flame.value());
    }

    void nodeIdentitySupportsFileOnlyAndRejectsEmpty()
    {
        ModPlatform::IndexedVersion fileOnly;
        fileOnly.fileId = QStringLiteral("file-123");
        fileOnly.version = QStringLiteral("version-123");
        QVERIFY(DependencyPlanner::makeNodeId(ModPlatform::ResourceProvider::MODRINTH, fileOnly));

        ModPlatform::IndexedVersion empty;
        QVERIFY(!DependencyPlanner::makeNodeId(ModPlatform::ResourceProvider::MODRINTH, empty));

        ModPlatform::IndexedVersion projectOnly;
        projectOnly.addonId = QStringLiteral("project-without-artifact");
        QVERIFY(!DependencyPlanner::makeNodeId(ModPlatform::ResourceProvider::MODRINTH, projectOnly));
    }

    void requiredDependencyIsOrderedBeforeRoot()
    {
        const auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        const auto dependency = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("dependency"), QStringLiteral("dep-file"), QStringLiteral("dep-v"));
        auto input = inputFor(root);
        input.nodes.append(dependency);
        input.edges.append(edge(root, &dependency));

        const auto result = DependencyPlanner::build(input);
        QVERIFY(result);
        QVERIFY(result->isExecutable());
        QCOMPARE(result->installOrder, QStringList({ dependency.id, root.id }));
    }

    void optionalDependencyIsPreservedButNotSelected()
    {
        const auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        const auto optional = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("optional"), QStringLiteral("optional-file"), QStringLiteral("optional-v"));
        auto input = inputFor(root);
        input.nodes.append(optional);
        input.edges.append(edge(root, &optional, ModPlatform::DependencyType::OPTIONAL));

        const auto result = DependencyPlanner::build(input);
        QVERIFY(result);
        QVERIFY(result->isExecutable());
        QCOMPARE(result->edges.size(), 1);
        QCOMPARE(result->installOrder, QStringList({ root.id }));
    }

    void optionalIncompatibleCandidateBlocksPreflight()
    {
        const auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        auto optional = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("optional"), QStringLiteral("optional-file"), QStringLiteral("optional-v"));
        optional.version.mcVersion = { QStringLiteral("1.19.4") };

        auto input = inputFor(root);
        input.nodes.append(optional);
        input.edges.append(edge(root, &optional, ModPlatform::DependencyType::OPTIONAL));

        const auto result = DependencyPlanner::build(input);
        QVERIFY(result);
        QVERIFY(!result->isExecutable());
        QVERIFY(hasDiagnostic(*result, DependencyPlanDiagnosticCode::IncompatibleArtifact));
        QCOMPARE(result->edges.size(), 1);
        QCOMPARE(result->installOrder, QStringList({ root.id }));
        QVERIFY(!result->installOrder.contains(optional.id));
    }

    void optionalUnknownCompatibilityBlocksPreflight()
    {
        const auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        auto optional = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("optional"), QStringLiteral("optional-file"), QStringLiteral("optional-v"));
        optional.version.mcVersion.clear();

        auto input = inputFor(root);
        input.nodes.append(optional);
        input.edges.append(edge(root, &optional, ModPlatform::DependencyType::OPTIONAL));

        const auto result = DependencyPlanner::build(input);
        QVERIFY(result);
        QVERIFY(!result->isExecutable());
        QVERIFY(hasDiagnostic(*result, DependencyPlanDiagnosticCode::UnknownCompatibility));
        QCOMPARE(result->edges.size(), 1);
        QCOMPARE(result->installOrder, QStringList({ root.id }));
        QVERIFY(!result->installOrder.contains(optional.id));
    }

    void sharedTransitiveDependencyIsInstalledOnce()
    {
        const auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        const auto left = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("left"), QStringLiteral("left-file"), QStringLiteral("left-v"));
        const auto right = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("right"), QStringLiteral("right-file"), QStringLiteral("right-v"));
        const auto shared = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("shared"), QStringLiteral("shared-file"), QStringLiteral("shared-v"));
        auto input = inputFor(root);
        input.nodes.append(left);
        input.nodes.append(right);
        input.nodes.append(shared);
        input.edges.append(edge(root, &left));
        input.edges.append(edge(root, &right));
        input.edges.append(edge(left, &shared));
        input.edges.append(edge(right, &shared));

        const auto result = DependencyPlanner::build(input);
        QVERIFY(result);
        QVERIFY(result->isExecutable());
        QCOMPARE(result->installOrder.size(), 4);
        QCOMPARE(result->installOrder.count(shared.id), 1);
        QVERIFY(result->installOrder.indexOf(shared.id) < result->installOrder.indexOf(left.id));
        QVERIFY(result->installOrder.indexOf(shared.id) < result->installOrder.indexOf(right.id));
    }

    void unresolvedRequiredDependencyBlocksPlan()
    {
        const auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        auto input = inputFor(root);
        input.edges.append(edge(root, nullptr));

        const auto result = DependencyPlanner::build(input);
        QVERIFY(result);
        QVERIFY(!result->isExecutable());
        QVERIFY(hasDiagnostic(*result, DependencyPlanDiagnosticCode::MissingRequired));
    }

    void requiredCycleBlocksPlan()
    {
        const auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        const auto dependency = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("dependency"), QStringLiteral("dep-file"), QStringLiteral("dep-v"));
        auto input = inputFor(root);
        input.nodes.append(dependency);
        input.edges.append(edge(root, &dependency));
        input.edges.append(edge(dependency, &root));

        const auto result = DependencyPlanner::build(input);
        QVERIFY(result);
        QVERIFY(!result->isExecutable());
        QVERIFY(hasDiagnostic(*result, DependencyPlanDiagnosticCode::DependencyCycle));
        QVERIFY(result->installOrder.isEmpty());
    }

    void incompatibleArtifactBlocksPlan()
    {
        auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        root.version.mcVersion = { QStringLiteral("1.19.4") };
        root.id = DependencyPlanner::makeNodeId(root.provider, root.version).value();
        auto input = inputFor(root);

        const auto result = DependencyPlanner::build(input);
        QVERIFY(result);
        QVERIFY(!result->isExecutable());
        QVERIFY(hasDiagnostic(*result, DependencyPlanDiagnosticCode::IncompatibleArtifact));
    }

    void unknownCompatibilityBlocksPlan()
    {
        auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        root.version.mcVersion.clear();
        root.id = DependencyPlanner::makeNodeId(root.provider, root.version).value();
        auto input = inputFor(root);

        const auto result = DependencyPlanner::build(input);
        QVERIFY(result);
        QVERIFY(!result->isExecutable());
        QVERIFY(hasDiagnostic(*result, DependencyPlanDiagnosticCode::UnknownCompatibility));
    }

    void unknownLoaderMetadataBlocksPlan()
    {
        auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        root.version.loaders.clear();
        root.id = DependencyPlanner::makeNodeId(root.provider, root.version).value();
        auto input = inputFor(root);

        const auto result = DependencyPlanner::build(input);
        QVERIFY(result);
        QVERIFY(!result->isExecutable());
        QVERIFY(hasDiagnostic(*result, DependencyPlanDiagnosticCode::UnknownCompatibility));
    }

    void incompatibleDeclarationConflictsWithSelectedTarget()
    {
        const auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        const auto dependency = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("dependency"), QStringLiteral("dep-file"), QStringLiteral("dep-v"));
        auto input = inputFor(root);
        input.nodes.append(dependency);
        input.edges.append(edge(root, &dependency));
        input.edges.append(edge(root, &dependency, ModPlatform::DependencyType::INCOMPATIBLE));

        const auto result = DependencyPlanner::build(input);
        QVERIFY(result);
        QVERIFY(!result->isExecutable());
        QVERIFY(hasDiagnostic(*result, DependencyPlanDiagnosticCode::ConflictingIncompatibleDependency));
    }

    void unclassifiedDependencyIsPreservedAndBlocks()
    {
        const auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        auto input = inputFor(root);
        input.edges.append(edge(root, nullptr, ModPlatform::DependencyType::TOOL));

        const auto result = DependencyPlanner::build(input);
        QVERIFY(result);
        QVERIFY(!result->isExecutable());
        QVERIFY(hasDiagnostic(*result, DependencyPlanDiagnosticCode::UnclassifiedDependencyType));
    }


    void unclassifiedDependencyTypesArePreserved()
    {
        const auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        const QList<ModPlatform::DependencyType> types = {
            ModPlatform::DependencyType::EMBEDDED,
            ModPlatform::DependencyType::INCLUDE,
            ModPlatform::DependencyType::UNKNOWN
        };

        for (const auto type : types) {
            auto input = inputFor(root);
            input.edges.append(edge(root, nullptr, type));

            const auto result = DependencyPlanner::build(input);
            QVERIFY(result);
            QVERIFY(!result->isExecutable());
            QVERIFY(hasDiagnostic(*result, DependencyPlanDiagnosticCode::UnclassifiedDependencyType));
            QCOMPARE(result->edges.size(), 1);
            QVERIFY(result->edges.first().declaration.type == type);
        }
    }

    void installedDependencySatisfiesEdgeAndIsNotInstalledAgain()
    {
        const auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        const auto installed = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("installed"), QStringLiteral("installed-file"), QStringLiteral("installed-v"), true);
        auto input = inputFor(root);
        input.nodes.append(installed);
        input.edges.append(edge(root, &installed));

        const auto result = DependencyPlanner::build(input);
        QVERIFY(result);
        QVERIFY(result->isExecutable());
        QCOMPARE(result->installOrder, QStringList({ root.id }));
    }

    void nodeBudgetIsEnforced()
    {
        const auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        const auto child = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("child"), QStringLiteral("child-file"), QStringLiteral("child-v"));
        const auto leaf = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("leaf"), QStringLiteral("leaf-file"), QStringLiteral("leaf-v"));
        auto input = inputFor(root);
        input.nodes.append(child);
        input.nodes.append(leaf);
        input.edges.append(edge(root, &child));
        input.edges.append(edge(child, &leaf));
        input.limits.maxNodes = 2;

        const auto result = DependencyPlanner::build(input);
        QVERIFY(result);
        QVERIFY(!result->isExecutable());
        QVERIFY(hasDiagnostic(*result, DependencyPlanDiagnosticCode::NodeBudgetExceeded));
    }

    void depthBudgetIsEnforced()
    {
        const auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        const auto child = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("child"), QStringLiteral("child-file"), QStringLiteral("child-v"));
        const auto leaf = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("leaf"), QStringLiteral("leaf-file"), QStringLiteral("leaf-v"));
        auto input = inputFor(root);
        input.nodes.append(child);
        input.nodes.append(leaf);
        input.edges.append(edge(root, &child));
        input.edges.append(edge(child, &leaf));
        input.limits.maxDepth = 1;

        const auto result = DependencyPlanner::build(input);
        QVERIFY(result);
        QVERIFY(!result->isExecutable());
        QVERIFY(hasDiagnostic(*result, DependencyPlanDiagnosticCode::DepthBudgetExceeded));
    }

    void edgeBudgetIsEnforced()
    {
        const auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        const auto one = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("one"), QStringLiteral("one-file"), QStringLiteral("one-v"));
        const auto two = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("two"), QStringLiteral("two-file"), QStringLiteral("two-v"));
        auto input = inputFor(root);
        input.nodes.append(one);
        input.nodes.append(two);
        input.edges.append(edge(root, &one));
        input.edges.append(edge(root, &two));
        input.limits.maxEdges = 1;

        const auto result = DependencyPlanner::build(input);
        QVERIFY(result);
        QVERIFY(!result->isExecutable());
        QVERIFY(hasDiagnostic(*result, DependencyPlanDiagnosticCode::EdgeBudgetExceeded));
    }

    void duplicateEdgesAreRejectedAsStructuralErrors()
    {
        const auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        const auto dependency = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("dependency"), QStringLiteral("dep-file"), QStringLiteral("dep-v"));
        auto input = inputFor(root);
        input.nodes.append(dependency);
        input.edges.append(edge(root, &dependency));
        input.edges.append(edge(root, &dependency));

        QVERIFY(!DependencyPlanner::build(input));
    }

    void reorderedInputsProduceSameOrder()
    {
        const auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        const auto left = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("left"), QStringLiteral("left-file"), QStringLiteral("left-v"));
        const auto right = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("right"), QStringLiteral("right-file"), QStringLiteral("right-v"));
        auto first = inputFor(root);
        first.nodes.append(left);
        first.nodes.append(right);
        first.edges.append(edge(root, &left));
        first.edges.append(edge(root, &right));

        auto second = first;
        std::reverse(second.nodes.begin(), second.nodes.end());
        std::reverse(second.edges.begin(), second.edges.end());

        const auto a = DependencyPlanner::build(first);
        const auto b = DependencyPlanner::build(second);
        QVERIFY(a);
        QVERIFY(b);
        QCOMPARE(a->installOrder, b->installOrder);
        QCOMPARE(a->nodes.size(), b->nodes.size());
        QCOMPARE(a->edges.size(), b->edges.size());
        for (qsizetype i = 0; i < a->nodes.size(); ++i) QCOMPARE(a->nodes.at(i).id, b->nodes.at(i).id);
        for (qsizetype i = 0; i < a->edges.size(); ++i) {
            QCOMPARE(a->edges.at(i).sourceNodeId, b->edges.at(i).sourceNodeId);
            QVERIFY(a->edges.at(i).targetNodeId == b->edges.at(i).targetNodeId);
        }
        QCOMPARE(a->installOrder.size(), 3);
    }

    void selfLoopBlocksPlan()
    {
        const auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        auto input = inputFor(root);
        input.edges.append(edge(root, &root));

        const auto result = DependencyPlanner::build(input);
        QVERIFY(result);
        QVERIFY(!result->isExecutable());
        QVERIFY(hasDiagnostic(*result, DependencyPlanDiagnosticCode::DependencyCycle));
    }

    void transitiveCycleBlocksPlan()
    {
        const auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        const auto middle = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("middle"), QStringLiteral("middle-file"), QStringLiteral("middle-v"));
        const auto leaf = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("leaf"), QStringLiteral("leaf-file"), QStringLiteral("leaf-v"));
        auto input = inputFor(root);
        input.nodes.append(middle);
        input.nodes.append(leaf);
        input.edges.append(edge(root, &middle));
        input.edges.append(edge(middle, &leaf));
        input.edges.append(edge(leaf, &root));

        const auto result = DependencyPlanner::build(input);
        QVERIFY(result);
        QVERIFY(!result->isExecutable());
        QVERIFY(hasDiagnostic(*result, DependencyPlanDiagnosticCode::DependencyCycle));
    }

    void duplicateNodeIdentityIsRejected()
    {
        const auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        auto input = inputFor(root);
        input.nodes.append(root);
        QVERIFY(!DependencyPlanner::build(input));
    }

    void missingRootAndEdgeReferencesAreRejected()
    {
        const auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        auto missingRoot = inputFor(root);
        missingRoot.rootNodeIds = { QStringLiteral("not-present") };
        QVERIFY(!DependencyPlanner::build(missingRoot));

        auto missingSource = inputFor(root);
        auto invalidSource = edge(root, nullptr);
        invalidSource.sourceNodeId = QStringLiteral("not-present");
        missingSource.edges.append(invalidSource);
        QVERIFY(!DependencyPlanner::build(missingSource));

        auto missingTarget = inputFor(root);
        auto invalidTarget = edge(root, nullptr);
        invalidTarget.targetNodeId = QStringLiteral("not-present");
        missingTarget.edges.append(invalidTarget);
        QVERIFY(!DependencyPlanner::build(missingTarget));
    }

    void dependencyDeclarationMustMatchResolvedTarget()
    {
        const auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        const auto dependency = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("dependency"), QStringLiteral("dep-file"), QStringLiteral("dep-v"));
        auto input = inputFor(root);
        input.nodes.append(dependency);
        auto invalidEdge = edge(root, &dependency);
        invalidEdge.declaration.version = QStringLiteral("different-version");
        input.edges.append(invalidEdge);

        QVERIFY(!DependencyPlanner::build(input));
    }

    void incompatibleDeclarationConflictsWithInstalledTarget()
    {
        const auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        const auto installed = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("installed"), QStringLiteral("installed-file"), QStringLiteral("installed-v"), true);
        auto input = inputFor(root);
        input.nodes.append(installed);
        input.edges.append(edge(root, &installed, ModPlatform::DependencyType::INCOMPATIBLE));

        const auto result = DependencyPlanner::build(input);
        QVERIFY(result);
        QVERIFY(!result->isExecutable());
        QVERIFY(hasDiagnostic(*result, DependencyPlanDiagnosticCode::ConflictingIncompatibleDependency));
    }

    void invalidLimitsAreRejected()
    {
        const auto root = makeNode(ModPlatform::ResourceProvider::MODRINTH, QStringLiteral("root"), QStringLiteral("root-file"), QStringLiteral("root-v"));
        auto input = inputFor(root);
        input.limits.maxDepth = 0;
        QVERIFY(!DependencyPlanner::build(input));
    }
};

QTEST_GUILESS_MAIN(DependencyPlannerTest)

#include "DependencyPlanner_test.moc"
