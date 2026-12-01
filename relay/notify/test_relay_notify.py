"""Tests of relay_notify.py: python3 -m unittest discover relay/notify"""
import json
import os
import tempfile
import threading
import unittest
from http.server import BaseHTTPRequestHandler, HTTPServer
from unittest import mock

import relay_notify

NAMES = (("mw3", "Modern Warfare 3"), ("mw2", "Modern Warfare 2"), ("cod4", "Call of Duty 4: Modern Warfare"),
         ("aw", "Advanced Warfare"))


def stats(day, players=None, today=None, yesterday=None, total=None):
    """The relay's counts on `day`: dicts of game -> players now, peak today, peak yesterday."""
    players, today, yesterday = players or {}, today or {}, yesterday or {}
    games = [{"game": key, "name": name, "players": players.get(key, 0), "lobbies": 0,
              "peakToday": today.get(key, players.get(key, 0)), "peakYesterday": yesterday.get(key, 0)}
             for key, name in NAMES]
    total = total or {}
    return {"v": 1, "sampled": 0, "every": 30, "day": day, "games": games,
            "total": {"players": sum(players.values()), "lobbies": 0,
                      "peakToday": total.get("today", sum(today.values()) or sum(players.values())),
                      "peakYesterday": total.get("yesterday", sum(yesterday.values()))}}


class Sent:
    def __init__(self, works=True):
        self.texts, self.works = [], works

    def __call__(self, text):
        self.texts.append(text)
        return self.works


class Run(unittest.TestCase):
    def test_first_run_says_nothing_then_the_day_is_summed_up_once_it_ends(self):
        state, sent = {}, Sent()
        self.assertTrue(relay_notify.run(stats("2026-12-01", {"mw3": 2}), state, [5], sent))
        self.assertEqual(sent.texts, [])
        relay_notify.run(stats("2026-12-01", {"mw3": 1}, today={"mw3": 4, "mw2": 1}), state, [5], sent)
        self.assertEqual(sent.texts, [])
        relay_notify.run(stats("2026-12-02", yesterday={"mw3": 4, "mw2": 1}, total={"yesterday": 5}), state, [50], sent)
        self.assertEqual(sent.texts, ["**MW3 relay, 2026-12-01 (UTC)**: most players at once: Modern Warfare 3 4, "
                                      "Modern Warfare 2 1, Call of Duty 4: Modern Warfare 0, Advanced Warfare 0; "
                                      "all games together 5."])
        relay_notify.run(stats("2026-12-02"), state, [50], sent)
        self.assertEqual(len(sent.texts), 1, "a day is summed up once")

    def test_a_relay_restarted_during_the_day_loses_nothing_seen_before(self):
        state, sent = {}, Sent()
        relay_notify.run(stats("2026-12-01", {"mw3": 6}), state, [], sent)
        # Restarted: its peak starts again from nothing, and so does its yesterday after midnight.
        relay_notify.run(stats("2026-12-01", {"mw3": 1}), state, [], sent)
        relay_notify.run(stats("2026-12-02"), state, [], sent)
        self.assertEqual(len(sent.texts), 1)
        self.assertIn("Modern Warfare 3 6,", sent.texts[0])
        self.assertIn("all games together 6.", sent.texts[0])

    def test_a_milestone_is_said_once_and_only_the_highest_passed(self):
        state, sent = {}, Sent()
        relay_notify.run(stats("2026-12-01", {"mw3": 12}), state, [5, 10, 20], sent)
        self.assertEqual(sent.texts, ["**Modern Warfare 3** reached 10 players at once on the relay for the first time."])
        relay_notify.run(stats("2026-12-01", {"mw3": 3}, today={"mw3": 12}), state, [5, 10, 20], sent)
        relay_notify.run(stats("2026-12-03", {"mw3": 11}), state, [5, 10, 20], sent)
        self.assertEqual([text for text in sent.texts if "reached" in text], sent.texts[:1], "not again on another day either")

    def test_what_discord_did_not_take_is_said_on_the_next_run(self):
        state = {}
        relay_notify.run(stats("2026-12-01", {"mw2": 2}), state, [], Sent())
        failing = Sent(works=False)
        self.assertFalse(relay_notify.run(stats("2026-12-02", {"mw2": 5}), state, [5], failing))
        self.assertEqual(len(failing.texts), 2, "the summary and the milestone were tried")
        working = Sent()
        self.assertTrue(relay_notify.run(stats("2026-12-02", {"mw2": 1}), state, [5], working))
        self.assertEqual(len(working.texts), 2)
        self.assertIn("2026-12-01", working.texts[0])
        self.assertIn("reached 5", working.texts[1])

    def test_days_after_a_gap_are_summed_up_in_order_and_old_ones_forgotten(self):
        state, sent = {}, Sent()
        relay_notify.run(stats("2026-12-01", {"aw": 1}), state, [], sent)
        relay_notify.run(stats("2026-12-02", {"aw": 2}), state, [], sent)
        relay_notify.run(stats("2026-12-04", {"aw": 3}), state, [], sent)
        self.assertEqual([text.split(" (UTC)")[0] for text in sent.texts],
                         ["**MW3 relay, 2026-12-01", "**MW3 relay, 2026-12-02", "**MW3 relay, 2026-12-03"])
        self.assertEqual(sorted(state["peaks"]), ["2026-12-03", "2026-12-04"])

    def test_the_state_holds_no_more_than_counts(self):
        state = {}
        relay_notify.run(stats("2026-12-01", {"mw3": 2}), state, [1], Sent())
        text = json.dumps(state)
        for word in ("address", "id\"", "token", "webhook", "http"):
            self.assertNotIn(word, text)


