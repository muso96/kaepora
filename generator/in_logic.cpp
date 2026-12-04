#include "in_logic.h"

#include "soh/Enhancements/randomizer/SeedContext.h"
#include "soh/Enhancements/randomizer/location_access.h"
#include "soh/Enhancements/randomizer/randomizer_check_objects.h"
#include "soh/Enhancements/randomizer/static_data.h"
#include "soh/Enhancements/randomizer/3drando/fill.hpp"
#include "generate.h"
#include "setup.h"

#include <algorithm>
#include <map>
#include <mutex>

// The steps remake/progress_flags.tsv reads from the game, by its names for them.
static const std::map<std::string, LogicVal, std::less<>> Steps = {
    { "DEKU_TREE_CLEAR", LOGIC_DEKU_TREE_CLEAR },
    { "DODONGOS_CAVERN_CLEAR", LOGIC_DODONGOS_CAVERN_CLEAR },
    { "JABU_JABUS_BELLY_CLEAR", LOGIC_JABU_JABUS_BELLY_CLEAR },
    { "FOREST_TEMPLE_CLEAR", LOGIC_FOREST_TEMPLE_CLEAR },
    { "FIRE_TEMPLE_CLEAR", LOGIC_FIRE_TEMPLE_CLEAR },
    { "WATER_TEMPLE_CLEAR", LOGIC_WATER_TEMPLE_CLEAR },
    { "SPIRIT_TEMPLE_CLEAR", LOGIC_SPIRIT_TEMPLE_CLEAR },
    { "SHADOW_TEMPLE_CLEAR", LOGIC_SHADOW_TEMPLE_CLEAR },
    { "MET_ZELDA", LOGIC_MET_ZELDA },
    { "MOAT_SCENE", LOGIC_MOAT_SCENE },
    { "DELIVER_RUTOS_LETTER", LOGIC_DELIVER_RUTOS_LETTER },
};

// Gives the search the steps done while it runs, and none after.
struct StepsDone {
    explicit StepsDone(std::span<const std::string> done) {
        std::vector<LogicVal> events;
        for (const std::string& name : done) {
            const auto step = Steps.find(name);
            if (step == Steps.end()) {
                throw std::invalid_argument("unknown step \"" + name + "\"");
            }
            events.push_back(step->second);
        }
        SetEventsDoneInPlay(std::move(events));
    }
    ~StepsDone() {
        SetEventsDoneInPlay({});
    }
};

std::vector<CheckInLogic> ChecksInLogic(const std::string& seed, const SeedSettings& settings,
                                        std::span<const std::string> held, std::span<const std::string> done) {
    const std::scoped_lock inUse(RandomizerInUse());
    const StepsDone steps(done);
    // As generation does up to its first fill, so the shuffled shop slots draw the prices the seed's did when its
    // first attempt succeeded.
    const SeedPlaces placed = SetUpSeed(seed, settings);
    auto ctx = Rando::Context::GetInstance();
    ctx->ItemReset();
    ctx->GetLogic()->Reset();
    Regions::AccessReset();
    ctx->FinalizeSettings(placed.excluded, enabledTricks);
    std::vector<RemakeChest> places = placed.chests;
    places.insert(places.end(), placed.pooledLooseItems.begin(), placed.pooledLooseItems.end());
    SetUpWorld(places, placed.shops, placed.gifts, placed.skulltulas, placed.songs);

    std::vector<RandomizerCheck> shuffled;
    for (const RemakeChest& place : places) {
        if (place.shuffled) {
            shuffled.push_back(place.location);
        }
    }
    std::ranges::transform(placed.shops.shuffled, std::back_inserter(shuffled), &RemakeShopSlot::location);
    std::ranges::transform(placed.gifts, std::back_inserter(shuffled), &RemakeGift::location);
    std::ranges::transform(placed.skulltulas, std::back_inserter(shuffled), &RemakeSkulltula::location);
    std::ranges::transform(placed.songs, std::back_inserter(shuffled), &RemakeSongPlace::location);

    // SoH's search for available checks still takes what a place holds once it reaches the place, so every place, kept
    // ones too, holds nothing, and only what Link holds counts.
    for (int location = 0; location < RC_MAX; ++location) {
        ctx->GetItemLocation(static_cast<RandomizerCheck>(location))->SetPlacedItem(RG_NONE);
    }
    const std::shared_ptr<Rando::Logic> logic = ctx->GetLogic();
    logic->Reset();
    for (const std::string& name : held) {
        const auto item = Rando::StaticData::itemNameToEnum.find(name);
        if (item == Rando::StaticData::itemNameToEnum.end()) {
            throw UnknownItem("unknown item \"" + name + "\"");
        }
        logic->ApplyItemEffect(Rando::StaticData::RetrieveItem(item->second), true);
    }
    std::vector<RandomizerCheck> reached = ReachabilitySearch(shuffled, RG_NONE, true);
    std::ranges::sort(reached);
    reached.erase(std::ranges::unique(reached).begin(), reached.end());
    std::vector<CheckInLogic> checks;
    for (const RandomizerCheck location : reached) {
        const Rando::Location* place = Rando::StaticData::GetLocation(location);
        checks.push_back({ location, place->GetName(), RandomizerCheckObjects::GetRCAreaName(place->GetArea()) });
    }
    return checks;
}

std::set<std::string> JunkAmong(std::span<const std::string> items) {
    const std::scoped_lock inUse(RandomizerInUse());
    StartRandomizer();
    std::set<std::string> junk;
    for (const std::string& name : items) {
        const auto item = Rando::StaticData::itemNameToEnum.find(name);
        if (item != Rando::StaticData::itemNameToEnum.end() &&
            Rando::StaticData::RetrieveItem(item->second).GetCategory() == ITEM_CATEGORY_JUNK) {
            junk.insert(name);
        }
    }
    return junk;
}
