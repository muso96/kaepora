// Prints, one name to a line, the places a seed shuffles that the logic lets Link reach holding the items given: SoH's
// English names, an item held twice named twice. An argument "done:<step>" names a step the game shows done, by
// remake/progress_flags.tsv's name for it.
#include "in_logic.h"

#include <cstdio>
#include <exception>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

int main(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: %s <seed> <settings> [<item> | done:<step>]...\n", argv[0]);
        return 2;
    }
    try {
        const SeedSettings settings = ParseSeedSettings(nlohmann::json::parse(argv[2]));
        std::vector<std::string> held;
        std::vector<std::string> done;
        for (const std::string argument : std::span(argv + 3, argv + argc)) {
            if (argument.starts_with("done:")) {
                done.push_back(argument.substr(5));
            } else {
                held.push_back(argument);
            }
        }
        for (const CheckInLogic& check : ChecksInLogic(argv[1], settings, held, done)) {
            std::puts(check.name.c_str());
        }
    } catch (const UnknownItem& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 2;
    } catch (const std::invalid_argument& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 2;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
    return 0;
}
