#include "logic_items.h"

#include "bytes.h"

#include <QTest>

#include <algorithm>
#include <map>
#include <string>

static std::vector<std::string> Held(std::map<std::string, quint32> values) {
    const LogicItems items;
    std::vector<quint32> read;
    for (const SavedValue& value : items.values()) {
        const auto found = values.find(value.name);
        read.push_back(found == values.end() ? 0 : found->second);
    }
    std::vector<std::string> held = items.held(read);
    std::ranges::sort(held);
    return held;
}

using Items = std::vector<std::string>;

class LogicItemsTest : public QObject {
    Q_OBJECT

private slots:
    void aNewGameHoldsNothing() {
        QCOMPARE(Held({ { "PlayerStatus.MaxLife", 12 } }), Items{});
    }

    void aFoundItemIsHeld() {
        QCOMPARE(Held({ { "PouchData.Weapon_Sword_Kokiri.StockNum", 1 } }), Items{ "Kokiri Sword" });
    }

    // SoH's logic counts a shield or tunic Link owns as one he bought, and a found one as one the shop may sell.
    void aShieldIsHeldAsFoundAndAsBought() {
        QCOMPARE(Held({ { "PouchData.Weapon_Shield_Deku.StockNum", 1 } }), (Items{ "Buy Deku Shield", "Deku Shield" }));
    }

    // The game keeps a lower tier held beside a higher one, and each counts as one progressive item.
    void eachTierIsOneProgressiveItem() {
        QCOMPARE(Held({ { "PouchData.Item_Hookshot.StockNum", 1 }, { "PouchData.Item_Longshot.StockNum", 1 } }),
                 (Items{ "Progressive Hookshot", "Progressive Hookshot" }));
    }

    void aLiftGradeHoldsEveryGradeUnderIt() {
        QCOMPARE(Held({ { "PlayerStatus.LiftGrade", Murmur3("Middle") } }),
                 (Items{ "Goron's Bracelet", "Silver Gauntlets" }));
    }

    void aKeyCountHoldsThatManyKeys() {
        QCOMPARE(Held({ { "DungeonInfo.ForestTemple.SmallKeyTotalNum", 3 } }), Items(3, "Forest Temple Small Key"));
    }

    // A new game starts with three hearts, 12 quarters.
    void eachHeartPastTheThirdIsAHeartContainer() {
        QCOMPARE(Held({ { "PlayerStatus.MaxLife", 20 } }), Items(2, "Heart Container"));
    }

    void aBottleHoldsRutosLetter() {
        const Items held = Held({ { "PouchData.BottleB.StockNum", 1 },
                                  { "PlayerStatus.AssignableItem.BottleInfo.BottleB.BottleItem", Murmur3("Letter") } });
        QVERIFY(std::ranges::find(held, "Bottle with Ruto's Letter") != held.end());
    }
};

QTEST_GUILESS_MAIN(LogicItemsTest)
#include "logic_items_test.moc"
