#pragma once

#include <QCoreApplication>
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
};

struct ProjectRealtimeContext {
    std::shared_ptr<QTemporaryDir> library;
    QHash<QString, qsizetype> order;
    QHash<QString, QStringList> macroProviders;
    QHash<QString, QSet<QString>> sourceMacros;
    QVariantMap catalogOwners;
    QSet<qsizetype> catalogSources;
    QHash<QString, QString> fallbackOwners;
    bool cleanIndependentUnits = false;
    bool lookupUnavailable = false;
    bool macroPreparationFailed = false;
    QString libraryMacroError;

    static ProjectRealtimeContext prepare(const QStringList &files, const QVariantMap &moduleOwners,
                                          const QStringList &includeDirs, const QStringList &defines,
                                          const QString &compiler, const QString &root,
                                          bool cleanIndependentUnits = false)
    {
        ProjectRealtimeContext context;
        context.cleanIndependentUnits = cleanIndependentUnits;
        if (cleanIndependentUnits) {
            context.catalogOwners = moduleOwners;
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
            QFile source(path);
            if (!source.open(QIODevice::ReadOnly)) {
                continue;
            }
            const QString text = withoutComments(QString::fromUtf8(source.readAll()));
            const QString contextText = sourceWithHeaders(text, path, includeDirs);
            auto declarations = declaration.globalMatch(contextText);
            while (declarations.hasNext()) {
                const QString name = declarations.next().captured(1);
                if (!owners.contains(name)) {
                    owners.insert(name, path);
                }
            }
            if (cleanIndependentUnits) {
                for (const QString &name : declaredModules(contextText)) {
                    if (moduleOwners.contains(name)) {
                        continue;
                    }
                    auto owner = context.fallbackOwners.find(name);
                    if (owner == context.fallbackOwners.end()) {
                        context.fallbackOwners.insert(name, path);
                    } else if (owner.value() != path) {
                        owner.value().clear();
                    }
                }
            } else if (macroInclude.match(contextText).hasMatch()) {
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
            context.catalogSources.insert(context.fileOrder(owner.value().toString()));
        }
        for (const QString &path : macroIncludeSources) {
            QString error;
            auto preceding = context.macroSources(path, context.sourceMacros.value(path));
            preceding.append(path);
            const auto definitions = context.compilerMacros(preceding, includeDirs, defines,
                                                             compiler, root, error, true);
            context.macroPreparationFailed |= !error.isEmpty();
            for (auto definition = definitions.cbegin(); definition != definitions.cend(); ++definition) {
                auto &providers = context.macroProviders[definition.key()];
                if (!providers.contains(path)) {
                    providers.append(path);
                }
            }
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
                prepared.insert(path, cleanIndependentUnits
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
                               QStringList references = {}) const
    {
        ProjectRealtimeScope scope{std::move(direct), {}, {}, {}};
        if (cleanIndependentUnits && !references.isEmpty()) {
            appendFallbacks(scope, std::move(references), includeDirs, defines, compiler, root);
        }
        std::stable_sort(scope.files.begin(), scope.files.end(), [this](const QString &lhs, const QString &rhs) {
            return fileOrder(lhs) < fileOrder(rhs);
        });
        if (cleanIndependentUnits || macroProviders.isEmpty()) {
            return scope;
        }
        const QString activeText = sourceWithHeaders(withoutComments(buffer), active, includeDirs);
        const auto activeReferences = referencedMacros(activeText);
        const auto activeDefinitions = inheritedMacros(active, activeReferences, includeDirs, defines,
                                                        compiler, root, scope.error);
        scope.inheritedDefines = activeDefinitions.values();
        scope.inheritedDefines.sort();
        if (!scope.error.isEmpty()) {
            return scope;
        }
        for (const QString &path : scope.files) {
            if (path == active) {
                continue;
            }
            const auto references = sourceMacros.value(path);
            const auto childDefinitions = inheritedMacros(path, references, includeDirs, defines,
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
                if (current == desired) {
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
        return scope;
    }

private:
    struct FallbackUnit {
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

    static QSet<QString> preprocessedModules(const QStringList &operands, const QStringList &includeDirs,
                                             const QStringList &defines, const QString &compiler,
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
        if (!runMacroCompiler(process, args, compiler, root, static_cast<int>(deadline.remainingTime())).isEmpty()) {
            return {};
        }
        constexpr qint64 maxPreviewBytes = 4 * 1024 * 1024;
        if (!output.seek(0)) {
            return {};
        }
        const QByteArray text = output.read(maxPreviewBytes + 1);
        return text.size() > maxPreviewBytes ? QSet<QString>{}
            : declaredModules(withoutComments(QString::fromUtf8(text)));
    }

    std::optional<FallbackUnit> probeFallback(const QString &name, const QString &path,
                                               const QStringList &includeDirs, const QStringList &defines,
                                               const QString &compiler, const QString &root,
                                               QDeadlineTimer deadline) const
    {
        const auto compatible = [&](const QSet<QString> &modules) {
            return modules.contains(name) && std::none_of(modules.cbegin(), modules.cend(), [&](const QString &module) {
                const QString owner = catalogOwners.value(module).toString();
                return !owner.isEmpty() && fileOrder(owner) != fileOrder(path);
            });
        };
        auto independent = preprocessedModules({path}, includeDirs, defines, compiler, root, deadline);
        if (compatible(independent)) {
            return FallbackUnit{{}, std::move(independent)};
        }
        if (!library || catalogSources.contains(fileOrder(path)) || deadline.hasExpired()) {
            return std::nullopt;
        }
        const auto references = sourceMacros.value(path);
        const auto providers = macroSources(path, references);
        constexpr qsizetype maxProviders = 64;
        if (providers.isEmpty() || providers.size() > maxProviders) {
            return std::nullopt;
        }
        QString error;
        auto snapshot = compilerMacros(providers, includeDirs, defines, compiler, root, error,
                                       false, static_cast<int>(deadline.remainingTime()));
        snapshot.removeIf([&references](const QHash<QString, QString>::iterator entry) {
            return !references.contains(entry.key());
        });
        if (snapshot.isEmpty() || deadline.hasExpired()) {
            return std::nullopt;
        }
        const QString unit = writeUnit(path, macroPrelude(snapshot));
        if (unit.isEmpty()) {
            return std::nullopt;
        }
        auto ordered = preprocessedModules({QStringLiteral("-C"), unit}, includeDirs, defines, compiler, root, deadline);
        if (!compatible(ordered)) {
            return std::nullopt;
        }
        return FallbackUnit{unit, std::move(ordered)};
    }

    void appendFallbacks(ProjectRealtimeScope &scope, QStringList names, const QStringList &includeDirs,
                         const QStringList &defines, const QString &compiler, const QString &root) const
    {
        // Recovery is scoped to referenced names with one imported owner. Each
        // edit has a shared preview deadline and a small cap on added owners.
        constexpr int maxOwners = 8;
        const QDeadlineTimer deadline(2000);
        names.sort();
        QSet<QString> recoveredModules;
        QSet<qsizetype> compiledSources;
        for (const QString &path : scope.files) {
            compiledSources.insert(fileOrder(path));
        }
        int considered = 0;
        for (const QString &name : names) {
            const QString path = fallbackOwners.value(name);
            if (path.isEmpty()) {
                continue;
            }
            const qsizetype source = fileOrder(path);
            if (compiledSources.contains(source)) {
                continue;
            }
            if (++considered > maxOwners || deadline.hasExpired()) {
                break;
            }
            std::optional<FallbackUnit> candidate;
            {
                QMutexLocker guard(&cache->mutex);
                const auto cached = cache->fallbacks.constFind(name);
                if (cached != cache->fallbacks.cend()) {
                    candidate = cached.value();
                } else {
                    guard.unlock();
                    candidate = probeFallback(name, path, includeDirs, defines, compiler, root, deadline);
                    guard.relock();
                    if (cache->fallbacks.size() >= 128) {
                        cache->fallbacks.clear();
                    }
                    if (!deadline.hasExpired()) {
                        cache->fallbacks.insert(name, candidate);
                    }
                }
            }
            if (!candidate || candidate->modules.intersects(recoveredModules)) {
                continue;
            }
            scope.files.append(path);
            compiledSources.insert(source);
            recoveredModules.unite(candidate->modules);
            if (!candidate->filelist.isEmpty()) {
                scope.unitFiles.append({path, candidate->filelist});
            }
        }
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
                                             QString &error) const
    {
        const auto providers = macroSources(path, references);
        if (providers.isEmpty()) {
            return {};
        }
        auto snapshots = compilerMacros(providers, includeDirs, defines, compiler, root, error);
        snapshots.removeIf([&references](const QHash<QString, QString>::iterator entry) {
            return !references.contains(entry.key());
        });
        return snapshots;
    }

    QString librarySource(const QString &path, const QStringList &includeDirs, const QStringList &defines,
                          const QString &compiler, const QString &root, QString &error) const
    {
        const auto snapshot = inheritedMacros(path, sourceMacros.value(path), includeDirs, defines,
                                               compiler, root, error);
        if (!error.isEmpty()) {
            return {};
        }
        if (snapshot.isEmpty()) {
            return path;
        }
        if (path.contains(QLatin1Char('\n')) || path.contains(QLatin1Char('\r'))
            || path.contains(QLatin1Char('"')) || path.contains(QLatin1Char('\\'))) {
            return {};
        }
        QByteArray text = macroPrelude(snapshot);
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
            const qsizetype assignment = definition.indexOf(QLatin1Char('='));
            text += "`undef " + name.toUtf8() + '\n';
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
                                    const QString &compiler, const QString &root, int timeoutMs)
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
                                           const QString &root, QString &error, bool discover = false,
                                           int timeoutMs = 30000) const
    {
        QStringList args{QStringLiteral("--single-unit"), QStringLiteral("--macros-only")};
        if (discover) {
            args.append(QStringLiteral("--group-macros-by-file"));
        }
        appendPreprocessorOptions(args, includeDirs, defines);
        args.append(providers);
        const QChar separator(u'\0');
        const QString key = compiler + separator + root + separator + args.join(separator);
        {
            const QMutexLocker guard(&cache->mutex);
            const auto found = cache->definitions.constFind(key);
            if (found != cache->definitions.cend()) {
                return found.value();
            }
        }
        QProcess process;
        const QString failure = runMacroCompiler(process, args, compiler, root, timeoutMs);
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
            if (discover && line.startsWith(QStringLiteral("//"))) {
                fromFile = line != QStringLiteral("//:") && line != QStringLiteral("//<command-line>:");
                continue;
            }
            const auto definition = value.match(line);
            if (definition.hasMatch() && (discover ? fromFile : macroProviders.contains(definition.captured(1)))) {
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