class Main(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory()
        self.state = os.path.join(self.folder.name, "state.json")
        page = json.dumps(stats("2026-12-01", {"mw3": 7})).encode()

        class Handler(BaseHTTPRequestHandler):
            def do_GET(self):
                self.send_response(200)
                self.send_header("Content-Type", "application/json")
                self.end_headers()
                self.wfile.write(page)

            def log_message(self, *arguments):
                pass

        self.server = HTTPServer(("127.0.0.1", 0), Handler)
        threading.Thread(target=self.server.serve_forever, daemon=True).start()
        self.url = f"http://127.0.0.1:{self.server.server_port}/stats"

    def tearDown(self):
        self.server.shutdown()
        self.server.server_close()
        self.folder.cleanup()

    def test_no_webhook_is_refused_and_a_foreign_one_too(self):
        for value in ("", "https://example.com/api/webhooks/1/x"):
            with mock.patch.dict(os.environ, {"DISCORD_RELAY_WEBHOOK": value}):
                self.assertEqual(relay_notify.main(["--stats", self.url, "--state", self.state]), 2)

    def test_posts_to_the_webhook_and_keeps_the_state(self):
        posted = []
        with mock.patch.dict(os.environ, {"DISCORD_RELAY_WEBHOOK": "https://discord.com/api/webhooks/1/secret"}), \
                mock.patch.object(relay_notify, "post", lambda webhook, text: posted.append((webhook, text)) or True):
            self.assertEqual(relay_notify.main(["--stats", self.url, "--state", self.state, "--milestones", "5"]), 0)
        self.assertEqual(posted, [("https://discord.com/api/webhooks/1/secret",
                                   "**Modern Warfare 3** reached 5 players at once on the relay for the first time.")])
        with open(self.state, encoding="utf-8") as file:
            self.assertEqual(json.load(file)["milestones"], {"mw3": 5})

    def test_counts_that_cannot_be_read_fail_the_run(self):
        with mock.patch.dict(os.environ, {"DISCORD_RELAY_WEBHOOK": "https://discord.com/api/webhooks/1/x"}):
            self.assertEqual(relay_notify.main(["--stats", "http://127.0.0.1:9/stats", "--state", self.state]), 1)

    def test_a_failed_post_names_no_webhook(self):
        error = OSError("refused")
        with mock.patch.dict(os.environ, {"DISCORD_RELAY_WEBHOOK": "https://discord.com/api/webhooks/1/secret"}), \
                mock.patch.object(relay_notify, "post", side_effect=error), \
                mock.patch("sys.stderr") as stderr:
            self.assertEqual(relay_notify.main(["--stats", self.url, "--state", self.state, "--milestones", "5"]), 1)
        said = "".join(call.args[0] for call in stderr.write.call_args_list)
        self.assertIn("did not take", said)
        self.assertNotIn("secret", said)


if __name__ == "__main__":
    unittest.main()
