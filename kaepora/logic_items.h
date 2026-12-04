#pragma once

#include "game_values.h"

#include <span>
#include <string>
#include <vector>

// What Link holds, in the names of SoH's items, from the saved values remake/logic_items.tsv reads.
class LogicItems {
public:
    // Throws when the table is malformed.
    LogicItems();

    const std::vector<SavedValue>& values() const;
    // From one read of values(), in their order: each item Link holds, named once for each one he holds.
    std::vector<std::string> held(std::span<const quint32> read) const;

private:
    struct Row {
        size_t value;
        quint32 when;
        std::string item;
        // For a count: the item once for each per above from.
        int from;
        int per;
    };

    std::vector<SavedValue> saved;
    std::vector<Row> rows;
};
