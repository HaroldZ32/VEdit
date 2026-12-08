#pragma once

#include <QCoreApplication>
#include <QDateTime>
#include <QDeadlineTimer>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QMutex>
#include <QMutexLocker>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QCryptographicHash>
#include <QStringList>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QVariantMap>

#include <algorithm>
#include <memory>
#include <optional>

namespace vedit::workspace::diagnostics {

/// A project-wide declaration lookup for Slang's on-demand -y resolution.
/// Primary compilation operands are chosen separately for each active document.
struct ProjectRealtimeScope {
    QStringList files;
    QStringList inheritedDefines;
    QStringList unitFiles; // alternating primary source and private Slang -C file
    QString error;
    QStringList overriddenProjectMacros;
};

struct ProjectRealtimeContext {
    std::shared_ptr<QTemporaryDir> library;
    QHash<QString, qsizetype> order;
    QHash<QString, QStringList> macroProviders;
    QHash<QString, QSet<QString>> sourceMacros;
    QVariantMap catalogOwners;
    QHash<qsizetype, QSet<QString>> catalogModulesBySource;
    QHash<QString, QStringList> fallbackOwners;
    bool independentUnits = false;
    bool cleanIndependentUnits = false;
    bool lookupUnavailable = false;
    bool macroPreparationFailed = false;
    QString libraryMacroError;

    static ProjectRealtimeContext prepare(const QStringList &files, const QVariantMap &moduleOwners,
                                          const QStringList &includeDirs, const QStringList &defines,
                                          const QString &compiler, const QString &root,
                                          bool cleanIndependentUnits = false, bool independentUnits = false,
                                          const ProjectRealtimeContext *macroRetry = nullptr)
    {
        ProjectRealtimeContext context;
        context.cleanIndependentUnits = cleanIndependentUnits;
        context.independentUnits = independentUnits || cleanIndependentUnits;
        if (context.independentUnits) {
            context.catalogOwners = moduleOwners;
            context.primarySources = files;
        }
        context.library = std::make_shared<QTemporaryDir>(
            QDir::temp().filePath(QStringLiteral("vedit-slang-library-XXXXXX")));
        if (!context.library->isValid()) {
            qWarning("diagnostics: cannot create the Slang project library: %s",
                     qPrintable(context.library->errorString()));
            context.library.reset();
            context.lookupUnavailable = true;
        }

        QVariantMap owners = moduleOwners;
        QSet<QString> permitted;
        QStringList macroIncludeSources;
        static const QRegularExpression declaration(
            QStringLiteral(R"(\b(?:package|interface)\s+(?:(?:automatic|static)\s+)?([A-Za-z_][A-Za-z0-9_$]*)\b)"));
        static const QRegularExpression macroDefinition(
            QStringLiteral(R"(`(?:define|undef)\s+([A-Za-z_][A-Za-z0-9_$]*))"));
        static const QRegularExpression aliasName(QStringLiteral(R"(\A[A-Za-z_][A-Za-z0-9_$]*\z)"));
        static const QRegularExpression macroInclude(QStringLiteral(R"(`include\s+`)"));
        for (qsizetype index = 0; index < files.size(); ++index) {
            const QString &path = files.at(index);
            context.order.insert(path, index);
            const QString canonical = QFileInfo(path).canonicalFilePath();
            if (!canonical.isEmpty()) {
                context.order.insert(canonical, index);
            }
            permitted.insert(path);
            if (context.independentUnits) {
                context.macroPrefixSizes.append(context.orderedMacroInputs.size());
            }
            QFile source(path);
            if (!source.open(QIODevice::ReadOnly)) {
                if (context.independentUnits) {
                    context.orderedMacroInputs.append(path);
                }
                continue;
            }
            const QString text = withoutComments(QString::fromUtf8(source.readAll()));
            if (context.independentUnits && mayAffectMacroState(text)) {
                context.orderedMacroInputs.append(path);
            }
            const QString contextText = sourceWithHeaders(text, path, includeDirs);
            auto declarations = declaration.globalMatch(contextText);
            while (declarations.hasNext()) {
                const QString name = declarations.next().captured(1);
                if (!owners.contains(name)) {
                    owners.insert(name, path);
                }
            }
            if (context.independentUnits) {
                for (const QString &name : declaredModules(contextText)) {
                    if (!moduleOwners.contains(name)) {
                        context.fallbackOwners[name].append(path);
                    }
                }
            }
            if (macroInclude.match(contextText).hasMatch()) {
                macroIncludeSources.append(path);
            }
            auto definitions = macroDefinition.globalMatch(contextText);
            QSet<QString> declaredMacros;
            while (definitions.hasNext()) {
                declaredMacros.insert(definitions.next().captured(1));
            }
            for (const QString &name : declaredMacros) {
                context.macroProviders[name].append(path);
            }
            const auto references = referencedMacros(contextText);
            if (!references.isEmpty()) {
                context.sourceMacros.insert(path, references);
            }
        }
        for (auto owner = context.catalogOwners.cbegin(); owner != context.catalogOwners.cend(); ++owner) {
            context.catalogModulesBySource[context.fileOrder(owner.value().toString())].insert(owner.key());
        }
        if (!cleanIndependentUnits) {
            context.discoverComputedMacroProviders(macroIncludeSources, includeDirs, defines, compiler, root);
        }
        if (context.independentUnits && context.library) {
            if (macroRetry) {
                context.computedIncludes = macroRetry->computedIncludes;
            } else {
                context.indexComputedIncludeOwners(files, macroIncludeSources, includeDirs, defines, compiler, root);
            }
            for (auto owner = context.computedIncludes.owners.cbegin(); owner != context.computedIncludes.owners.cend(); ++owner) {
                auto &candidates = context.fallbackOwners[owner.key()];
                candidates.append(owner.value());
                candidates.removeDuplicates();
            }
        }
        if (context.library && context.independentUnits && !cleanIndependentUnits) {
            context.proveOrderedScopes(files, includeDirs, defines, compiler, root);
        }
        if (!context.library) {
            return context;
        }
        const QDir libraryDir(context.library->path());
        QHash<QString, QString> prepared;
        qsizetype attemptedAliases = 0;
        qsizetype skippedAliases = 0;
        for (auto owner = owners.cbegin(); owner != owners.cend(); ++owner) {
            const QString path = owner.value().toString();
            if (!permitted.contains(path) || !aliasName.match(owner.key()).hasMatch()) {
                continue;
            }
            ++attemptedAliases;
            if (!prepared.contains(path)) {
                QString error;
                prepared.insert(path, cleanIndependentUnits && context.macroProviders.isEmpty()
                    ? path : context.librarySource(path, includeDirs, defines, compiler, root, error));
                if (!error.isEmpty()) {
                    if (context.libraryMacroError.isEmpty()) {
                        context.libraryMacroError = error;
                    }
                    context.macroPreparationFailed = true;
                }
            }
            const QString link = libraryDir.filePath(owner.key() + QStringLiteral(".sv"));
            const QString source = prepared.value(path);
            if (source.isEmpty() || !QFile::link(source, link)) {
                ++skippedAliases;
            }
        }
        if (skippedAliases > 0) {
            context.lookupUnavailable = skippedAliases == attemptedAliases;
            qWarning("diagnostics: skipped %lld of %lld Slang project library aliases",
                     static_cast<long long>(skippedAliases), static_cast<long long>(attemptedAliases));
        }
        return context;
    }

