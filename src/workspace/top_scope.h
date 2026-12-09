#pragma once

// RM-17: the ONE derived scope, two consumers.
//
// The module tree runs the catalog. With a named TOP that run also yields the
// file set reachable from the top (the Rust `ModuleCatalog.reachable_files`,
// derived from the SAME elaboration that produced the tree). The lint pass and
// the status dots must use THAT set, not a second derivation — otherwise the
// tree could say "12 files outside the top" while the lint analysed 11 or 13.
//
// The two lanes are installed by `src/workspace/integration.cpp` into one
// process but are separate libraries with no link edge between them (adding one
// would create a cycle: the integration target owns both). This header is the
// deliberate seam, header-only so neither lane gains a dependency:
//   * the diagnostics lane installs the sink at install time;
//   * the module tree lane calls `publishTopScope()` whenever a catalog finishes
//     (and with an empty top when the user returns to Auto, which clears the
//     scope and clears the "not analysed" reasons this seam set).
#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>

#include <functional>
#include <utility>

namespace vedit::workspace {

/// `top` empty = Auto (no exclusion); `excluded` = project files that are in
/// the project set but not reachable from `top`.
using TopScopeSink =
    std::function<void(const QString &top, const QStringList &analysed,
                       const QStringList &excluded)>;

namespace detail {
inline QHash<const QObject *, TopScopeSink> &topScopeSinks()
{
    static QHash<const QObject *, TopScopeSink> sinks;
    return sinks;
}
} // namespace detail

/// Both lanes belong to a window. A new window must not take over another
/// window's diagnostic scope, and a closed window must stop receiving callbacks.
inline void setTopScopeSink(QObject &window, TopScopeSink sink)
{
    auto &sinks = detail::topScopeSinks();
    if (!sinks.contains(&window)) {
        QObject::connect(&window, &QObject::destroyed, [](QObject *closed) {
            detail::topScopeSinks().remove(closed);
        });
    }
    sinks.insert(&window, std::move(sink));
}

/// No-op if this window has no diagnostics lane.
inline void publishTopScope(const QObject &window, const QString &top,
                            const QStringList &analysed, const QStringList &excluded)
{
    const auto sink = detail::topScopeSinks().value(&window);
    if (sink) {
        sink(top, analysed, excluded);
    }
}

} // namespace vedit::workspace
