#include "plugin_wire.h"

#include "plugin_catalog.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>

#include <cmath>

namespace vedit::plugins::wire {

const QJsonObject &catalog()
{
    static const auto value = [] {
        const auto document = QJsonDocument::fromJson(QByteArray(catalogJson));
        if (!document.isObject()) {
            qFatal("Invalid embedded plugin protocol catalog");
        }
        return document.object();
    }();
    return value;
}

namespace {

bool integer(const QJsonValue &value)
{
    const double number = value.toDouble();
    return value.isDouble() && std::isfinite(number) && std::trunc(number) == number;
}

bool matchesType(const QJsonValue &value, const QString &type)
{
    if (type == "string") return value.isString();
    if (type == "integer") return integer(value);
    if (type == "object") return value.isObject();
    if (type == "array") return value.isArray();
    return type == "null" && value.isNull();
}

bool matchesType(const QJsonValue &value, const QJsonValue &declared)
{
    if (declared.isArray()) {
        for (const auto type : declared.toArray()) {
            if (matchesType(value, type.toString())) return true;
        }
        return false;
    }
    return declared.isUndefined() || matchesType(value, declared.toString());
}

void collectPatterns(const QJsonValue &node, QHash<QString, QRegularExpression> &patterns)
{
    const auto schema = node.toObject();
    const auto pattern = schema.value("pattern");
    if (pattern.isString()) {
        const auto text = pattern.toString();
        QRegularExpression regex(QRegularExpression::anchoredPattern(text));
        if (!regex.isValid()) qFatal("Invalid plugin protocol pattern: %s", qPrintable(text));
        patterns.insert(text, regex);
    }
    for (const auto child : schema) collectPatterns(child, patterns);
    for (const auto child : node.toArray()) collectPatterns(child, patterns);
}

bool matchesPattern(const QString &text, const QString &pattern)
{
    static const auto patterns = [] {
        QHash<QString, QRegularExpression> value;
        collectPatterns(catalog(), value);
        return value;
    }();
    const auto found = patterns.constFind(pattern);
    return found != patterns.cend() && found->match(text).hasMatch();
}

bool matches(const QJsonValue &value, const QJsonValue &rule, int depth);

bool matchesObject(const QJsonObject &value, const QJsonObject &schema, int depth)
{
    for (const auto key : schema.value("required").toArray()) {
        if (!value.contains(key.toString())) return false;
    }
    const auto properties = schema.value("properties").toObject();
    const auto names = schema.value("propertyNames");
    const auto extra = schema.value("additionalProperties");
    for (auto member = value.constBegin(); member != value.constEnd(); ++member) {
        if (!names.isUndefined() && !matches(member.key(), names, depth)) return false;
        auto rule = properties.value(member.key());
        if (rule.isUndefined()) rule = extra;
        if (!rule.isUndefined() && !matches(member.value(), rule, depth)) return false;
    }
    return true;
}

bool matches(const QJsonValue &value, const QJsonValue &rule, int depth)
{
    if (depth > 256 || value.isUndefined()) return false;
    if (rule.isBool()) return rule.toBool();
    if (!rule.isObject()) return false;
    const auto schema = rule.toObject();
    const auto ref = schema.value("$ref").toString();
    if (!ref.isEmpty()) {
        const QString prefix = QStringLiteral("#/$defs/");
        return ref.startsWith(prefix) && matches(value,
            catalog().value("$defs").toObject().value(ref.sliced(prefix.size())), depth + 1);
    }
    if (schema.contains("const") && value != schema.value("const")) return false;
    if (schema.contains("enum") && !schema.value("enum").toArray().contains(value)) return false;
    if (!matchesType(value, schema.value("type"))) return false;
    if (schema.contains("oneOf")) {
        int choices = 0;
        for (const auto choice : schema.value("oneOf").toArray()) {
            if (matches(value, choice, depth + 1) && ++choices > 1) return false;
        }
        if (choices != 1) return false;
    }
    if (value.isObject()) return matchesObject(value.toObject(), schema, depth + 1);
    if (value.isArray()) {
        const auto array = value.toArray();
        if (array.size() < schema.value("minItems").toInt()) return false;
        const auto itemRule = schema.value("items");
        if (!itemRule.isUndefined()) {
            for (const auto item : array) {
                if (!matches(item, itemRule, depth + 1)) return false;
            }
        }
    }
    if (value.isString()) {
        const auto text = value.toString();
        if (schema.contains("minLength") || schema.contains("maxLength")) {
            const auto length = text.toUcs4().size();
            if (length < schema.value("minLength").toInt()) return false;
            if (schema.contains("maxLength") && length > schema.value("maxLength").toInt()) return false;
        }
        if (schema.contains("pattern") && !matchesPattern(text, schema.value("pattern").toString())) return false;
    }
    if (value.isDouble()) {
        const double number = value.toDouble();
        if (schema.contains("minimum") && number < schema.value("minimum").toDouble()) return false;
        if (schema.contains("maximum") && number > schema.value("maximum").toDouble()) return false;
    }
    return true;
}

} // namespace

QJsonObject operation(QStringView method)
{
    return catalog().value("operations").toObject().value(method).toObject();
}

bool validateParams(QStringView method, const QJsonValue &params)
{
    return matches(params, operation(method).value("params"), 0);
}

bool validateResult(QStringView method, const QJsonValue &result)
{
    return matches(result, operation(method).value("result"), 0);
}

bool validId(const QJsonValue &id)
{
    return matches(id, catalog().value("requestId"), 0);
}

int limit(QStringView name)
{
    return catalog().value("limits").toObject().value(name).toInt();
}

int errorCode(QStringView name)
{
    return catalog().value("errors").toObject().value(name).toInt();
}

} // namespace vedit::plugins::wire