    ProjectRealtimeScope scope(QStringList direct, const QString &active, const QString &buffer,
                               const QStringList &includeDirs, const QStringList &defines,
                               const QString &compiler, const QString &root,
                               QStringList requestedModules = {}, const QString &bufferPath = {}) const
    {
        ProjectRealtimeScope scope{std::move(direct), {}, {}, orderedProviderErrors.value(fileOrder(active)), {}};
        if (!scope.error.isEmpty()) {
            return scope;
        }
        const auto finish = [&] {
            if (independentUnits && !requestedModules.isEmpty()) {
                appendFallbacks(scope, active, std::move(requestedModules), includeDirs, defines, compiler, root);
            }
            std::stable_sort(scope.files.begin(), scope.files.end(), [this](const QString &lhs, const QString &rhs) {
                return fileOrder(lhs) < fileOrder(rhs);
            });
        };
        if (independentUnits) {
            prepareDemandedUnits(scope, active, buffer, includeDirs, defines, compiler, root);
            if (scope.error.isEmpty()) {
                finish();
            }
            return scope;
        }
        if (macroProviders.isEmpty()) {
            finish();
            return scope;
        }
        QHash<QString, QString> activeDefinitions;
        if (!keepsIndependentScope(active)) {
            const bool included = !bufferPath.isEmpty() && bufferPath != active;
            const QString activeText = sourceWithHeaders(withoutComments(buffer), included ? bufferPath : active, includeDirs);
            auto activeReferences = referencedMacros(activeText);
            if (included) {
                activeReferences.unite(sourceMacros.value(active));
            }
            activeDefinitions = inheritedMacros(active, activeReferences, includeDirs, defines,
                                                        compiler, root, scope.error);
        }
        scope.inheritedDefines = activeDefinitions.values();
        scope.inheritedDefines.sort();
        if (!scope.error.isEmpty()) {
            return scope;
        }
        const auto explicitNames = macroNames(defines);
        for (const QString &path : scope.files) {
            const qsizetype source = fileOrder(path);
            if (source == fileOrder(active)) {
                continue;
            }
            scope.error = orderedProviderErrors.value(source);
            if (!scope.error.isEmpty()) {
                return scope;
            }
            const auto references = sourceMacros.value(path);
            const bool independent = keepsIndependentScope(path);
            const auto childDefinitions = independent ? QHash<QString, QString>{}
                : inheritedMacros(path, references, includeDirs, defines,
                                                           compiler, root, scope.error);
            if (!scope.error.isEmpty()) {
                return scope;
            }
            QByteArray prelude;
            QStringList orderedReferences = references.values();
            orderedReferences.sort();
            for (const QString &name : orderedReferences) {
                const QString current = activeDefinitions.value(name);
                const QString desired = childDefinitions.value(name);
                if (current == desired || (independent && explicitNames.contains(name))) {
                    continue;
                }
                prelude += "`undef " + name.toUtf8() + '\n';
                if (!desired.isEmpty()) {
                    const qsizetype assignment = desired.indexOf(QLatin1Char('='));
                    prelude += "`define " + desired.left(assignment).toUtf8() + ' '
                        + desired.sliced(assignment + 1).toUtf8() + '\n';
                }
            }
            if (prelude.isEmpty()) {
                continue;
            }
            const QString unit = library ? writeUnit(path, prelude) : QString();
            if (unit.isEmpty()) {
                scope.error = QCoreApplication::translate("VEdit", "Slang could not prepare source-local compilation options");
                return scope;
            }
            scope.unitFiles.append({path, unit});
        }
        finish();
        return scope;
    }

private:
    enum class MacroCapture { Providers, FileDefinitions, Effective };

    struct ComputedIncludeIndex {
        QHash<QString, QByteArray> preludes;
        QHash<QString, QStringList> owners;
    };
    ComputedIncludeIndex computedIncludes;
    QStringList primarySources;
    QStringList orderedMacroInputs;
    QList<qsizetype> macroPrefixSizes;
    QSet<qsizetype> orderedScopeSources;
    QHash<qsizetype, QString> orderedProviderErrors;

    struct FallbackUnit {
        QString source;
        QString filelist;
        QSet<QString> modules;
    };

