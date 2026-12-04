#pragma once

#include "seed_settings.h"
#include "soh/Enhancements/randomizer/randomizerEnums.h"

#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

// The places the seed shuffles that the logic lets Link reach holding only these items, named as SoH's English names
// them, in SoH's order of locations. An item held twice counts twice, as a second Progressive Hookshot or a small key
// does. What the places hold counts for nothing, so the answer tells nothing of where the seed put its items. Throws
// UnknownItem for a name SoH does not know. Takes RandomizerInUse() for the call.
//
// The steps the game shows done count as done, by the names remake/progress_flags.tsv gives them, such as
// DODONGOS_CAVERN_CLEAR or MOAT_SCENE, so a step stays done when what Link used to take it is gone: a Ruto's Letter
// delivered, an egg hatched. Throws std::invalid_argument for a name it does not know.
struct CheckInLogic {
    RandomizerCheck location;
    std::string name; // SoH's English name
    std::string area; // the name of SoH's area for it, as its check tracker groups them
};
std::vector<CheckInLogic> ChecksInLogic(const std::string& seed, const SeedSettings& settings,
                                        std::span<const std::string> held, std::span<const std::string> done = {});

// The items among these, by SoH's English names, whose category SoH calls junk: ammunition, rupees, refills, bottled
// goods and the like. A name SoH does not know is not junk. Takes RandomizerInUse() for the call.
std::set<std::string> JunkAmong(std::span<const std::string> items);

struct UnknownItem : std::runtime_error {
    using std::runtime_error::runtime_error;
};
