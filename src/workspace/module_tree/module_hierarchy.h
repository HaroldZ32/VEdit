#pragma once

// Pure model behind the module-tree panel (UX batch 2, item 1).
//
// One `ModuleCatalog` becomes a tree of source instantiations. Each selected
// top is a definition row, and each child row represents a site from the parent
// definition. The catalog's definition and dependency indexes stay independent
// of these display occurrences.
//
// There are deliberately NO net/driver/load/chain rows in this model: the user
// ruling for this batch removed them, not hid them. Only three non-module row
// kinds exist and each one is a visible guard marker:
//   * a cycle marker where an instantiation would close a loop,
//   * a depth-limit marker at the 64-level cap,
//   * a truncation marker when the row budget is exhausted.
//
// No Qt widget and no C ABI dependency, so the self-test can check the whole
// decision surface (root set, duplicate parents, cycle, depth cap) without slang.
#include "module_catalog.h"

#include <QString>
#include <QVector>

namespace vedit::workspace::module_tree {

/// Cap the user ruling asks for: a module nested deeper than this is not
/// expanded; the panel shows a marker instead of recursing (and never crashes).
constexpr int kModuleTreeMaxDepth = 64;
/// A second safety bound: a module DAG can fan out exponentially even within the
/// depth cap. The tree stops at this many rows and shows one truncation marker.
constexpr int kModuleTreeMaxRows = 20000;

enum class ModuleRowKind {
    Module,     ///< one module definition occurrence
    Cycle,      ///< an instantiation that would close a cycle (visible marker)
    DepthLimit, ///< the 64-level cap marker
    Truncated,  ///< the row-budget marker
};

/// One row of the module tree.
struct ModuleTreeNode {
    ModuleRowKind kind = ModuleRowKind::Module;
    QString moduleName;
    QString instancePath; ///< hierarchical path under this occurrence's root
    QString instanceName;
    QString instanceFile;
    int instanceLine = -1;   ///< 0-based
    int instanceColumn = -1; ///< 0-based
    QString definitionFile;
    int definitionLine = -1;   ///< 0-based
    int definitionColumn = -1; ///< 0-based
    bool isTop = false;
    /// Human marker/annotation (cycle, depth cap, not catalogued), or empty.
    QString note;
    QVector<ModuleTreeNode> children;
};

struct ModuleTreeOptions {
    int maxDepth = kModuleTreeMaxDepth;
    int maxRows = kModuleTreeMaxRows;
};

/// Builds the selected top (or the catalog's automatic tops), preserving the
/// order of each definition's individual source instantiations.
QVector<ModuleTreeNode> buildModuleTree(const ModuleCatalog &catalog,
                                       const ModuleTreeOptions &options = {});

/// Total rows of a tree (markers included); the test's "row set" helper.
int countModuleTreeRows(const QVector<ModuleTreeNode> &roots);

/// Depth-first list of every node, in display order (markers included).
QVector<const ModuleTreeNode *> flattenModuleTree(const QVector<ModuleTreeNode> &roots);

} // namespace vedit::workspace::module_tree
