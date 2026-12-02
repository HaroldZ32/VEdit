#include "module_hierarchy.h"

#include <QCoreApplication>
#include <QHash>
#include <QSet>

#include <utility>

namespace vedit::workspace::module_tree {

namespace {

struct BuildState {
    const ModuleCatalog *catalog = nullptr;
    QHash<QString, QSet<QString>> instancePathsByModule;
    int maxRows = kModuleTreeMaxRows;
    int maxDepth = kModuleTreeMaxDepth;
    int rows = 0;
    bool truncated = false;
};

ModuleTreeNode markerNode(ModuleRowKind kind, const QString &moduleName, const QString &path,
                          const QString &note)
{
    ModuleTreeNode node;
    node.kind = kind;
    node.moduleName = moduleName;
    node.instancePath = path;
    node.note = note;
    return node;
}

// Catalog edges keep a canonical path from an elaborated occurrence or a
// definition-relative fallback. Rebase its local suffix under the displayed
// parent so a shared body expands correctly under each sibling instance.
QString localInstancePath(const QString &path, const QString &parentModule,
                          const BuildState &state)
{
    const auto paths = state.instancePathsByModule.constFind(parentModule);
    qsizetype separator = path.lastIndexOf(QLatin1Char('.'));
    while (separator > 0) {
        const QString prefix = path.left(separator);
        if (prefix == parentModule
            || (paths != state.instancePathsByModule.cend() && paths->contains(prefix))) {
            return path.mid(separator + 1);
        }
        separator = path.lastIndexOf(QLatin1Char('.'), separator - 1);
    }
    return path.mid(path.lastIndexOf(QLatin1Char('.')) + 1);
}

ModuleTreeNode instanceNode(const ModuleInstance &instance, const QString &parentModule,
                            const QString &parentPath, const BuildState &state)
{
    ModuleTreeNode node;
    node.moduleName = instance.module;
    const QString suffix = localInstancePath(instance.path, parentModule, state);
    node.instanceName = suffix.mid(suffix.lastIndexOf(QLatin1Char('.')) + 1);
    if (!suffix.isEmpty() && !parentPath.isEmpty()) {
        node.instancePath = parentPath + QLatin1Char('.') + suffix;
    }
    node.instanceFile = instance.file;
    node.instanceLine = instance.line;
    node.instanceColumn = instance.column;
    return node;
}

ModuleTreeNode rootNode(const QString &name)
{
    ModuleTreeNode node;
    node.instancePath = name;
    node.isTop = true;
    return node;
}

void setDefinition(ModuleTreeNode &node, const ModuleDefinition &definition)
{
    node.moduleName = definition.name;
    node.definitionFile = definition.file;
    node.definitionLine = definition.line;
    node.definitionColumn = definition.column;
}

ModuleTreeNode buildNode(const ModuleDefinition &definition, ModuleTreeNode node,
                         int depth, QSet<QString> ancestors, BuildState &state)
{
    ++state.rows;
    setDefinition(node, definition);

    if (depth >= state.maxDepth) {
        if (!definition.children.isEmpty()) {
            node.children.append(markerNode(
                ModuleRowKind::DepthLimit, definition.name, node.instancePath,
                QCoreApplication::translate(
                    "VEdit", "depth limit %1 reached — this module's children are not expanded")
                    .arg(state.maxDepth)));
        }
        return node;
    }

    ancestors.insert(definition.name);
    for (const ModuleInstance &instance : definition.children) {
        if (instance.module.isEmpty()) {
            continue;
        }
        if (state.rows >= state.maxRows) {
            if (!state.truncated) {
                state.truncated = true;
                node.children.append(markerNode(
                    ModuleRowKind::Truncated, QString(), node.instancePath,
                    QCoreApplication::translate("VEdit", "the module tree was truncated at %1 rows")
                        .arg(state.maxRows)));
            }
            break;
        }
        ModuleTreeNode childNode = instanceNode(instance, definition.name, node.instancePath, state);
        const ModuleDefinition *child = state.catalog->find(instance.module);
        if (child == nullptr) {
            ++state.rows;
            childNode.note = QCoreApplication::translate(
                                 "VEdit", "no module definition was catalogued for `%1`")
                                 .arg(instance.module);
        } else if (ancestors.contains(instance.module)) {
            ++state.rows;
            setDefinition(childNode, *child);
            childNode.kind = ModuleRowKind::Cycle;
            childNode.note = QCoreApplication::translate(
                                 "VEdit", "cycle: %1 is already an ancestor of this row — not expanded")
                                 .arg(instance.module);
        } else {
            childNode = buildNode(*child, std::move(childNode), depth + 1, ancestors, state);
        }
        node.children.append(std::move(childNode));
    }
    return node;
}

QVector<ModuleTreeNode> buildElaboratedTree(const ModuleCatalog &catalog,
                                            int maxRows, int maxDepth)
{
    const auto &tree = *catalog.elaborated;
    QVector<QVector<qsizetype>> children(tree.rows.size() + 1);
    for (qsizetype index = 0; index < tree.rows.size(); ++index) {
        children[tree.rows.at(index).parent].append(index + 1);
    }
    int availableRows = maxRows;
    bool truncated = tree.truncated;
    const auto build = [&](const auto &self, qsizetype index, int depth) -> ModuleTreeNode {
        --availableRows;
        const auto &row = tree.rows.at(index - 1);
        ModuleTreeNode node;
        node.moduleName = row.source.module;
        node.instancePath = row.source.path;
        node.isTop = row.parent == 0;
        if (!node.isTop) {
            node.instanceName = row.name;
            node.instanceFile = row.source.file;
            node.instanceLine = row.source.line;
            node.instanceColumn = row.source.column;
        }
        if (const auto *definition = catalog.find(node.moduleName)) {
            setDefinition(node, *definition);
        } else {
            node.note = QCoreApplication::translate(
                "VEdit", "no module definition was catalogued for `%1`").arg(node.moduleName);
        }
        const auto &subtree = children.at(index);
        if (row.depthLimited || (depth >= maxDepth && !subtree.isEmpty())) {
            node.children.append(markerNode(
                ModuleRowKind::DepthLimit, node.moduleName, node.instancePath,
                QCoreApplication::translate("VEdit", "depth limit %1 reached — this module's children are not expanded")
                    .arg(maxDepth)));
            return node;
        }
        for (qsizetype child : subtree) {
            if (availableRows == 0) {
                truncated = true;
                break;
            }
            node.children.append(self(self, child, depth + 1));
        }
        return node;
    };
    QVector<ModuleTreeNode> roots;
    const ModuleDefinition *chosen = catalog.find(catalog.top);
    for (qsizetype root : children.front()) {
        const auto *definition = catalog.find(tree.rows.at(root - 1).source.module);
        if (definition == nullptr || (chosen != nullptr && definition != chosen)) {
            continue;
        }
        if (availableRows == 0) {
            truncated = true;
            break;
        }
        roots.append(build(build, root, 1));
    }
    if (truncated) {
        roots.append(markerNode(ModuleRowKind::Truncated, {}, {},
                                QCoreApplication::translate("VEdit", "the module tree was truncated at %1 rows")
                                    .arg(maxRows)));
    }
    return roots;
}

} // namespace

QVector<ModuleTreeNode> buildModuleTree(const ModuleCatalog &catalog,
                                       const ModuleTreeOptions &options)
{
    QVector<ModuleTreeNode> roots;
    BuildState state;
    state.catalog = &catalog;
    state.maxRows = options.maxRows > 0 ? options.maxRows : kModuleTreeMaxRows;
    state.maxDepth = options.maxDepth > 0 ? options.maxDepth : kModuleTreeMaxDepth;
    if (catalog.elaborated.has_value()) {
        return buildElaboratedTree(catalog, qMin(state.maxRows, kModuleTreeMaxRows),
                                   qMin(state.maxDepth, kModuleTreeMaxDepth));
    }
    for (const ModuleDefinition &module : catalog.modules) {
        for (const ModuleInstance &instance : module.children) {
            if (!instance.module.isEmpty() && !instance.path.isEmpty()) {
                state.instancePathsByModule[instance.module].insert(instance.path);
            }
        }
    }

    // AC-7.1 (batch-20261115): when the user named a top, the tree is THAT
    // module's subtree - the catalog's own `is_top` flags describe the
    // uninstantiated modules of the whole design and must not win over an
    // explicit choice. Auto (empty `top`, or a name the catalog does not define)
    // falls back to `is_top`, which is the historical behaviour.
    if (!catalog.top.isEmpty()) {
        if (const ModuleDefinition *chosen = catalog.find(catalog.top)) {
            roots.append(buildNode(*chosen, rootNode(chosen->name), 1, {}, state));
            return roots;
        }
    }
    for (const ModuleDefinition &module : catalog.modules) {
        if (!module.isTop) {
            continue;
        }
        if (state.rows >= state.maxRows) {
            if (!state.truncated) {
                roots.append(markerNode(ModuleRowKind::Truncated, QString(), QString(),
                                        QCoreApplication::translate(
                                            "VEdit", "the module tree was truncated at %1 rows")
                                            .arg(state.maxRows)));
            }
            break;
        }
        roots.append(buildNode(module, rootNode(module.name), 1, {}, state));
    }
    return roots;
}

int countModuleTreeRows(const QVector<ModuleTreeNode> &roots)
{
    int total = 0;
    const auto visit = [&total](const ModuleTreeNode &node, const auto &self) -> void {
        ++total;
        for (const ModuleTreeNode &child : node.children) {
            self(child, self);
        }
    };
    for (const ModuleTreeNode &root : roots) {
        visit(root, visit);
    }
    return total;
}

QVector<const ModuleTreeNode *> flattenModuleTree(const QVector<ModuleTreeNode> &roots)
{
    QVector<const ModuleTreeNode *> flat;
    const auto visit = [&flat](const ModuleTreeNode &node, const auto &self) -> void {
        flat.append(&node);
        for (const ModuleTreeNode &child : node.children) {
            self(child, self);
        }
    };
    for (const ModuleTreeNode &root : roots) {
        visit(root, visit);
    }
    return flat;
}

} // namespace vedit::workspace::module_tree
