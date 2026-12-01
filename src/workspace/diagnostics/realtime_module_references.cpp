#include "realtime_module_references.h"

#include <QByteArray>
#include <QStringView>

#include <tree_sitter/api.h>

#include <memory>
#include <vector>

extern "C" const TSLanguage *tree_sitter_verilog(void);

namespace vedit::workspace::diagnostics {

namespace {

bool isAsciiIdentStart(QChar ch)
{
    const ushort u = ch.unicode();
    return (u >= 'a' && u <= 'z') || (u >= 'A' && u <= 'Z') || u == '_';
}

bool isAsciiIdentContinue(QChar ch)
{
    const ushort u = ch.unicode();
    return isAsciiIdentStart(ch) || (u >= '0' && u <= '9') || u == '$';
}

bool isVerilogNonInstanceKeyword(QStringView word)
{
    static const QSet<QString> kKeywords = {
        QStringLiteral("alias"),         QStringLiteral("always"),        QStringLiteral("always_comb"),
        QStringLiteral("always_ff"),     QStringLiteral("always_latch"),  QStringLiteral("and"),
        QStringLiteral("assert"),        QStringLiteral("assign"),        QStringLiteral("assume"),
        QStringLiteral("automatic"),     QStringLiteral("before"),        QStringLiteral("begin"),
        QStringLiteral("bind"),          QStringLiteral("bins"),          QStringLiteral("binsof"),
        QStringLiteral("bit"),           QStringLiteral("break"),         QStringLiteral("buf"),
        QStringLiteral("bufif0"),        QStringLiteral("bufif1"),        QStringLiteral("byte"),
        QStringLiteral("case"),          QStringLiteral("casex"),         QStringLiteral("casez"),
        QStringLiteral("cell"),          QStringLiteral("chandle"),       QStringLiteral("checker"),
        QStringLiteral("class"),         QStringLiteral("clocking"),      QStringLiteral("cmos"),
        QStringLiteral("config"),        QStringLiteral("const"),         QStringLiteral("constraint"),
        QStringLiteral("context"),       QStringLiteral("continue"),      QStringLiteral("cover"),
        QStringLiteral("covergroup"),    QStringLiteral("coverpoint"),    QStringLiteral("cross"),
        QStringLiteral("deassign"),      QStringLiteral("default"),       QStringLiteral("defparam"),
        QStringLiteral("design"),        QStringLiteral("disable"),       QStringLiteral("dist"),
        QStringLiteral("do"),            QStringLiteral("edge"),          QStringLiteral("else"),
        QStringLiteral("end"),           QStringLiteral("endcase"),       QStringLiteral("endchecker"),
        QStringLiteral("endclass"),      QStringLiteral("endclocking"),   QStringLiteral("endconfig"),
        QStringLiteral("endfunction"),   QStringLiteral("endgenerate"),   QStringLiteral("endgroup"),
        QStringLiteral("endinterface"),  QStringLiteral("endmodule"),     QStringLiteral("endpackage"),
        QStringLiteral("endprimitive"),  QStringLiteral("endprogram"),    QStringLiteral("endproperty"),
        QStringLiteral("endspecify"),    QStringLiteral("endsequence"),   QStringLiteral("endtable"),
        QStringLiteral("endtask"),       QStringLiteral("enum"),          QStringLiteral("event"),
        QStringLiteral("eventually"),    QStringLiteral("expect"),        QStringLiteral("export"),
        QStringLiteral("extends"),       QStringLiteral("extern"),        QStringLiteral("final"),
        QStringLiteral("first_match"),   QStringLiteral("for"),           QStringLiteral("force"),
        QStringLiteral("foreach"),       QStringLiteral("forever"),       QStringLiteral("fork"),
        QStringLiteral("forkjoin"),      QStringLiteral("function"),      QStringLiteral("generate"),
        QStringLiteral("genvar"),        QStringLiteral("global"),        QStringLiteral("highz0"),
        QStringLiteral("highz1"),        QStringLiteral("if"),            QStringLiteral("iff"),
        QStringLiteral("ifnone"),        QStringLiteral("ignore_bins"),   QStringLiteral("illegal_bins"),
        QStringLiteral("implements"),    QStringLiteral("implies"),       QStringLiteral("import"),
        QStringLiteral("incdir"),        QStringLiteral("include"),       QStringLiteral("initial"),
        QStringLiteral("inout"),         QStringLiteral("input"),         QStringLiteral("inside"),
        QStringLiteral("instance"),      QStringLiteral("int"),           QStringLiteral("integer"),
        QStringLiteral("interconnect"),  QStringLiteral("interface"),     QStringLiteral("intersect"),
        QStringLiteral("join"),          QStringLiteral("join_any"),      QStringLiteral("join_none"),
        QStringLiteral("large"),         QStringLiteral("let"),           QStringLiteral("liblist"),
        QStringLiteral("library"),       QStringLiteral("local"),         QStringLiteral("localparam"),
        QStringLiteral("logic"),         QStringLiteral("longint"),       QStringLiteral("macromodule"),
        QStringLiteral("matches"),       QStringLiteral("medium"),        QStringLiteral("modport"),
        QStringLiteral("module"),        QStringLiteral("nand"),          QStringLiteral("negedge"),
        QStringLiteral("nettype"),       QStringLiteral("new"),           QStringLiteral("nexttime"),
        QStringLiteral("nmos"),          QStringLiteral("nor"),           QStringLiteral("noshowcancelled"),
        QStringLiteral("not"),           QStringLiteral("notif0"),        QStringLiteral("notif1"),
        QStringLiteral("null"),          QStringLiteral("or"),            QStringLiteral("output"),
        QStringLiteral("package"),       QStringLiteral("packed"),        QStringLiteral("parameter"),
        QStringLiteral("pmos"),          QStringLiteral("posedge"),       QStringLiteral("primitive"),
        QStringLiteral("priority"),      QStringLiteral("program"),       QStringLiteral("property"),
        QStringLiteral("protected"),     QStringLiteral("pull0"),         QStringLiteral("pull1"),
        QStringLiteral("pulldown"),      QStringLiteral("pullup"),        QStringLiteral("pulsestyle_ondetect"),
        QStringLiteral("pulsestyle_onevent"), QStringLiteral("pure"),     QStringLiteral("rand"),
        QStringLiteral("randc"),         QStringLiteral("randcase"),      QStringLiteral("randsequence"),
        QStringLiteral("rcmos"),         QStringLiteral("real"),          QStringLiteral("realtime"),
        QStringLiteral("ref"),           QStringLiteral("reg"),           QStringLiteral("reject_on"),
        QStringLiteral("release"),       QStringLiteral("repeat"),        QStringLiteral("restrict"),
        QStringLiteral("return"),        QStringLiteral("rnmos"),         QStringLiteral("rpmos"),
        QStringLiteral("rtran"),         QStringLiteral("rtranif0"),      QStringLiteral("rtranif1"),
        QStringLiteral("s_always"),      QStringLiteral("s_eventually"),  QStringLiteral("s_nexttime"),
        QStringLiteral("s_until"),       QStringLiteral("s_until_with"),  QStringLiteral("scalared"),
        QStringLiteral("sequence"),      QStringLiteral("shortint"),      QStringLiteral("shortreal"),
        QStringLiteral("showcancelled"), QStringLiteral("signed"),        QStringLiteral("small"),
        QStringLiteral("soft"),          QStringLiteral("solve"),         QStringLiteral("specify"),
        QStringLiteral("specparam"),     QStringLiteral("static"),        QStringLiteral("string"),
        QStringLiteral("strong"),        QStringLiteral("strong0"),       QStringLiteral("strong1"),
        QStringLiteral("struct"),        QStringLiteral("super"),         QStringLiteral("supply0"),
        QStringLiteral("supply1"),       QStringLiteral("sync_accept_on"), QStringLiteral("sync_reject_on"),
        QStringLiteral("table"),         QStringLiteral("tagged"),        QStringLiteral("task"),
        QStringLiteral("this"),          QStringLiteral("throughout"),    QStringLiteral("time"),
        QStringLiteral("timeprecision"), QStringLiteral("timeunit"),      QStringLiteral("tran"),
        QStringLiteral("tranif0"),       QStringLiteral("tranif1"),       QStringLiteral("tri"),
        QStringLiteral("tri0"),          QStringLiteral("tri1"),          QStringLiteral("triand"),
        QStringLiteral("trior"),         QStringLiteral("trireg"),        QStringLiteral("type"),
        QStringLiteral("typedef"),       QStringLiteral("union"),         QStringLiteral("unique"),
        QStringLiteral("unique0"),       QStringLiteral("unsigned"),      QStringLiteral("until"),
        QStringLiteral("until_with"),    QStringLiteral("untyped"),       QStringLiteral("use"),
        QStringLiteral("uwire"),         QStringLiteral("var"),           QStringLiteral("vectored"),
        QStringLiteral("virtual"),       QStringLiteral("void"),          QStringLiteral("wait"),
        QStringLiteral("wait_order"),    QStringLiteral("wand"),          QStringLiteral("weak"),
        QStringLiteral("weak0"),         QStringLiteral("weak1"),         QStringLiteral("while"),
        QStringLiteral("wildcard"),      QStringLiteral("wire"),          QStringLiteral("with"),
        QStringLiteral("within"),        QStringLiteral("wor"),           QStringLiteral("xnor"),
        QStringLiteral("xor"),
    };
    return kKeywords.contains(word.toString());
}

enum class LexTokenKind {
    Ident,
    Hash,
    LParen,
    RParen,
    LBracket,
    RBracket,
    Comma,
    Semi,
    Dot,
    ColonColon,
    Equals,
    MacroUsage,
    Other,
};

struct LexToken {
    LexTokenKind kind = LexTokenKind::Other;
    QStringView text;
    int line = 0;
    int column = 0;
    bool isKeyword = false;
    bool escaped = false;
};

std::vector<LexToken> tokenizeVerilog(QStringView source)
{
    std::vector<LexToken> tokens;
    tokens.reserve(static_cast<std::size_t>(source.size() / 6 + 16));
    const qsizetype n = source.size();
    qsizetype i = 0;
    int line = 0;
    qsizetype lineStart = 0;

    const auto skipToLineEnd = [&](bool allowEscapedNewline) {
        while (i < n) {
            const QChar ch = source[i++];
            if (ch == u'\\' && allowEscapedNewline && i < n) {
                if (source[i] == u'\r' && i + 1 < n && source[i + 1] == u'\n') {
                    i += 2;
                    ++line;
                    lineStart = i;
                    continue;
                }
                if (source[i] == u'\n') {
                    ++i;
                    ++line;
                    lineStart = i;
                    continue;
                }
            }
            if (ch == u'\n') {
                ++line;
                lineStart = i;
                break;
            }
        }
    };

    while (i < n) {
        const QChar ch = source[i];
        if (ch == u'\n') {
            ++i;
            ++line;
            lineStart = i;
            continue;
        }
        if (ch.isSpace()) {
            ++i;
            continue;
        }
        // Line comment
        if (ch == u'/' && i + 1 < n && source[i + 1] == u'/') {
            i += 2;
            skipToLineEnd(false);
            continue;
        }
        // Block comment
        if (ch == u'/' && i + 1 < n && source[i + 1] == u'*') {
            i += 2;
            while (i < n) {
                if (source[i] == u'*' && i + 1 < n && source[i + 1] == u'/') {
                    i += 2;
                    break;
                }
                if (source[i] == u'\n') {
                    ++line;
                    lineStart = i + 1;
                }
                ++i;
            }
            continue;
        }
        // String literal
        if (ch == u'"') {
            ++i;
            while (i < n) {
                const QChar s = source[i++];
                if (s == u'\\' && i < n) {
                    if (source[i] == u'\n') {
                        ++line;
                        lineStart = i + 1;
                    }
                    ++i;
                    continue;
                }
                if (s == u'"') {
                    break;
                }
                if (s == u'\n') {
                    ++line;
                    lineStart = i;
                    break;
                }
            }
            tokens.push_back({LexTokenKind::Other, {}, line, static_cast<int>(i - lineStart), false, false});
            continue;
        }
        // Attribute instance `(* ... *)`, carefully excluding `always @(*)` / `(* )`.
        if (ch == u'(' && i + 1 < n && source[i + 1] == u'*'
            && (tokens.empty() || tokens.back().text != u"@")) {
            qsizetype probe = i + 2;
            while (probe < n && source[probe].isSpace() && source[probe] != u'\n') {
                ++probe;
            }
            if (probe < n && source[probe] != u')') {
                qsizetype close = probe;
                int attrLines = 0;
                qsizetype attrLineStart = lineStart;
                bool foundClose = false;
                while (close + 1 < n && source[close] != u';') {
                    if (source[close] == u'*' && source[close + 1] == u')') {
                        foundClose = true;
                        close += 2;
                        break;
                    }
                    if (source[close] == u'\n') {
                        ++attrLines;
                        attrLineStart = close + 1;
                    }
                    ++close;
                }
                if (foundClose) {
                    i = close;
                    line += attrLines;
                    lineStart = attrLineStart;
                    continue;
                }
            }
        }
        // Compiler directive or macro usage
        if (ch == u'`') {
            const int tokLine = line;
            const int tokCol = static_cast<int>(i - lineStart);
            ++i;
            const qsizetype dirStart = i;
            while (i < n && isAsciiIdentContinue(source[i])) {
                ++i;
            }
            const QStringView dir = source.sliced(dirStart, i - dirStart);
            if (dir == u"define") {
                skipToLineEnd(true);
                continue;
            }
            if (dir == u"include" || dir == u"timescale" || dir == u"default_nettype"
                || dir == u"pragma" || dir == u"line" || dir == u"error"
                || dir == u"warning" || dir == u"info") {
                skipToLineEnd(false);
                continue;
            }
            if (dir == u"ifdef" || dir == u"ifndef" || dir == u"elsif" || dir == u"undef") {
                while (i < n && source[i].isSpace() && source[i] != u'\n') {
                    ++i;
                }
                while (i < n && isAsciiIdentContinue(source[i])) {
                    ++i;
                }
                continue;
            }
            if (dir == u"else" || dir == u"endif" || dir == u"resetall"
                || dir == u"celldefine" || dir == u"endcelldefine"
                || dir == u"nounconnected_drive" || dir == u"unconnected_drive"
                || dir == u"begin_keywords" || dir == u"end_keywords") {
                if (dir == u"begin_keywords" || dir == u"unconnected_drive") {
                    skipToLineEnd(false);
                }
                continue;
            }
            tokens.push_back({LexTokenKind::MacroUsage, dir, tokLine, tokCol, false, false});
            continue;
        }
        // Escaped identifier `\foo `
        if (ch == u'\\' && i + 1 < n && !source[i + 1].isSpace()) {
            const int tokLine = line;
            const int tokCol = static_cast<int>(i - lineStart);
            ++i;
            const qsizetype start = i;
            while (i < n && !source[i].isSpace()) {
                ++i;
            }
            tokens.push_back({LexTokenKind::Ident, source.sliced(start, i - start), tokLine, tokCol, false, true});
            continue;
        }
        // Simple identifier or keyword
        if (isAsciiIdentStart(ch)) {
            const int tokLine = line;
            const int tokCol = static_cast<int>(i - lineStart);
            const qsizetype start = i++;
            while (i < n && isAsciiIdentContinue(source[i])) {
                ++i;
            }
            const QStringView word = source.sliced(start, i - start);
            tokens.push_back({LexTokenKind::Ident, word, tokLine, tokCol, isVerilogNonInstanceKeyword(word), false});
            continue;
        }
        const int tokLine = line;
        const int tokCol = static_cast<int>(i - lineStart);
        if (ch == u':' && i + 1 < n && source[i + 1] == u':') {
            tokens.push_back({LexTokenKind::ColonColon, source.sliced(i, 2), tokLine, tokCol, false, false});
            i += 2;
            continue;
        }
        LexTokenKind kind = LexTokenKind::Other;
        switch (ch.unicode()) {
        case '#': kind = LexTokenKind::Hash; break;
        case '(': kind = LexTokenKind::LParen; break;
        case ')': kind = LexTokenKind::RParen; break;
        case '[': kind = LexTokenKind::LBracket; break;
        case ']': kind = LexTokenKind::RBracket; break;
        case ',': kind = LexTokenKind::Comma; break;
        case ';': kind = LexTokenKind::Semi; break;
        case '.': kind = LexTokenKind::Dot; break;
        case '=': kind = LexTokenKind::Equals; break;
        default: break;
        }
        // Consume numeric/based literal runs together so `8'hff` or `10` is a single token.
        const qsizetype start = i++;
        if (ch.isDigit()) {
            while (i < n && (isAsciiIdentContinue(source[i]) || source[i] == u'\'')) {
                ++i;
            }
        }
        tokens.push_back({kind, source.sliced(start, i - start), tokLine, tokCol, false, false});
    }
    return tokens;
}

std::size_t findBalancedClose(const std::vector<LexToken> &tokens, std::size_t openIndex,
                              LexTokenKind openKind, LexTokenKind closeKind)
{
    int depth = 0;
    for (std::size_t k = openIndex; k < tokens.size(); ++k) {
        if (tokens[k].kind == openKind) {
            ++depth;
        } else if (tokens[k].kind == closeKind) {
            --depth;
            if (depth == 0) {
                return k;
            }
        } else if (tokens[k].isKeyword && tokens[k].text == u"endmodule") {
            return tokens.size();
        }
    }
    return tokens.size();
}

void scanLexicalInstantiations(QStringView text, ModuleReferenceScan &out)
{
    const std::vector<LexToken> tokens = tokenizeVerilog(text);
    const std::size_t count = tokens.size();
    bool inSubroutineHeader = false;

    for (std::size_t i = 0; i < count; ++i) {
        const LexToken &tok = tokens[i];
        if (tok.isKeyword && (tok.text == u"function" || tok.text == u"task")) {
            inSubroutineHeader = true;
            continue;
        }
        if (inSubroutineHeader) {
            if (tok.kind == LexTokenKind::Semi
                || (tok.isKeyword && (tok.text == u"endfunction" || tok.text == u"endtask"))) {
                inSubroutineHeader = false;
            }
            continue;
        }
        if (tok.kind != LexTokenKind::Ident || tok.isKeyword || tok.text.isEmpty()) {
            continue;
        }
        if (i > 0) {
            const LexToken &prev = tokens[i - 1];
            if (prev.kind == LexTokenKind::Dot || prev.kind == LexTokenKind::ColonColon) {
                continue;
            }
            if (prev.isKeyword
                && (prev.text == u"module" || prev.text == u"macromodule"
                    || prev.text == u"interface" || prev.text == u"program"
                    || prev.text == u"package" || prev.text == u"class"
                    || prev.text == u"checker" || prev.text == u"primitive"
                    || prev.text == u"config" || prev.text == u"typedef"
                    || prev.text == u"import" || prev.text == u"extends")) {
                continue;
            }
        }

        std::size_t j = i + 1;
        if (j < count && tokens[j].kind == LexTokenKind::Hash) {
            ++j;
            if (j >= count) {
                out.incompleteIdentifiers.insert(tok.text.toString());
                continue;
            }
            if (tokens[j].kind == LexTokenKind::LParen) {
                const std::size_t close =
                    findBalancedClose(tokens, j, LexTokenKind::LParen, LexTokenKind::RParen);
                if (close >= count) {
                    out.incompleteIdentifiers.insert(tok.text.toString());
                    continue;
                }
                j = close + 1;
                if (j < count && tokens[j].kind == LexTokenKind::ColonColon) {
                    i = j;
                    continue;
                }
            } else if (tokens[j].kind == LexTokenKind::Ident
                       || tokens[j].kind == LexTokenKind::MacroUsage
                       || tokens[j].kind == LexTokenKind::Other) {
                ++j;
            } else {
                out.incompleteIdentifiers.insert(tok.text.toString());
                continue;
            }
        }

        bool matchedAny = false;
        std::size_t lastConsumed = i;
        while (j < count && tokens[j].kind == LexTokenKind::Ident && !tokens[j].isKeyword) {
            const LexToken &inst = tokens[j];
            std::size_t k = j + 1;
            bool badBracket = false;
            while (k < count && tokens[k].kind == LexTokenKind::LBracket) {
                const std::size_t closeBracket =
                    findBalancedClose(tokens, k, LexTokenKind::LBracket, LexTokenKind::RBracket);
                if (closeBracket >= count) {
                    badBracket = true;
                    break;
                }
                k = closeBracket + 1;
            }
            if (badBracket) {
                out.incompleteIdentifiers.insert(tok.text.toString());
                break;
            }
            if (k < count && tokens[k].kind == LexTokenKind::LParen) {
                out.references[tok.text.toString()].insert({inst.line, inst.column});
                matchedAny = true;
                const std::size_t closeParen =
                    findBalancedClose(tokens, k, LexTokenKind::LParen, LexTokenKind::RParen);
                if (closeParen >= count) {
                    // Keep scanning inside the unclosed port list so following instances still match.
                    lastConsumed = k;
                    break;
                }
                lastConsumed = closeParen;
                j = closeParen + 1;
                if (j < count && tokens[j].kind == LexTokenKind::Comma) {
                    ++j;
                    continue;
                }
                break;
            }
            // Mid-typing `<module_ident> <inst_ident>` right before `(` is typed.
            if (!matchedAny
                && (k >= count || tokens[k].line > inst.line
                    || (tokens[k].isKeyword && tokens[k].text == u"endmodule"))
                && (k >= count
                    || (tokens[k].kind != LexTokenKind::Semi
                        && tokens[k].kind != LexTokenKind::Comma
                        && tokens[k].kind != LexTokenKind::Equals))) {
                out.incompleteIdentifiers.insert(tok.text.toString());
            }
            break;
        }
        if (matchedAny && lastConsumed > i) {
            i = lastConsumed;
        }
    }
}

void collectErrorIdentifiers(TSNode node, const QByteArray &bytes, bool insideError,
                             QSet<QString> &incomplete)
{
    if (!insideError && !ts_node_has_error(node)) {
        return;
    }
    const bool nowInError = insideError || ts_node_is_error(node);
    const char *type = ts_node_type(node);
    if (nowInError
        && (qstrcmp(type, "simple_identifier") == 0 || qstrcmp(type, "escaped_identifier") == 0)) {
        const uint32_t start = ts_node_start_byte(node);
        const uint32_t end = ts_node_end_byte(node);
        if (end > start && end <= static_cast<uint32_t>(bytes.size())) {
            QString name = QString::fromUtf8(bytes.constData() + start, end - start);
            if (name.startsWith(QLatin1Char('\\'))) {
                name = name.sliced(1).trimmed();
            }
            if (!name.isEmpty()) {
                incomplete.insert(name);
            }
        }
        return;
    }
    const uint32_t childCount = ts_node_child_count(node);
    for (uint32_t idx = 0; idx < childCount; ++idx) {
        collectErrorIdentifiers(ts_node_child(node, idx), bytes, nowInError, incomplete);
    }
}

} // namespace

ModuleReferenceScan scanModuleReferences(const QString &text)
{
    // The grammar can classify module instances as checkers or interfaces.
    // The caller matches the types against module definitions in the catalog.
    // Requiring an instance name excludes function calls parsed as checkers.
    static constexpr char patterns[] = R"(
      (module_instantiation [(simple_identifier) (escaped_identifier)] @type
        (hierarchical_instance (name_of_instance) @site))
      (checker_instantiation (checker_identifier) @type (name_of_instance) @site)
      (interface_instantiation (interface_identifier) @type
        (hierarchical_instance (name_of_instance) @site))
    )";
    ModuleReferenceScan scan;
    const auto *language = tree_sitter_verilog();
    const auto query = [] {
        uint32_t errorOffset = 0;
        TSQueryError error = TSQueryErrorNone;
        return std::unique_ptr<TSQuery, decltype(&ts_query_delete)>(
            ts_query_new(tree_sitter_verilog(), patterns, sizeof(patterns) - 1, &errorOffset, &error),
            ts_query_delete);
    }();
    const std::unique_ptr<TSParser, decltype(&ts_parser_delete)> parser(ts_parser_new(), ts_parser_delete);
    if (query && ts_parser_set_language(parser.get(), language)) {
        const QByteArray bytes = text.toUtf8();
        const std::unique_ptr<TSTree, decltype(&ts_tree_delete)> tree(
            ts_parser_parse_string(parser.get(), nullptr, bytes.constData(), static_cast<uint32_t>(bytes.size())),
            ts_tree_delete);
        if (tree) {
            const TSNode root = ts_tree_root_node(tree.get());
            const std::unique_ptr<TSQueryCursor, decltype(&ts_query_cursor_delete)> cursor(
                ts_query_cursor_new(), ts_query_cursor_delete);
            ts_query_cursor_exec(cursor.get(), query.get(), root);
            TSQueryMatch match;
            while (ts_query_cursor_next_match(cursor.get(), &match)) {
                if (match.capture_count != 2) {
                    continue;
                }
                const TSNode type = match.captures[0].node;
                const TSNode site = match.captures[1].node;
                const auto start = ts_node_start_byte(type);
                const auto end = ts_node_end_byte(type);
                QString name = QString::fromUtf8(bytes.constData() + start, end - start);
                if (name.startsWith(QLatin1Char('\\'))) {
                    name = name.sliced(1).trimmed();
                }
                const TSPoint point = ts_node_start_point(site);
                const auto lineStart = ts_node_start_byte(site) - point.column;
                const auto column = QString::fromUtf8(bytes.constData() + lineStart, point.column).size();
                if (!name.isEmpty()) {
                    scan.references[name].insert({static_cast<int>(point.row), static_cast<int>(column)});
                }
            }
            collectErrorIdentifiers(root, bytes, false, scan.incompleteIdentifiers);
        }
    }
    scanLexicalInstantiations(text, scan);
    return scan;
}

LiteralModuleReferences literalModuleReferences(const QString &text)
{
    return scanModuleReferences(text).references;
}

} // namespace vedit::workspace::diagnostics
