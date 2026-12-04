#include "checks_window.h"
#include "fake_lichii.h"
#include "done_checks.h"
#include "logic_items.h"

#include <QLabel>
#include <QSignalSpy>
#include <QTest>
#include <QTreeWidget>

#include <map>
#include <set>
#include <string_view>

// The game as Lichii shows it: what Link holds of what the logic reads, with the menu and the scene the tracker reads.
static std::vector<FakeValue> Game(const std::map<std::string_view, quint32>& held) {
    std::vector<FakeValue> game;
    // The fake game keeps views of the names.
    static const LogicItems items;
    static const DoneChecks done;
    static const DoneChecks shops = DoneChecks::ShopTalks();
    static const DoneChecks progress = DoneChecks::Progress();
    std::set<std::string_view> named;
    for (const auto* values : { &items.values(), &done.values(), &shops.values(), &progress.values() }) {
        for (const SavedValue& value : *values) {
            // A quest the tracker reads twice, for a place and for a step, is one value of the game's.
            if (!named.insert(value.name).second) {
                continue;
            }
            const auto found = held.find(value.name);
            game.push_back({ value.name, value.type, found != held.end() ? found->second : 0, "" });
        }
    }
    game.push_back({ MenuState.name, MenuState.type, Murmur3("None"), "" });
    game.push_back({ Scene.name, Scene.type, 0, "KokiriForest_Child" });
    return game;
}

static SeedSettings ClosedForest() {
    return ParseSeedSettings({ { "Kokiri Forest", "Closed" }, { "Kokiri Sword", "Shuffled" } });
}

static QStringList Listed(const ChecksWindow& window) {
    QStringList names;
    const auto* list = window.findChild<QTreeWidget*>();
    for (int area = 0; area < list->topLevelItemCount(); ++area) {
        for (int check = 0; check < list->topLevelItem(area)->childCount(); ++check) {
            names << list->topLevelItem(area)->child(check)->text(0);
        }
    }
    return names;
}

static QString Status(const ChecksWindow& window) {
    return window.findChild<QLabel*>()->text();
}

class ChecksWindowTest : public QObject {
    Q_OBJECT

private slots:
    void aChildWithNothingFindsTheForestsChestsAndNotTheDekuTree() {
        FakeLichii lichii(Game({ { "PlayerStatus.MaxLife", 12 } }));
        ChecksWindow window(lichii.port, "LOGIC", ClosedForest());
        QTRY_VERIFY2(Listed(window).contains("KF Kokiri Sword Chest"), qPrintable(Status(window)));
        QVERIFY(!Listed(window).contains("Deku Tree Map Chest"));
        QCOMPARE(Status(window), QString("%1 checks in logic.").arg(Listed(window).size()));
    }

    void aSwordAndAShieldFoundInPlayOpenTheDekuTree() {
        FakeLichii lichii(Game({ { "PlayerStatus.MaxLife", 12 } }));
        ChecksWindow window(lichii.port, "LOGIC", ClosedForest());
        QTRY_VERIFY2(Listed(window).contains("KF Kokiri Sword Chest"), qPrintable(Status(window)));
        lichii.set("PouchData.Weapon_Sword_Kokiri.StockNum", 1);
        lichii.set("PouchData.Weapon_Shield_Deku.StockNum", 1);
        QTRY_VERIFY(Listed(window).contains("Deku Tree Map Chest"));
    }

    void eachAreaSaysHowManyOfItsChecksAreInLogic() {
        FakeLichii lichii(Game({}));
        ChecksWindow window(lichii.port, "LOGIC", ClosedForest());
        QTRY_VERIFY2(!Listed(window).isEmpty(), qPrintable(Status(window)));
        const auto* list = window.findChild<QTreeWidget*>();
        for (int area = 0; area < list->topLevelItemCount(); ++area) {
            const QTreeWidgetItem* item = list->topLevelItem(area);
            QVERIFY2(item->text(0).endsWith(QString(" (%1)").arg(item->childCount())), qPrintable(item->text(0)));
        }
    }

