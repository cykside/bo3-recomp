#!/usr/bin/env python3
"""relay_notify: Discord messages about a public mw2-relay, from its live counts (docs/relay.md, "Live counts").

  DISCORD_RELAY_WEBHOOK=https://discord.com/api/webhooks/... \\
    python3 relay_notify.py [--stats http://127.0.0.1:3077/stats] [--state FILE] [--milestones 5,10,20,50,100]
                            [--dry-run]

Run every few minutes (mw3-relay-notify.timer). Each run reads the counts once and says, at most:

- the daily summary, once the relay's UTC day has turned: the most players at once that day, for each game and
  for all of them together. This script keeps the highest it saw of each day itself, so a relay restarted during
  the day loses nothing it had already counted;
- a milestone, the first time a game reaches each of --milestones players at once (ever, as the state file knows).

It says nothing of any one player: the counts hold no id, address or name. Whether the relay is up is told from
outside the VM (the heartbeat workflow), so that a VM that is down is told too. A message that Discord does not take
is said again on the next run. The webhook comes from the environment only and is never printed.
Exit status: 0 done, 1 the counts could not be read or a message not sent, 2 no webhook (without --dry-run).
"""
import argparse
import datetime
import json
import os
import sys
import tempfile
import urllib.error
import urllib.request

WEBHOOK_PREFIXES = ("https://discord.com/api/webhooks/", "https://discordapp.com/api/webhooks/")
USER_AGENT = "mw3-relay-notify (https://yassin.app/ports/, 1)"
DEFAULT_MILESTONES = (5, 10, 20, 50, 100)
DAYS_KEPT = 3


def read_stats(url, timeout=5.0):
    """The relay's live counts as a dict; raises OSError or ValueError when they cannot be read."""
    with urllib.request.urlopen(urllib.request.Request(url, headers={"User-Agent": USER_AGENT}), timeout=timeout) as answer:
        stats = json.load(answer)
    if not isinstance(stats, dict) or stats.get("v") != 1 or not isinstance(stats.get("games"), list):
        raise ValueError("not the relay's live counts")
    return stats


def previous_day(day):
    return (datetime.date.fromisoformat(day) - datetime.timedelta(days=1)).isoformat()


def remember_peaks(state, stats):
    """Keeps, for the relay's day and the one before, the highest peak of each game and of all seen so far."""
    peaks = state.setdefault("peaks", {})
    day = stats["day"]
    for which, field in ((day, "peakToday"), (previous_day(day), "peakYesterday")):
        held = peaks.setdefault(which, {"games": [], "total": 0})
        known = {game["game"]: game for game in held["games"]}
        for game in stats["games"]:
            entry = known.get(game["game"])
            if entry is None:
                entry = known[game["game"]] = {"game": game["game"], "name": game["name"], "peak": 0}
                held["games"].append(entry)
            entry["peak"] = max(entry["peak"], int(game.get(field, 0)))
        held["total"] = max(held["total"], int(stats["total"].get(field, 0)))


def summary_text(day, peaks):
    games = ", ".join(f"{game['name']} {game['peak']}" for game in peaks["games"])
    return f"**MW3 relay, {day} (UTC)**: most players at once: {games}; all games together {peaks['total']}."


def due_messages(state, stats, milestones):
    """[(key, text)] of what this run should say. `key` marks it as said in the state once Discord took it."""
    due = []
    day = stats["day"]
    reported = state.get("reported")
    if reported is None:
        state["reported"] = previous_day(day)  # the first run starts from today: nothing older is known
    elif reported < previous_day(day):
        # The last day summed up is older than yesterday: each day since then that this script saw.
        for which in sorted(state.get("peaks", {})):
            if reported < which < day:
                due.append((("day", which), summary_text(which, state["peaks"][which])))
    # From the highest of today this script saw, which a relay restarted since does not lower.
    reached = state.setdefault("milestones", {})
    for game in state["peaks"][day]["games"]:
        passed = [mark for mark in milestones if reached.get(game["game"], 0) < mark <= game["peak"]]
        if passed:
            due.append((("milestone", game["game"], passed[-1]),
                        f"**{game['name']}** reached {passed[-1]} players at once on the relay for the first time."))
    return due


