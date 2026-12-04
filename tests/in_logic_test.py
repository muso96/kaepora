"""The places in logic for what Link holds, answered by kaepora-in-logic.

Usage: python3 -I -B tests/in_logic_test.py <kaepora-in-logic> [test name ...]
Each test names the items Link holds and reads back the shuffled places the logic lets him reach. Names are SoH's
English names.
"""

import json
import subprocess
import sys
import unittest

PROGRAM = None
SEED = "LOGIC"
# 0.9.1 leaves the Kokiri Sword in its chest unless the seed shuffles it.
CLOSED_FOREST = {"Kokiri Forest": "Closed", "Kokiri Sword": "Shuffled"}


def in_logic(*held, settings=None, seed=SEED):
    result = subprocess.run([PROGRAM, seed, json.dumps(settings or {}), *held], capture_output=True, text=True)
    assert result.returncode == 0, result.stderr
    return result.stdout.splitlines()


class InLogicTest(unittest.TestCase):
    def test_a_child_with_nothing_reaches_the_forests_chests_and_not_the_deku_tree(self):
        reached = in_logic(settings=CLOSED_FOREST)
        self.assertIn("KF Mido Top Left Chest", reached)
        self.assertIn("KF Kokiri Sword Chest", reached)
        self.assertNotIn("Deku Tree Map Chest", reached)

    def test_mido_lets_a_child_with_a_sword_and_a_shield_reach_the_deku_tree(self):
        # SoH's logic counts a shield Link owns as one he bought: a found one only lets the shop sell it.
        reached = in_logic("Kokiri Sword", "Deku Shield", "Buy Deku Shield", settings=CLOSED_FOREST)
        self.assertIn("Deku Tree Map Chest", reached)

    def test_a_place_is_in_logic_whatever_the_seed_put_there(self):
        # Two seeds place their items apart, and neither's items count: only what Link holds does.
        self.assertEqual(in_logic(settings=CLOSED_FOREST, seed="ONE"), in_logic(settings=CLOSED_FOREST, seed="TWO"))

    def test_a_step_the_game_shows_taken_counts_when_what_took_it_is_gone(self):
        # Zelda's scene at the moat needs the Spiritual Stones' bosses beaten and Zelda met, and lets the Song of Time
        # open the Door of Time. Taken in play, it counts whatever Link holds now.
        open_forest = {"Kokiri Forest": "Open", "Kokiri Sword": "Shuffled"}
        song = ("Progressive Ocarina", "Song of Time")
        self.assertNotIn("Gift from Rauru", in_logic(*song, settings=open_forest))
        self.assertIn("Gift from Rauru", in_logic(*song, "done:MOAT_SCENE", settings=open_forest))

    def test_an_unknown_step_is_refused(self):
        result = subprocess.run([PROGRAM, SEED, "{}", "done:MOAT"], capture_output=True, text=True)
        self.assertEqual(result.returncode, 2)
        self.assertIn('unknown step "MOAT"', result.stderr)

    def test_an_unknown_item_is_refused(self):
        result = subprocess.run([PROGRAM, SEED, "{}", "Kokiri Swords"], capture_output=True, text=True)
        self.assertEqual(result.returncode, 2)
        self.assertIn('unknown item "Kokiri Swords"', result.stderr)


if __name__ == "__main__":
    PROGRAM = sys.argv[1]
    unittest.main(argv=sys.argv[:1] + sys.argv[2:])
