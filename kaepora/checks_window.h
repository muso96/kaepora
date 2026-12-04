#pragma once

#include "game_watch.h"
#include "generator/in_logic.h"
#include "generator/seed_settings.h"
#include "done_checks.h"
#include "logic_items.h"

#include <QWidget>

#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

class QLabel;
class QThread;
class QTreeWidget;

// The places the seed in use shuffles that the logic lets Link reach with what he holds, by area, kept up to date as
// the game is played. What Link holds, the steps of the story the game shows taken, and the seed's settings decide the
// list. The one placement it reads is a shop's,
// once Link has talked to its shopkeeper and seen its shelves: then its junk leaves the list and its other goods show
// their names.
class ChecksWindow : public QWidget {
    Q_OBJECT

public:
    // Follows the game through Lichii's debug server on this port, for the seed with this text and these settings,
    // whose shop slots hold these goods, by SoH's English names of slot and item.
    ChecksWindow(quint16 port, std::string seed, SeedSettings settings,
                 std::map<std::string, std::string> shopGoods = {});
    // Waits for a calculation under way.
    ~ChecksWindow() override;

signals:
    // Each time the list changes, after the calculation for what Link holds.
    void listed();

private:
    void take(const std::vector<quint32>& read);
    void calculate();
    void showChecks();
    void setStatus(const QString& status);

    const std::string seed;
    const SeedSettings settings;
    const LogicItems items;
    const DoneChecks doneChecks;
    const DoneChecks shopTalks = DoneChecks::ShopTalks();
    const DoneChecks progress = DoneChecks::Progress();
    const std::map<std::string, std::string> shopGoods;
    std::vector<SavedValue> values;
    // What the logic reads of the game: what Link holds and the steps he has taken.
    struct Basis {
        std::vector<std::string> held;
        std::vector<std::string> steps;
        bool operator==(const Basis&) const = default;
    };
    // The basis as of the last read in play, and the one the list shows: when they differ, a calculation runs.
    std::optional<Basis> held;
    std::optional<Basis> listedFor;
    // The last list worked out, and the places the game marks done, which it leaves out.
    std::vector<CheckInLogic> inLogic;
    std::set<std::string> done;
    // The shops whose shopkeeper Link has talked to, and the goods of shopGoods that are junk.
    std::set<std::string> seenShops;
    std::set<std::string> junk;
    QThread* calculating = nullptr;
    QLabel* status;
    QTreeWidget* list;
    GameWatch watch;
};