    void anOpenedChestAndATakenTokenLeaveTheList() {
        FakeLichii lichii(
            Game({ { "PouchData.Weapon_Sword_Kokiri.StockNum", 1 }, { "PouchData.Weapon_Shield_Deku.StockNum", 1 } }));
        ChecksWindow window(
            lichii.port, "LOGIC",
            ParseSeedSettings(
                { { "Kokiri Forest", "Closed" }, { "Kokiri Sword", "Shuffled" }, { "Gold Skulltulas", "All" } }));
        QTRY_VERIFY2(Listed(window).contains("Deku Tree GS Basement Gate"), qPrintable(Status(window)));
        QVERIFY(Listed(window).contains("KF Kokiri Sword Chest"));
        const qsizetype before = Listed(window).size();
        lichii.set("IsTreasureBoxOpen.16757992849254467386", 1);
        QTRY_VERIFY(!Listed(window).contains("KF Kokiri Sword Chest"));
        lichii.set("18075358844331090388", 1);
        QTRY_VERIFY(!Listed(window).contains("Deku Tree GS Basement Gate"));
        QCOMPARE(Listed(window).size(), before - 2);
        QCOMPARE(Status(window), QString("%1 checks in logic.").arg(before - 2));
    }

    void aShopsGoodsShowOnceLinkTalksToItsShopkeeperAndItsJunkLeaves() {
        // The prices the seed draws decide which of the shop's slots a child's wallet reaches.
        const SeedSettings settings =
            ParseSeedSettings({ { "Kokiri Forest", "Closed" }, { "Shop goods", "Seven per shop shuffled" } });
        QStringList onSale;
        {
            FakeLichii lichii(Game({}));
            ChecksWindow window(lichii.port, "LOGIC", settings);
            QTRY_VERIFY2(Listed(window).filter("KF Shop Item ").size() >= 2, qPrintable(Status(window)));
            onSale = Listed(window).filter("KF Shop Item ");
        }
        FakeLichii lichii(Game({}));
        ChecksWindow window(
            lichii.port, "LOGIC", settings,
            { { onSale[0].toStdString(), "Buy Deku Nut (5)" }, { onSale[1].toStdString(), "Progressive Hookshot" } });
        QTRY_VERIFY2(Listed(window).contains(onSale[0]), qPrintable(Status(window)));
        QVERIFY(Listed(window).contains(onSale[1]));
        const qsizetype before = Listed(window).size();
        lichii.set("HaveTalked.Npc_Kokiri_001_Shop_Child", 1);
        QTRY_VERIFY(Listed(window).contains(onSale[1] + ": Progressive Hookshot"));
        QVERIFY(!Listed(window).contains(onSale[0]));
        QCOMPARE(Listed(window).size(), before - 1);
    }

    // The scene at the moat taken in play lets the Song of Time open the Door of Time, whatever led Link there.
    void aStepTheGameShowsTakenOpensWhatFollowsIt() {
        FakeLichii lichii(
            Game({ { "PouchData.Item_Ocarina_Fairy.StockNum", 1 }, { "IsGet.Item_Melody_TimeSong", 1 } }));
        ChecksWindow window(lichii.port, "LOGIC",
                            ParseSeedSettings({ { "Kokiri Forest", "Open" }, { "Kokiri Sword", "Shuffled" } }));
        QTRY_VERIFY2(!Listed(window).isEmpty(), qPrintable(Status(window)));
        QVERIFY(!Listed(window).contains("Gift from Rauru"));
        lichii.set("Step_DoorOfTime", Murmur3("Complete"));
        QTRY_VERIFY(Listed(window).contains("Gift from Rauru"));
    }

    void theTitleScreenEmptiesTheList() {
        FakeLichii lichii(Game({}));
        ChecksWindow window(lichii.port, "LOGIC", ClosedForest());
        QTRY_VERIFY2(!Listed(window).isEmpty(), qPrintable(Status(window)));
        lichii.set(MenuState.name, Murmur3("Title"));
        QTRY_VERIFY(Listed(window).isEmpty());
        QCOMPARE(Status(window), "Waiting for a game to start.");
    }
};

QTEST_MAIN(ChecksWindowTest)
#include "checks_window_test.moc"