    static QSet<QString> declaredModules(QString text)
    {
        static const QRegularExpression strings(QStringLiteral(R"sv("(?:\\.|[^"\\])*")sv"));
        static const QRegularExpression declaration(QStringLiteral(
            R"(\b(?:module|macromodule)\s+(?:(?:automatic|static)\s+)?([A-Za-z_][A-Za-z0-9_$]*))"));
        text.replace(strings, QStringLiteral(" "));
        QSet<QString> result;
        auto declarations = declaration.globalMatch(text);
        while (declarations.hasNext()) {
            result.insert(declarations.next().captured(1));
        }
        return result;
    }

    using ModuleBodies = QHash<QString, QByteArray>;

    static ModuleBodies moduleBodies(const QString &text)
    {
        static const QRegularExpression strings(QStringLiteral(R"sv("(?:\\.|[^"\\])*")sv"));
        static const QRegularExpression declaration(QStringLiteral(
            R"(\b(?:module|macromodule)\s+(?:(?:automatic|static)\s+)?([A-Za-z_][A-Za-z0-9_$]*)(?=\s|[;#(]).*?\bendmodule\b)"),
            QRegularExpression::DotMatchesEverythingOption);
        QString masked = text;
        auto quoted = strings.globalMatch(text);
        while (quoted.hasNext()) {
            const auto match = quoted.next();
            masked.replace(match.capturedStart(), match.capturedLength(),
                           QString(match.capturedLength(), u' '));
        }
        ModuleBodies result;
        auto declarations = declaration.globalMatch(masked);
        while (declarations.hasNext()) {
            const auto match = declarations.next();
            const QString name = match.captured(1);
            if (result.contains(name)) {
                result[name].clear();
                continue;
            }
            const auto body = text.mid(match.capturedStart(), match.capturedLength()).toUtf8();
            result.insert(name, QCryptographicHash::hash(body, QCryptographicHash::Sha256));
        }
        return result;
    }

    static std::optional<ModuleBodies> preprocessedModules(const QStringList &operands,
            const QStringList &includeDirs, const QStringList &defines, const QString &compiler,
            const QString &root, QDeadlineTimer deadline)
    {
        if (deadline.hasExpired()) {
            return {};
        }
        QStringList args{QStringLiteral("-E")};
        appendPreprocessorOptions(args, includeDirs, defines);
        args.append(operands);
        QTemporaryFile output(QDir::temp().filePath(QStringLiteral("vedit-slang-preview-XXXXXX")));
        if (!output.open()) {
            return {};
        }
        QProcess process;
        process.setStandardOutputFile(output.fileName());
        process.setStandardErrorFile(QProcess::nullDevice());
        if (!runMacroCompiler(process, args, compiler, root, static_cast<int>(deadline.remainingTime()), false).isEmpty()) {
            return {};
        }
        constexpr qint64 maxPreviewBytes = 4 * 1024 * 1024;
        if (!output.seek(0)) {
            return {};
        }
        const QByteArray text = output.read(maxPreviewBytes + 1);
        if (text.size() > maxPreviewBytes || output.error() != QFileDevice::NoError) {
            return std::nullopt;
        }
        return moduleBodies(withoutComments(QString::fromUtf8(text)));
    }

    void discoverComputedMacroProviders(const QStringList &paths, const QStringList &includeDirs,
                                        const QStringList &defines, const QString &compiler, const QString &root)
    {
        for (const QString &path : paths) {
            QString error;
            auto preceding = macroSources(path, sourceMacros.value(path));
            preceding.append(path);
            const auto definitions = compilerMacros(preceding, includeDirs, defines, compiler, root, error,
                                                    MacroCapture::FileDefinitions);
            macroPreparationFailed |= !error.isEmpty();
            for (auto definition = definitions.cbegin(); definition != definitions.cend(); ++definition) {
                auto &providers = macroProviders[definition.key()];
                if (!providers.contains(path)) {
                    providers.append(path);
                }
            }
        }
    }

    void indexComputedIncludeOwners(const QStringList &files, const QStringList &paths,
                                    const QStringList &includeDirs, const QStringList &defines,
                                    const QString &compiler, const QString &root)
    {
        const QDeadlineTimer deadline(2000);
        auto explicitNames = macroNames(defines).values();
        explicitNames.sort();
        for (const QString &path : paths) {
            if (deadline.hasExpired()) {
                break;
            }
            QByteArray prelude;
            const qsizetype index = order.value(path);
            if (index > 0) {
                // A computed header can reference macros absent from its includer's text.
                // Ask Slang for the original prefix's state instead of guessing these names.
                QString error;
                const auto snapshot = compilerMacros(files.first(index), includeDirs, defines, compiler, root,
                    error, MacroCapture::Effective, static_cast<int>(deadline.remainingTime()));
                if (!error.isEmpty() || deadline.hasExpired()) {
                    continue;
                }
                for (const QString &name : explicitNames) {
                    if (!snapshot.contains(name)) {
                        prelude += "`undef " + name.toUtf8() + '\n';
                    }
                }
                prelude += macroPrelude(snapshot);
            }
            QStringList operands{path};
            if (!prelude.isEmpty()) {
                const QString unit = writeUnit(path, prelude);
                if (unit.isEmpty()) {
                    continue;
                }
                operands = {QStringLiteral("-C"), unit};
            }
            const auto modules = preprocessedModules(operands, includeDirs, defines, compiler, root, deadline);
            if (!modules) {
                continue;
            }
            computedIncludes.preludes.insert(path, prelude);
            for (auto module = modules->cbegin(); module != modules->cend(); ++module) {
                if (!module.value().isEmpty() && !catalogOwners.contains(module.key())) {
                    computedIncludes.owners[module.key()].append(path);
                }
            }
        }
    }

    std::optional<QHash<QString, QString>> preserveDeclarations(const QString &path, const QHash<QString, QString> &macros,
        const QStringList &includeDirs, const QStringList &defines, const QString &compiler,
        const QString &root, QDeadlineTimer deadline) const
    {
        const qsizetype source = fileOrder(path);
        const auto wanted = catalogModulesBySource.value(source);
        if (macros.isEmpty() || wanted.isEmpty()) {
            return macros;
        }
        const auto preview = [&](const QHash<QString, QString> &candidate) -> std::optional<ModuleBodies> {
            if (deadline.hasExpired()) {
                return std::nullopt;
            }
            const QString unit = writeUnit(path, macroPrelude(candidate));
            return unit.isEmpty() ? std::nullopt : preprocessedModules(
                {QStringLiteral("-C"), unit}, includeDirs, defines, compiler, root, deadline);
        };
        const auto preservesOwners = [&](const ModuleBodies &modules) {
            return std::all_of(wanted.cbegin(), wanted.cend(), [&](const QString &name) {
                return !modules.value(name).isEmpty();
            }) && std::none_of(modules.keyBegin(), modules.keyEnd(), [&](const QString &name) {
                const QString owner = catalogOwners.value(name).toString();
                return !owner.isEmpty() && fileOrder(owner) != source;
            });
        };
        const auto ordered = preview(macros);
        if (!ordered) {
            return std::nullopt;
        }
        if (preservesOwners(*ordered)) {
            return macros;
        }
        const auto independent = preprocessedModules({path}, includeDirs, defines, compiler, root, deadline);
        if (!independent || !preservesOwners(*independent)) {
            return std::nullopt;
        }
        const auto isCanonical = [&](const ModuleBodies &modules) {
            if (!preservesOwners(modules)) {
                return false;
            }
            for (auto body = modules.cbegin(); body != modules.cend(); ++body) {
                if (body.value().isEmpty() || (body.value() != independent->value(body.key())
                    && body.value() != ordered->value(body.key()))) {
                    return false;
                }
            }
            return true;
        };
        QStringList names = macros.keys();
        names.sort();
        // First keep related definitions together by dropping just one macro.
        for (const QString &name : names) {
            auto candidate = macros;
            candidate.remove(name);
            if (candidate.isEmpty()) {
                break;
            }
            const auto compiled = preview(candidate);
            if (!compiled) {
                return std::nullopt;
            }
            if (isCanonical(*compiled)) {
                return candidate;
            }
        }
        QHash<QString, QString> accepted;
        const auto accept = [&](auto &&self, qsizetype first, qsizetype count) -> bool {
            auto candidate = accepted;
            for (qsizetype index = first; index < first + count; ++index) {
                const QString &name = names.at(index);
                candidate.insert(name, macros.value(name));
            }
            const auto compiled = preview(candidate);
            if (!compiled) {
                return false;
            }
            if (isCanonical(*compiled)) {
                accepted = std::move(candidate);
                return true;
            }
            const qsizetype half = count / 2;
            return half == 0 || (self(self, first, half) && self(self, first + half, count - half));
        };
        const qsizetype half = names.size() / 2;
        if (half > 0 && (!accept(accept, 0, half) || !accept(accept, half, names.size() - half))) {
            return std::nullopt;
        }
        return accepted;
    }

    static bool mayAffectMacroState(const QString &text)
    {
        if (text.contains(QStringLiteral("/*")) || QStringView{text}.trimmed().endsWith(u'\\')) {
            return true;
        }
        if (!text.contains(u'`')) {
            return false;
        }
        // Keep opaque text and every include, definition or expansion. Only
        // balanced literal conditionals with no other directives are inert.
        if (text.contains(u'"')) {
            return true;
        }
        static const QRegularExpression conditional(QStringLiteral(
            R"(^\s*`(?:(ifdef|ifndef|elsif)\s+[A-Za-z_][A-Za-z0-9_$]*|(else|endif))\s*$)"));
        QList<bool> sawElse;
        for (QStringView line : QStringView{text}.split(u'\n')) {
            if (!line.contains(u'`')) {
                continue;
            }
            const auto match = conditional.matchView(line);
            if (!match.hasMatch()) {
                return true;
            }
            const auto condition = match.capturedView(1);
            const auto directive = match.capturedView(2);
            if (condition == u"ifdef" || condition == u"ifndef") {
                sawElse.append(false);
            } else if (sawElse.isEmpty()) {
                return true;
            } else if (directive == u"endif") {
                sawElse.removeLast();
            } else if (sawElse.constLast()) {
                return true;
            } else if (directive == u"else") {
                sawElse.last() = true;
            }
        }
        return !sawElse.isEmpty();
    }

    std::optional<QHash<QString, QString>> demandedMacros(const QString &path, const QStringList &includeDirs,
        const QStringList &defines, const QString &compiler, const QString &root,
        QString &error, QDeadlineTimer deadline) const
    {
        const qsizetype source = fileOrder(path);
        error = orderedProviderErrors.value(source);
        if (!error.isEmpty()) {
            return std::nullopt;
        }
        if (source >= macroPrefixSizes.size() || macroPrefixSizes.at(source) == 0
            || (cleanIndependentUnits && !catalogModulesBySource.contains(source))) {
            return QHash<QString, QString>{};
        }
        {
            const QMutexLocker guard(&cache->mutex);
            if (const auto found = cache->demandedMacros.constFind(source); found != cache->demandedMacros.cend()) {
                return found.value();
            }
        }
        if (deadline.hasExpired()) {
            return QHash<QString, QString>{};
        }
        bool timedOut = false;
        auto effective = compilerMacros(orderedMacroInputs.first(macroPrefixSizes.at(source)), includeDirs, defines,
            compiler, root, error, MacroCapture::Effective, static_cast<int>(deadline.remainingTime()), &timedOut);
        if (timedOut) {
            error.clear();
            return QHash<QString, QString>{};
        }
        if (!error.isEmpty()) {
            return std::nullopt;
        }
        const auto defaults = projectMacroDefaults(defines);
        for (auto define = defaults.cbegin(); define != defaults.cend(); ++define) {
            const auto value = effective.constFind(define.key());
            if (value == effective.cend()) {
                effective.insert(define.key(), QString{});
            } else if (value.value() == define.value()) {
                effective.remove(define.key());
            }
        }
        const auto macros = preserveDeclarations(path, effective, includeDirs, defines, compiler, root, deadline);
        if (!macros) {
            // Keep the catalog's independent input when an optional preview
            // times out or cannot be inspected. A later analysis may retry it.
            return QHash<QString, QString>{};
        }
        const QMutexLocker guard(&cache->mutex);
        cache->demandedMacros.insert(source, *macros);
        return macros;
    }

    void prepareDemandedUnits(ProjectRealtimeScope &scope, const QString &active, const QString &buffer,
        const QStringList &includeDirs, const QStringList &defines, const QString &compiler, const QString &root) const
    {
        const QDeadlineTimer deadline(2000);
        const auto failure = QCoreApplication::translate("VEdit", "Slang could not prepare source-local compilation options");
        const auto needsMacros = [&](const QString &path) {
            const qsizetype source = fileOrder(path);
            return source < primarySources.size() && (!sourceMacros.value(primarySources.at(source)).isEmpty()
                || (path == active && buffer.contains(u'`')));
        };
        const auto inspect = [&](const QString &path) {
            return demandedMacros(path, includeDirs, defines, compiler, root, scope.error, deadline);
        };
        QHash<QString, QString> focusedMacros;
        if (needsMacros(active)) {
            auto verified = inspect(active);
            if (!verified) {
                return;
            }
            focusedMacros = std::move(*verified);
        }
        const auto defaults = projectMacroDefaults(defines);
        // Slang's focused-buffer parse takes the build-wide defines. Restore
        // each other unit's own state so those defaults apply only to the editor buffer.
        for (auto macro = focusedMacros.cbegin(); macro != focusedMacros.cend(); ++macro) {
            if (!macro.value().isEmpty()) {
                scope.inheritedDefines.append(macro.value());
            }
            if (defaults.contains(macro.key())) {
                scope.overriddenProjectMacros.append(macro.key());
            }
        }
        scope.inheritedDefines.sort();
        scope.overriddenProjectMacros.sort();
        for (const QString &path : scope.files) {
            if (fileOrder(path) == fileOrder(active) || !needsMacros(path)) {
                continue;
            }
            auto macros = inspect(path);
            if (!macros) {
                return;
            }
            for (auto focused = focusedMacros.cbegin(); focused != focusedMacros.cend(); ++focused) {
                if (!macros->contains(focused.key())) {
                    macros->insert(focused.key(), defaults.value(focused.key()));
                }
            }
            if (!macros->isEmpty()) {
                const QString unit = library ? writeUnit(path, macroPrelude(*macros)) : QString();
                if (unit.isEmpty()) {
                    scope.error = failure;
                    return;
                }
                scope.unitFiles.append({path, unit});
            }
        }
    }

    bool keepsIndependentScope(const QString &path) const
    {
        const qsizetype source = fileOrder(path);
        const bool cataloguedIndependent = independentUnits && catalogModulesBySource.contains(source);
        return cleanIndependentUnits || (cataloguedIndependent && !orderedScopeSources.contains(source));
    }

    // An ordered macro snapshot can override the chosen independent unit only
    // after Slang's preprocessor shows every catalogued declaration survives.
    void proveOrderedScopes(const QStringList &files, const QStringList &includeDirs,
                                   const QStringList &defines, const QString &compiler, const QString &root)
    {
        const QDeadlineTimer deadline(2000);
        for (const QString &path : files) {
            if (deadline.hasExpired()) {
                break;
            }
            const qsizetype source = fileOrder(path);
            const auto wanted = catalogModulesBySource.constFind(source);
            if (wanted == catalogModulesBySource.cend()) {
                continue;
            }
            QString error;
            bool timedOut = false;
            const auto inherited = inheritedMacros(path, sourceMacros.value(path), includeDirs, defines,
                compiler, root, error, static_cast<int>(deadline.remainingTime()), &timedOut);
            if (!error.isEmpty() && !timedOut && !deadline.hasExpired()) {
                orderedProviderErrors.insert(source, error);
                macroPreparationFailed = true;
            }
            if (inherited.isEmpty() || !error.isEmpty() || deadline.hasExpired()) {
                continue;
            }
            const QString unit = writeUnit(path, macroPrelude(inherited));
            if (unit.isEmpty()) {
                continue;
            }
            const auto ordered = preprocessedModules({QStringLiteral("-C"), unit}, includeDirs, defines,
                                                       compiler, root, deadline);
            if (ordered && std::all_of(wanted->cbegin(), wanted->cend(), [&](const QString &name) {
                return !ordered->value(name).isEmpty();
            })) {
                orderedScopeSources.insert(source);
            }
        }
    }

    std::optional<FallbackUnit> probeFallback(const QString &name, const QString &path, const QByteArray &reset,
                                               const QStringList &includeDirs, const QStringList &defines,
                                               const QString &compiler, const QString &root,
                                               QDeadlineTimer deadline, bool &complete) const
    {
        complete = false;
        const qsizetype source = fileOrder(path);
        const auto compatible = [&](const ModuleBodies &modules) {
            if (modules.value(name).isEmpty()) {
                return false;
            }
            for (auto module = modules.cbegin(); module != modules.cend(); ++module) {
                const QString owner = catalogOwners.value(module.key()).toString();
                if (module.value().isEmpty() || (!owner.isEmpty() && fileOrder(owner) != source)) {
                    return false;
                }
            }
            return true;
        };
        const auto makeUnit = [&](const ModuleBodies &modules, const QByteArray &prelude) -> std::optional<FallbackUnit> {
            const QString filelist = prelude.isEmpty() || !library ? QString() : writeUnit(path, prelude);
            complete = prelude.isEmpty() || !filelist.isEmpty();
            if (!complete) {
                return std::nullopt;
            }
            const auto names = modules.keys();
            return FallbackUnit{path, filelist, QSet<QString>(names.cbegin(), names.cend())};
        };
        const auto independent = preprocessedModules({path}, includeDirs, defines, compiler, root, deadline);
        if (independent && compatible(*independent)) {
            return makeUnit(*independent, reset);
        }
        if (!library || deadline.hasExpired()) {
            return std::nullopt;
        }
        QString error;
        const QByteArray prelude = orderedPrelude(path, includeDirs, defines, compiler, root, error, deadline);
        if (!error.isEmpty() || deadline.hasExpired()) {
            return std::nullopt;
        }
        if (prelude.isEmpty()) {
            complete = independent.has_value();
            return std::nullopt;
        }
        const QString unit = writeUnit(path, reset + prelude);
        if (unit.isEmpty()) {
            return std::nullopt;
        }
        const auto ordered = preprocessedModules({QStringLiteral("-C"), unit}, includeDirs, defines, compiler, root, deadline);
        if (!ordered) {
            return std::nullopt;
        }
        complete = true;
        if (!compatible(*ordered)) {
            return std::nullopt;
        }
        // A mode change in a shared owner is safe only when every catalogued
        // module keeps its actual preprocessed body, not merely its name.
        for (const QString &known : catalogModulesBySource.value(source)) {
            if (!independent || independent->value(known).isEmpty()
                || ordered->value(known) != independent->value(known)) {
                return std::nullopt;
            }
        }
        const auto names = ordered->keys();
        return FallbackUnit{path, unit, QSet<QString>(names.cbegin(), names.cend())};
    }

    std::optional<FallbackUnit> findFallback(const QString &name, const QStringList &paths, const QByteArray &reset,
                                             const QStringList &includeDirs, const QStringList &defines,
                                             const QString &compiler, const QString &root, QDeadlineTimer deadline) const
    {
        QString key = name + u'\0' + QString::fromUtf8(reset);
        for (const QString &path : paths) {
            const QFileInfo file(path);
            key += u'\0' + path + u'\0' + QString::number(file.lastModified().toMSecsSinceEpoch())
                + u':' + QString::number(file.size());
        }
        {
            const QMutexLocker guard(&cache->mutex);
            const auto cached = cache->fallbacks.constFind(key);
            if (cached != cache->fallbacks.cend()) {
                return cached.value();
            }
        }
        std::optional<FallbackUnit> selected;
        for (const QString &path : paths) {
            bool complete = false;
            auto candidate = probeFallback(name, path, reset, includeDirs, defines, compiler, root, deadline, complete);
            if (!complete) {
                return std::nullopt;
            }
            if (candidate && selected) {
                selected.reset();
                break;
            }
            if (candidate) {
                selected = std::move(candidate);
            }
        }
        const QMutexLocker guard(&cache->mutex);
        if (cache->fallbacks.size() >= 128) {
            cache->fallbacks.clear();
        }
        if (!deadline.hasExpired()) {
            cache->fallbacks.insert(key, selected);
        }
        return selected;
    }

    void appendFallbacks(ProjectRealtimeScope &scope, const QString &active, QStringList names,
                         const QStringList &includeDirs, const QStringList &defines,
                         const QString &compiler, const QString &root) const
    {
        const QDeadlineTimer deadline(2000);
        const auto explicitDefinitions = projectMacroDefaults(defines);
        QHash<QString, QString> projectResets;
        for (const QString &name : scope.overriddenProjectMacros) {
            projectResets.insert(name, explicitDefinitions.value(name));
        }
        QByteArray reset = macroPrelude(projectResets);
        for (const QString &define : scope.inheritedDefines) {
            const QString name = define.section(QLatin1Char('='), 0, 0).section(QLatin1Char('('), 0, 0);
            if (!explicitDefinitions.contains(name)) {
                reset += "`undef " + name.toUtf8() + '\n';
            }
        }
        names.sort();
        QSet<QString> recoveredModules;
        QSet<qsizetype> recoveredSources;
        QHash<qsizetype, QString> compiledSources;
        for (const QString &path : scope.files) {
            compiledSources.insert(fileOrder(path), path);
        }
        for (const QString &name : names) {
            if (deadline.hasExpired()) {
                break;
            }
            const QStringList paths = fallbackOwners.value(name);
            if (paths.isEmpty() || recoveredModules.contains(name)) {
                continue;
            }
            const auto candidate = findFallback(name, paths, reset, includeDirs, defines, compiler, root, deadline);
            if (!candidate || candidate->modules.intersects(recoveredModules)) {
                continue;
            }
            const qsizetype source = fileOrder(candidate->source);
            if (source == fileOrder(active) || recoveredSources.contains(source)) {
                continue;
            }
            QString operand = compiledSources.value(source);
            if (operand.isEmpty()) {
                operand = candidate->source;
                scope.files.append(operand);
                compiledSources.insert(source, operand);
            }
            recoveredSources.insert(source);
            recoveredModules.unite(candidate->modules);
            if (!candidate->filelist.isEmpty()) {
                const qsizetype existing = scope.unitFiles.indexOf(operand);
                if (existing >= 0) {
                    scope.unitFiles[existing + 1] = candidate->filelist;
                } else {
                    scope.unitFiles.append({operand, candidate->filelist});
                }
            }
        }
    }

    static QHash<QString, QString> projectMacroDefaults(const QStringList &defines)
    {
        QHash<QString, QString> defaults;
        for (const QString &define : defines) {
            const QString name = define.section(u'=', 0, 0).section(u'(', 0, 0);
            defaults.insert(name, define.contains(u'=') ? define : define + QStringLiteral("=1"));
        }
        return defaults;
    }

    static QSet<QString> macroNames(const QStringList &defines)
    {
        QSet<QString> names;
        for (const QString &define : defines) {
            names.insert(define.section(QLatin1Char('='), 0, 0).section(QLatin1Char('('), 0, 0));
        }
        return names;
    }

    QStringList macroSources(const QString &path, const QSet<QString> &references) const
    {
        QSet<QString> seen{path};
        QStringList providers;
        auto addProviders = [&](const QSet<QString> &references, qsizetype before) {
            for (const QString &name : references) {
                const auto entries = macroProviders.constFind(name);
                if (entries == macroProviders.cend()) {
                    continue;
                }
                for (const QString &provider : entries.value()) {
                    if (fileOrder(provider) < before && !seen.contains(provider)) {
                        seen.insert(provider);
                        providers.append(provider);
                    }
                }
            }
        };
        addProviders(references, fileOrder(path));
        for (qsizetype index = 0; index < providers.size(); ++index) {
            const QString source = providers.at(index);
            addProviders(sourceMacros.value(source), fileOrder(source));
        }
        std::stable_sort(providers.begin(), providers.end(), [this](const QString &lhs, const QString &rhs) {
            return fileOrder(lhs) < fileOrder(rhs);
        });
        return providers;
    }

    QHash<QString, QString> inheritedMacros(const QString &path, const QSet<QString> &references,
                                             const QStringList &includeDirs, const QStringList &defines,
                                             const QString &compiler, const QString &root,
                                             QString &error, int timeoutMs = 30000, bool *timedOut = nullptr) const
    {
        const auto providers = macroSources(path, references);
        if (providers.isEmpty()) {
            return {};
        }
        auto snapshots = compilerMacros(providers, includeDirs, defines, compiler, root, error,
                                        MacroCapture::Providers, timeoutMs, timedOut);
        snapshots.removeIf([&references](const QHash<QString, QString>::iterator entry) {
            return !references.contains(entry.key());
        });
        return snapshots;
    }

    QByteArray orderedPrelude(const QString &path, const QStringList &includeDirs, const QStringList &defines,
                               const QString &compiler, const QString &root, QString &error,
                               QDeadlineTimer deadline) const
    {
        if (const auto cached = computedIncludes.preludes.constFind(path); cached != computedIncludes.preludes.cend()) {
            return cached.value();
        }
        return macroPrelude(inheritedMacros(path, sourceMacros.value(path), includeDirs, defines, compiler, root,
                                            error, static_cast<int>(deadline.remainingTime())));
    }

    QString librarySource(const QString &path, const QStringList &includeDirs, const QStringList &defines,
                          const QString &compiler, const QString &root, QString &error) const
    {
        error = orderedProviderErrors.value(fileOrder(path));
        if (!error.isEmpty()) {
            return {};
        }
        const auto references = sourceMacros.value(path);
        QHash<QString, QString> snapshot;
        if (!keepsIndependentScope(path)) {
            snapshot = inheritedMacros(path, references, includeDirs, defines, compiler, root, error);
            if (!error.isEmpty()) {
                return {};
            }
        }
        if (independentUnits) {
            const auto defaults = projectMacroDefaults(defines);
            for (const QString &name : references) {
                if (!snapshot.contains(name) && (macroProviders.contains(name) || defaults.contains(name))) {
                    snapshot.insert(name, defaults.value(name));
                }
            }
        }
        QByteArray text = macroPrelude(snapshot);
        if (text.isEmpty()) {
            return path;
        }
        if (path.contains(QLatin1Char('\n')) || path.contains(QLatin1Char('\r'))
            || path.contains(QLatin1Char('"')) || path.contains(QLatin1Char('\\'))) {
            return {};
        }
        text += "`include \"" + path.toUtf8() + "\"\n";
        const QByteArray key = QCryptographicHash::hash(text, QCryptographicHash::Sha256).toHex();
        const QString wrapper = QDir(library->path()).filePath(QStringLiteral("source-")
            + QString::fromLatin1(key) + QStringLiteral(".svh"));
        QSaveFile file(wrapper);
        if (!file.open(QIODevice::WriteOnly) || file.write(text) != text.size() || !file.commit()) {
            return {};
        }
        return wrapper;
    }

    static QByteArray macroPrelude(const QHash<QString, QString> &snapshot)
    {
        QByteArray text;
        QStringList names = snapshot.keys();
        names.sort();
        for (const QString &name : names) {
            const QString definition = snapshot.value(name);
            text += "`undef " + name.toUtf8() + '\n';
            if (definition.isEmpty()) {
                continue;
            }
            const qsizetype assignment = definition.indexOf(QLatin1Char('='));
            text += "`define " + definition.left(assignment).toUtf8() + ' '
                + definition.sliced(assignment + 1).toUtf8() + '\n';
        }
        return text;
    }

    QString writeUnit(const QString &path, const QByteArray &prelude) const
    {
        const QByteArray key = QCryptographicHash::hash(path.toUtf8() + '\n' + prelude,
                                                        QCryptographicHash::Sha256).toHex();
        const QString base = QDir(library->path()).filePath(QStringLiteral("context-") + QString::fromLatin1(key));
        const QString header = base + QStringLiteral(".svh");
        const QString unit = base + QStringLiteral(".f");
        const QMutexLocker guard(&cache->mutex);
        if (QFileInfo::exists(unit)) {
            return unit;
        }
        const auto quoted = [](QString value) {
            return QStringLiteral("\"") + value.replace(QLatin1Char('\\'), QStringLiteral("\\\\"))
                .replace(QLatin1Char('"'), QStringLiteral("\\\"")) + QStringLiteral("\"\n");
        };
        const auto write = [](const QString &file, const QByteArray &contents) {
            QSaveFile output(file);
            return output.open(QIODevice::WriteOnly) && output.write(contents) == contents.size()
                && output.commit();
        };
        if (path.contains(QLatin1Char('\n')) || path.contains(QLatin1Char('\r'))
            || !write(header, prelude) || !write(unit, (quoted(header) + quoted(path)).toUtf8())) {
            return {};
        }
        return unit;
    }

    struct MacroCache {
        QMutex mutex;
        QHash<QString, QHash<QString, QString>> definitions;
        QHash<qsizetype, QHash<QString, QString>> demandedMacros;
        QHash<QString, std::optional<FallbackUnit>> fallbacks;
    };
    std::shared_ptr<MacroCache> cache = std::make_shared<MacroCache>();

    static bool writeMacroOptions(QTemporaryFile &file, const QStringList &args)
    {
        if (!file.open()) {
            return false;
        }
        for (const QString &argument : args) {
            // Slang expands variables in double quotes. Match the trace command file's literal quoting.
            QByteArray quoted = QFile::encodeName(argument);
            quoted.replace("'", "'\\''");
            quoted.prepend('\'');
            quoted.append("'\n");
            if (file.write(quoted) != quoted.size()) {
                return false;
            }
        }
        if (!file.flush()) {
            return false;
        }
        file.close();
        return true;
    }

    static QString runMacroCompiler(QProcess &process, const QStringList &args,
                                    const QString &compiler, const QString &root, int timeoutMs,
                                    bool readDetails = true, bool *timedOut = nullptr)
    {
        auto directory = QDir::temp();
        // Slang also interprets the -f operand itself as a comma-separated list of globs.
        static const QRegularExpression pattern(QStringLiteral(R"([,*?\[\]])"));
        if (directory.path().contains(pattern)) {
            directory = QDir(QStringLiteral("/tmp"));
        }
        QTemporaryFile options(directory.filePath(QStringLiteral("vedit-slang-macros-XXXXXX.f")));
        if (!writeMacroOptions(options, args)) {
            return QCoreApplication::translate("VEdit", "Could not write the Slang command file: %1")
                .arg(options.errorString());
        }

        // Like the other Slang launchers, use the host loader and locale for the CLI.
        auto environment = QProcessEnvironment::systemEnvironment();
        environment.remove(QStringLiteral("LD_LIBRARY_PATH"));
        environment.remove(QStringLiteral("LOCPATH"));
        process.setProcessEnvironment(environment);
        process.setWorkingDirectory(root);
        process.start(compiler, {QStringLiteral("-f"), options.fileName()});
        if (!process.waitForFinished(timeoutMs)) {
            const auto error = process.error();
            if (timedOut) {
                *timedOut = error == QProcess::Timedout;
            }
            const QString detail = process.errorString();
            if (process.state() != QProcess::NotRunning) {
                process.kill();
                process.waitForFinished(1000);
            }
            return error == QProcess::Timedout
                ? QCoreApplication::translate("VEdit", "Slang timed out after %1 seconds").arg(timeoutMs / 1000)
                : detail;
        }
        if (process.exitStatus() != QProcess::NormalExit) {
            return process.errorString();
        }
        if (process.exitCode() != 0) {
            const QString status = QCoreApplication::translate("VEdit", "Slang exited with code %1")
                .arg(process.exitCode());
            if (!readDetails) {
                return status;
            }
            constexpr qsizetype detailBytes = 512;
            const QByteArray stderrBytes = process.readAllStandardError();
            QString detail = QString::fromLocal8Bit(stderrBytes.left(detailBytes)).simplified();
            if (stderrBytes.size() > detailBytes) {
                detail += QChar(u'…');
            }
            return detail.isEmpty() ? status : QStringLiteral("%1 (%2)").arg(status, detail);
        }
        return {};
    }

    static void appendPreprocessorOptions(QStringList &args, const QStringList &includeDirs,
                                         const QStringList &defines)
    {
        for (const QString &dir : includeDirs) {
            args.append(QStringLiteral("-I") + dir);
        }
        for (const QString &define : defines) {
            args.append(QStringLiteral("-D") + define);
        }
    }

    QHash<QString, QString> compilerMacros(const QStringList &providers, const QStringList &includeDirs,
                                           const QStringList &defines, const QString &compiler,
                                           const QString &root, QString &error, MacroCapture capture,
                                           int timeoutMs = 30000, bool *timedOut = nullptr) const
    {
        QStringList args{QStringLiteral("--single-unit"), QStringLiteral("--macros-only")};
        const bool grouped = capture != MacroCapture::Providers;
        if (grouped) {
            args.append(QStringLiteral("--group-macros-by-file"));
        }
        appendPreprocessorOptions(args, includeDirs, defines);
        args.append(providers);
        const QChar separator(u'\0');
        const QString key = QString::number(static_cast<int>(capture)) + separator
            + compiler + separator + root + separator + args.join(separator);
        {
            const QMutexLocker guard(&cache->mutex);
            const auto found = cache->definitions.constFind(key);
            if (found != cache->definitions.cend()) {
                return found.value();
            }
        }
        QProcess process;
        const QString failure = runMacroCompiler(process, args, compiler, root, timeoutMs, true, timedOut);
        if (!failure.isEmpty()) {
            error = QCoreApplication::translate("VEdit", "Slang could not read the ordered macro providers: %1")
                .arg(failure);
            return {};
        }
        static const QRegularExpression value(
            QStringLiteral(R"(^([A-Za-z_][A-Za-z0-9_$]*)(\([^\r\n]*?\))?(?:[ \t]+(.*))?$)"));
        QHash<QString, QString> result;
        bool fromFile = false;
        for (const QString &line : QString::fromUtf8(process.readAllStandardOutput()).split(QLatin1Char('\n'))) {
            if (grouped && line.startsWith(QStringLiteral("//"))) {
                fromFile = line != QStringLiteral("//:")
                    && (capture == MacroCapture::Effective || line != QStringLiteral("//<command-line>:"));
                continue;
            }
            const auto definition = value.match(line);
            if (definition.hasMatch() && (grouped ? fromFile : macroProviders.contains(definition.captured(1)))) {
                result.insert(definition.captured(1), definition.captured(1) + definition.captured(2)
                              + QLatin1Char('=') + definition.captured(3));
            }
        }
        {
            const QMutexLocker guard(&cache->mutex);
            if (cache->definitions.size() >= 64) {
                cache->definitions.clear();
            }
            cache->definitions.insert(key, result);
        }
        return result;
    }

    static QString withoutComments(QString text)
    {
        static const QRegularExpression comments(QStringLiteral(R"sv(("(?:\\.|[^"\\])*")|//[^\r\n]*|/\*[\s\S]*?\*/)sv"));
        return text.replace(comments, QStringLiteral("\\1"));
    }

    static QString sourceWithHeaders(const QString &source, const QString &path,
                                     const QStringList &includeDirs)
    {
        static const QRegularExpression include(QStringLiteral(R"sv(`include\s+"([^"\r\n]+)")sv"));
        QString context = source;
        QList<std::pair<QString, QString>> inputs{{path, source}};
        QSet<QString> seen{QFileInfo(path).canonicalFilePath()};
        for (qsizetype index = 0; index < inputs.size(); ++index) {
            const auto input = inputs.at(index);
            auto matches = include.globalMatch(input.second);
            const QStringList roots = QStringList{QFileInfo(input.first).absolutePath()} + includeDirs;
            while (matches.hasNext()) {
                const QString name = matches.next().captured(1);
                for (const QString &root : roots) {
                    QFile header(QDir(root).absoluteFilePath(name));
                    if (!header.open(QIODevice::ReadOnly)) {
                        continue;
                    }
                    const QString resolved = QFileInfo(header).canonicalFilePath();
                    if (!seen.contains(resolved)) {
                        seen.insert(resolved);
                        const QString text = withoutComments(QString::fromUtf8(header.readAll()));
                        context.append(QLatin1Char('\n'));
                        context.append(text);
                        inputs.append({resolved, text});
                    }
                    break;
                }
            }
        }
        return context;
    }
    static QSet<QString> referencedMacros(const QString &text)
    {
        static const QRegularExpression reference(
            QStringLiteral(R"(`(?:(?:ifdef|ifndef|elsif)\s+)?([A-Za-z_][A-Za-z0-9_$]*))"));
        QSet<QString> names;
        auto matches = reference.globalMatch(text);
        while (matches.hasNext()) {
            names.insert(matches.next().captured(1));
        }
        return names;
    }

    qsizetype fileOrder(const QString &path) const
    {
        if (const auto found = order.constFind(path); found != order.cend()) {
            return found.value();
        }
        return order.value(QFileInfo(path).canonicalFilePath(), order.size());
    }
};

} // namespace vedit::workspace::diagnostics
