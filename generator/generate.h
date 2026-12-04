#pragma once

#include "remake.h"
#include "seed_settings.h"

#include <nlohmann/json.hpp>

#include <mutex>
#include <set>
#include <string>
#include <vector>

struct GeneratedSeed {
    std::string spoilerLog;      // the text of the spoiler log file
    nlohmann::ordered_json plan; // what the patcher reads
};

// What generation shuffles for a seed with these settings, before it places anything.
struct SeedPlaces {
    std::string seed; // the seed's text in upper case
    std::vector<RemakeChest> chests;
    std::vector<RemakeChest> looseItems;
    // The loose items as the fill takes them, with SoH's junk where the pool holds none of an item.
    std::vector<RemakeChest> pooledLooseItems;
    RemakeShops shops;
    std::vector<RemakeGift> gifts;
    std::vector<RemakeSkulltula> skulltulas;
    std::vector<RemakeSongPlace> songs;
    // The places that hold junk as SoH's excluded locations (ExcludedLocations).
    std::set<RandomizerCheck> excluded;
};

// SoH's randomizer is one global state. Generate and ChecksInLogic hold this while they use it, so calls from different
// threads take turns.
std::mutex& RandomizerInUse();

// Starts SoH's randomizer on the first call. The caller holds RandomizerInUse().
void StartRandomizer();

// Starts SoH's randomizer on the first call, sets its options and its random numbers as generation does for the seed,
// clears every location and gives what the seed shuffles. The caller holds RandomizerInUse().
SeedPlaces SetUpSeed(const std::string& text, const SeedSettings& settings);

// Places the items for the seed and proves the seed can be finished. Starts SoH's randomizer on the first call.
// Seed text ignores case: the seed is the text in upper case, so owl and OWL are one seed, OWL. Throws when the seed
// cannot be generated. Takes RandomizerInUse() for the call.
GeneratedSeed Generate(const std::string& text, const SeedSettings& settings);

// The kept places that hold junk, as SoH's excluded locations. The table's chests that the table or the settings keep in
// place, and the gifts of the groups left out, where one names a step the settings start with or a step under it: it
// gives that step again, which adds nothing, where SoH's logic would count the next step. The place of each carpenter
// free from the start, whose thief never comes, and with free carpenters the rescue's place, whose scene never plays:
// SoH's pool puts junk at each.
std::set<RandomizerCheck> ExcludedLocations(const SeedSettings& settings, const std::vector<RemakeChest>& table,
                                            const std::vector<GroupedGift>& gifts);
