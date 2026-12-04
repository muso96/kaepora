#include "logic_items.h"

#include "bytes.h"
#include "table.h"

#include <algorithm>
#include <cassert>
#include <charconv>
#include <format>
#include <stdexcept>

static constexpr char logicItemsTable[] = {
#embed "../remake/logic_items.tsv"
};

static int Number(const std::string& where, std::string_view text) {
    int number = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), number);
    if (error != std::errc() || end != text.data() + text.size()) {
        throw std::runtime_error(std::format("{}\"{}\" is not a number", where, text));
    }
    return number;
}

static ValueType Type(const std::string& where, std::string_view type) {
    if (type == "Bool") {
        return ValueType::Bool;
    }
    if (type == "Int") {
        return ValueType::Int;
    }
    if (type == "Enum") {
        return ValueType::Enum;
    }
    throw std::runtime_error(std::format("{}the type \"{}\" is not Bool, Int or Enum", where, type));
}

LogicItems::LogicItems() {
    size_t line = 1;
    for (const auto& fields : ReadTable("remake/logic_items.tsv", { logicItemsTable, sizeof logicItemsTable },
                                        "value\ttype\twhen\titem\tfrom\tper")) {
        const std::string where = std::format("remake/logic_items.tsv line {}: ", ++line);
        const auto& [value, type, when, item, from, per] =
            std::tie(fields[0], fields[1], fields[2], fields[3], fields[4], fields[5]);
        const ValueType kind = Type(where, type);
        if (kind == ValueType::Bool && when != "true") {
            throw std::runtime_error(where + "a Bool holds when it is true");
        }
        if (from.empty() != per.empty() || (!per.empty() && kind != ValueType::Int)) {
            throw std::runtime_error(where + "a count names both from and per, of an Int");
        }
        auto found = std::ranges::find(saved, value, &SavedValue::name);
        if (found == saved.end()) {
            saved.push_back({ std::string(value), kind });
            found = saved.end() - 1;
        } else if (found->type != kind) {
            throw std::runtime_error(std::format("{}{} has another type on an earlier line", where, value));
        }
        rows.push_back({ .value = size_t(found - saved.begin()),
                         .when = kind == ValueType::Int    ? quint32(Number(where, when))
                                 : kind == ValueType::Enum ? Murmur3(when)
                                                           : 1,
                         .item = std::string(item),
                         .from = from.empty() ? 0 : Number(where, from),
                         .per = per.empty() ? 0 : Number(where, per) });
        if (!per.empty() && rows.back().per <= 0) {
            throw std::runtime_error(where + "per is above 0");
        }
    }
}

const std::vector<SavedValue>& LogicItems::values() const {
    return saved;
}

std::vector<std::string> LogicItems::held(std::span<const quint32> read) const {
    assert(read.size() == saved.size());
    std::vector<std::string> items;
    for (const Row& row : rows) {
        const quint32 value = read[row.value];
        if (saved[row.value].type == ValueType::Int ? qint32(value) < qint32(row.when) : value != row.when) {
            continue;
        }
        const int times = row.per == 0 ? 1 : std::max(0, (qint32(value) - row.from) / row.per);
        items.insert(items.end(), times, row.item);
    }
    return items;
}
