#pragma once

#include "game_values.h"

#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// The places the game marks done, by SoH's names for them, from the saved values remake/done_flags.tsv reads: a chest's
// opening, a Gold Skulltula's or a loose item's taking, a gift's or a reward's own flag, a shop slot's count of sales,
// the quest that a reward's scene completes, or a count that a gift's scene passes. The same reading of
// remake/shop_talks.tsv names the shops whose shopkeeper Link has talked to, and of remake/progress_flags.tsv the steps
// of the game's story Link has taken, by the logic's names for them.
class DoneChecks {
public:
    // Throws when the table is malformed.
    DoneChecks();
    // The shops of remake/shop_talks.tsv in place of the places.
    static DoneChecks ShopTalks();
    // The steps of remake/progress_flags.tsv in place of the places.
    static DoneChecks Progress();

    const std::vector<SavedValue>& values() const;
    // From one read of values(), in their order: each place one of whose flags is set.
    std::set<std::string> done(std::span<const quint32> read) const;

private:
    // The table's first column, which names what each row marks done, is this one.
    DoneChecks(const std::string& file, std::string_view table, std::string_view marked = "location");

    std::vector<SavedValue> saved;
    std::vector<std::string> places; // the place each of saved marks
    // For an Enum, the choice that marks its place done. Any other value marks it done when set.
    std::vector<std::optional<quint32>> marks;
    // For an Int with a least count, that count, which marks its place done once reached.
    std::vector<std::optional<quint32>> leasts;
};
