#include "done_checks.h"

#include "bytes.h"

#include <QTest>

#include <map>
#include <set>
#include <string>

static std::set<std::string> Done(const std::map<std::string, quint32>& values) {
    const DoneChecks checks;
    std::vector<quint32> read;
    for (const SavedValue& value : checks.values()) {
        const auto found = values.find(value.name);
        read.push_back(found == values.end() ? 0 : found->second);
    }
    return checks.done(read);
}

using Places = std::set<std::string>;

class DoneChecksTest : public QObject {
    Q_OBJECT

private slots:
    void aNewGameHasDoneNothing() {
        QCOMPARE(Done({}), Places{});
    }

    void anOpenedChestIsDone() {
        QCOMPARE(Done({ { "IsTreasureBoxOpen.16757992849254467386", 1 } }), Places{ "KF Kokiri Sword Chest" });
    }

    void aTakenTokenIsDone() {
        QCOMPARE(Done({ { "18075358844331090388", 1 } }), Places{ "Deku Tree GS Basement Gate" });
    }

    void aHouseOfSkulltulaRewardIsDoneByItsOwnFlag() {
        QCOMPARE(Done({ { "KakarikoVillage_GatheringTokenGold_GetReward20", 1 } }),
                 Places{ "Kak 20 Gold Skulltula Reward" });
    }

    // The scene after King Dodongo hands over his reward and completes the quest.
    void aBossRewardIsDoneOnceItsQuestIsComplete() {
        QCOMPARE(Done({ { "Step_Get_StoneOfFire", Murmur3("Ready") } }), Places{});
        QCOMPARE(Done({ { "Step_Get_StoneOfFire", Murmur3("Complete") } }), Places{ "King Dodongo" });
    }

    // Each win's prize follows the prizes given before, and the scene after it sets the next flag: the Bombchus set
    // ClearFirstTime, the first prize ClearSecondTime and the second prize ClearThirdTime (seen in a running game).
    void eachBowlingPrizeIsDoneByTheFlagSetAfterIt() {
        QCOMPARE(Done({ { "MiniGame_BombchuBowling_ClearFirstTime", 1 } }), Places{});
        QCOMPARE(
            Done({ { "MiniGame_BombchuBowling_ClearFirstTime", 1 }, { "MiniGame_BombchuBowling_ClearSecondTime", 1 } }),
            Places{ "Market Bombchu Bowling First Prize" });
        QCOMPARE(Done({ { "MiniGame_BombchuBowling_ClearFirstTime", 1 },
                        { "MiniGame_BombchuBowling_ClearSecondTime", 1 },
                        { "MiniGame_BombchuBowling_ClearThirdTime", 1 } }),
                 (Places{ "Market Bombchu Bowling First Prize", "Market Bombchu Bowling Second Prize" }));
    }

    // The poe collector's prize sale comes at 400 points and adds 100 more, and later sales keep adding.
    void theBigPoePrizeIsDoneOncePastItsSale() {
        QCOMPARE(Done({ { "GhostShop_CouponNum", 400 } }), Places{});
        QCOMPARE(Done({ { "GhostShop_CouponNum", 500 } }), Places{ "Market 10 Big Poes" });
        QCOMPARE(Done({ { "GhostShop_CouponNum", 900 } }), Places{ "Market 10 Big Poes" });
    }

    // Adult Anju gives only while the trade quest is at Ready, and her gift moves it on.
    void adultAnjusGiftIsDoneOnceTheTradeQuestIsPastReady() {
        QCOMPARE(Done({ { "Step_SubEvent_GetSwordBigGoron", Murmur3("Ready") } }), Places{});
        QCOMPARE(Done({ { "Step_SubEvent_GetSwordBigGoron", Murmur3("StartSubEvent") } }),
                 Places{ "Kak Anju as Adult" });
        QCOMPARE(Done({ { "Step_SubEvent_GetSwordBigGoron", Murmur3("Complete") } }), Places{ "Kak Anju as Adult" });
    }

    // Zelda's scene at the moat moves the Door of Time's quest to Step05, and the door's opening moves it on.
    void theMoatSceneIsTakenOnceTheDoorsQuestIsPastIt() {
        const DoneChecks steps = DoneChecks::Progress();
        const auto taken = [&](quint32 choice) {
            std::vector<quint32> read;
            for (const SavedValue& value : steps.values()) {
                read.push_back(value.name == "Step_DoorOfTime" ? choice : 0);
            }
            return steps.done(read);
        };
        QCOMPARE(taken(Murmur3("Step04")), Places{});
        QCOMPARE(taken(Murmur3("Step05")), Places{ "MOAT_SCENE" });
        QCOMPARE(taken(Murmur3("Complete")), Places{ "MOAT_SCENE" });
    }
};

QTEST_GUILESS_MAIN(DoneChecksTest)
#include "done_checks_test.moc"