def mark_said(state, key):
    if key[0] == "day":
        state["reported"] = max(state.get("reported", ""), key[1])
    else:
        _, game, mark = key
        state["milestones"][game] = max(state["milestones"].get(game, 0), mark)


def forget_old_days(state, day):
    keep = {day, previous_day(day)}
    oldest = (datetime.date.fromisoformat(day) - datetime.timedelta(days=DAYS_KEPT)).isoformat()
    state["peaks"] = {which: held for which, held in state.get("peaks", {}).items()
                      if which in keep or (which > state.get("reported", "") and which >= oldest)}


def post(webhook, text, timeout=10.0):
    body = json.dumps({"content": text, "username": "MW3 relay", "allowed_mentions": {"parse": []}}).encode()
    request = urllib.request.Request(webhook, data=body, method="POST",
                                     headers={"Content-Type": "application/json", "User-Agent": USER_AGENT})
    with urllib.request.urlopen(request, timeout=timeout) as answer:
        return 200 <= answer.status < 300


def load_state(path):
    try:
        with open(path, encoding="utf-8") as file:
            state = json.load(file)
        return state if isinstance(state, dict) else {}
    except (OSError, ValueError):
        return {}


def save_state(path, state):
    folder = os.path.dirname(os.path.abspath(path))
    with tempfile.NamedTemporaryFile("w", encoding="utf-8", dir=folder, delete=False) as file:
        json.dump(state, file, sort_keys=True)
    os.replace(file.name, path)


def run(stats, state, milestones, send):
    """Says what is due with `send(text) -> bool` and updates `state`; True when all of it was sent."""
    remember_peaks(state, stats)
    ok, days_held = True, False
    for key, text in due_messages(state, stats, milestones):
        if key[0] == "day" and days_held:
            continue  # the days go in order: once one is not taken, the later ones wait for the next run
        if send(text):
            mark_said(state, key)
        else:
            ok = False
            days_held = days_held or key[0] == "day"
    forget_old_days(state, stats["day"])
    return ok


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--stats", default="http://127.0.0.1:3077/stats")
    parser.add_argument("--state", default=os.path.join(os.environ.get("STATE_DIRECTORY", "."), "state.json"))
    parser.add_argument("--milestones", default=",".join(map(str, DEFAULT_MILESTONES)),
                        type=lambda text: sorted({int(mark) for mark in text.split(",") if mark.strip()}))
    parser.add_argument("--dry-run", action="store_true", help="print the messages instead of sending them")
    args = parser.parse_args(argv)

    webhook = os.environ.get("DISCORD_RELAY_WEBHOOK", "").strip()
    if args.dry_run:
        def send(text):
            print(text)
            return True
    elif not webhook.startswith(WEBHOOK_PREFIXES):
        print("relay_notify: DISCORD_RELAY_WEBHOOK is not set to a Discord webhook", file=sys.stderr)
        return 2
    else:
        def send(text):
            try:
                return post(webhook, text)
            except (OSError, ValueError) as error:  # never the URL: urllib's errors do not hold it, the reason does
                print(f"relay_notify: Discord did not take a message: {getattr(error, 'code', '')} "
                      f"{getattr(error, 'reason', type(error).__name__)}", file=sys.stderr)
                return False

    try:
        stats = read_stats(args.stats)
    except (OSError, ValueError) as error:
        print(f"relay_notify: cannot read {args.stats}: {error}", file=sys.stderr)
        return 1
    state = load_state(args.state)
    ok = run(stats, state, args.milestones, send)
    if not args.dry_run:
        save_state(args.state, state)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
