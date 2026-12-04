#include "done_checks.h"

#include "bytes.h"
#include "table.h"

#include <cassert>
#include <format>
#include <stdexcept>
#include <string>

static constexpr char doneFlagsTable[] = {
#embed "../remake/done_flags.tsv"
};
static constexpr char shopTalksTable[] = {
#embed "../remake/shop_talks.tsv"
};
static constexpr char progressTable[] = {
#embed "../remake/progress_flags.tsv"
};

static ValueType Type(const std::string& where, std::string_view type) {
    if (type == "Bool") {
        return ValueType::Bool;
    }
    if (type == "Bool64bitKey") {
        return ValueType::Bool64bitKey;
    }
    if (type == "Enum") {
        return ValueType::Enum;
    }
    if (type == "Int") {
        return ValueType::Int;
    }
    throw std::runtime_error(std::format("{}the type \"{}\" is not Bool, Bool64bitKey, Enum or Int", where, type));
}

DoneChecks::DoneChecks() : DoneChecks("remake/done_flags.tsv", { doneFlagsTable, sizeof doneFlagsTable }) {
}

DoneChecks DoneChecks::ShopTalks() {
    return DoneChecks("remake/shop_talks.tsv", { shopTalksTable, sizeof shopTalksTable });
}

DoneChecks DoneChecks::Progress() {
    return DoneChecks("remake/progress_flags.tsv", { progressTable, sizeof progressTable }, "event");
}

DoneChecks::DoneChecks(const std::string& file, std::string_view table, std::string_view marked) {
    size_t line = 1;
    for (const auto& fields : ReadTable(file, table, std::string(marked) + "\tvalue\ttype\twhen")) {
        const std::string where = std::format("{} line {}: ", file, ++line);
        const auto& [location, value, type, when] = std::tie(fields[0], fields[1], fields[2], fields[3]);
        const ValueType kind = Type(where, type);
        // An Enum names the choice that marks its place done, and an Int may name the least count that does.
        if (kind == ValueType::Enum ? when.empty() : !when.empty() && kind != ValueType::Int) {
            throw std::runtime_error(where + "an Enum, and only an Enum or an Int, names the choice or the least "
                                             "count that marks its place done");
        }
        std::optional<quint32> least;
        if (kind == ValueType::Int && !when.empty()) {
            if (when.find_first_not_of("0123456789") != std::string_view::npos || when.size() > 9 || when == "0") {
                throw std::runtime_error(std::format("{}the least count \"{}\" is not a positive number", where, when));
            }
            least = quint32(std::stoul(std::string(when)));
        }
        // The mod adds a claim, Kaepora_Once_ and a number, only for a seed that shuffles its place, and a loose spot's
        // key where the game has none.
        saved.push_back(
            { std::string(value), kind, value.starts_with("Kaepora_Once_") || kind == ValueType::Bool64bitKey });
        places.emplace_back(location);
        marks.push_back(kind == ValueType::Enum ? std::optional<quint32>(Murmur3(when)) : std::nullopt);
        leasts.push_back(least);
    }
}

const std::vector<SavedValue>& DoneChecks::values() const {
    return saved;
}

std::set<std::string> DoneChecks::done(std::span<const quint32> read) const {
    assert(read.size() == saved.size());
    std::set<std::string> marked;
    for (size_t i = 0; i < read.size(); ++i) {
        if (marks[i] ? read[i] == *marks[i] : leasts[i] ? read[i] >= *leasts[i] : read[i] != 0) {
            marked.insert(places[i]);
        }
    }
    return marked;
}
