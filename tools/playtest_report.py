#!/usr/bin/env python3
"""Run the Monte Carlo bots and write the playtest dashboard to docs/playtest/.

Usage (from the repository root):
    python3 tools/playtest_report.py            # 2 000 runs per row
    RUNS=200 python3 tools/playtest_report.py   # quick pass

Needs: a C++ compiler (builds test/mc) and matplotlib for the charts.
Writes docs/playtest/README.md, the charts beside it, and the raw bot
output in docs/playtest/raw/.
"""
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from datetime import date

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "docs", "playtest")
RAW = os.path.join(OUT, "raw")
RUNS = int(os.environ.get("RUNS", "2000"))
MC = os.path.join(ROOT, "test", "mc")
BOTS = ["novice", "average", "drifter", "expert"]
BUILDS = ["even", "engine", "chassis", "arsenal", "none"]
COLORS = {"novice": "#8fb3d9", "average": "#2f6db5", "drifter": "#e08a2c", "expert": "#2d8a4e"}


def run(args, name):
    text = subprocess.run([MC] + args, capture_output=True, text=True, check=True).stdout
    with open(os.path.join(RAW, name + ".txt"), "w") as f:
        f.write(text)
    return text


def parse(text):
    first = text.splitlines()[0]
    m = re.search(r"(\d+) runs: last race ([\d.]+) on average, (\d+) s a race, ([\d.]+)% of it in the sand, (\d+)% close", first)
    res = {"runs": int(m.group(1)), "last": float(m.group(2)), "secs": int(m.group(3)),
           "sand": float(m.group(4)), "close": int(m.group(5))}
    m = re.search(r"([\d.]+) damage taken a race, ([\d.]+) rivals wrecked", text)
    res["damage"], res["wrecked"] = float(m.group(1)), float(m.group(2))
    m = re.search(r"([\d.]+) scrap a race, ([\d.]+) hull points mended a run, ([\d.]+) levels bought", text)
    res["scrap"], res["levels"] = float(m.group(1)), float(m.group(3))
    m = re.search(r"hits per use: (.*)", text)
    res["hits"] = dict((k, float(v)) for k, v in re.findall(r"(\w+) ([\d.]+)", m.group(1)))
    rows = []
    for line in text.splitlines():
        m = re.match(r"\s+(\d+)\s+(\d+)\s+(\d+)%\s+(\d+)%\s+(\d+)%\s+(\d+)%\s+(\d+)%(\s+duel)?", line)
        if m:
            g = [int(x) for x in m.groups()[:7]]
            rows.append({"race": g[0], "runs": g[1], "p": g[2:7], "duel": bool(m.group(8))})
    res["rows"] = rows
    res["perks"] = [(n.strip(), float(v), int(c)) for n, v, c in
                    re.findall(r"([a-z][a-z ]+?)\s+([\d.]+) \(\s*(\d+) runs\)", text)]
    return res


def reach_curve(bot, runs):
    """Share of runs that start each race, from the bots' one-line-a-race CSV."""
    text = subprocess.run([MC, "--runs", str(runs), "--bot", bot, "--csv"],
                          capture_output=True, text=True, check=True).stdout
    last = {}
    for line in text.splitlines()[1:]:
        seed, race = line.split(",")[:2]
        last[seed] = max(last.get(seed, 0), int(race))
    top = max(last.values())
    xs = list(range(1, top + 2))
    ys = [100.0 * sum(1 for v in last.values() if v >= x) / len(last) for x in xs]
    return xs, ys


def main():
    os.makedirs(RAW, exist_ok=True)
    subprocess.run(["make", "-s", "-C", os.path.join(ROOT, "test"), "mc"], check=True)
    n = str(RUNS)
    # Every row is its own process, so run as many at once as there are cores.
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        perks = pool.submit(run, ["--runs", str(RUNS * 2), "--bot", "average", "--perks"], "perks_average")
        bots = {b: pool.submit(run, ["--runs", n, "--bot", b], "bot_" + b) for b in BOTS}
        curves = {b: pool.submit(reach_curve, b, RUNS) for b in BOTS}
        builds = {b: pool.submit(run, ["--runs", n, "--bot", "average", "--build", b], "build_" + b) for b in BUILDS}
        bots = {b: parse(f.result()) for b, f in bots.items()}
        builds = {b: parse(f.result()) for b, f in builds.items()}
        curves = {b: f.result() for b, f in curves.items()}
        perks = parse(perks.result())
    commit = subprocess.run(["git", "-C", ROOT, "rev-parse", "--short", "HEAD"],
                            capture_output=True, text=True).stdout.strip()

    plt.rcParams.update({"font.size": 10, "axes.spines.top": False, "axes.spines.right": False})

    # 1. How far runs get, per bot.
    fig, ax = plt.subplots(figsize=(7.5, 3.6))
    for b in BOTS:
        xs, ys = curves[b]
        ax.step(xs, ys, where="post", label=f"{b} (last race {bots[b]['last']})", color=COLORS[b], lw=2)
    ax.set_xlabel("Race")
    ax.set_ylabel("Runs still going (%)")
    ax.set_xlim(1, None)
    ax.set_ylim(0, 102)
    ax.set_title("How far runs get, per bot")
    ax.legend(frameon=False, fontsize=9)
    fig.tight_layout()
    fig.savefig(os.path.join(OUT, "runs_by_race.png"), dpi=110)
    plt.close(fig)

    # 2. Places in the first ten races, average bot.
    rows = [r for r in bots["average"]["rows"] if r["race"] <= 10 and r["runs"] >= 20]
    fig, ax = plt.subplots(figsize=(7.5, 3.4))
    labels = ["1st", "2nd", "3rd", "4th", "wrecked"]
    shades = ["#2d8a4e", "#7fbf7f", "#e8c34a", "#e08a2c", "#c0392b"]
    bottom = [0] * len(rows)
    xs = [f"{r['race']}{' duel' if r['duel'] else ''}" for r in rows]
    for i, lab in enumerate(labels):
        vals = [r["p"][i] for r in rows]
        ax.bar(xs, vals, bottom=bottom, label=lab, color=shades[i])
        bottom = [a + b for a, b in zip(bottom, vals)]
    ax.set_ylabel("Share of runs (%)")
    ax.set_xlabel("Race")
    ax.set_title("Average bot: where it finishes, race by race")
    ax.legend(frameon=False, ncol=5, fontsize=9, loc="upper center", bbox_to_anchor=(0.5, -0.22))
    fig.tight_layout()
    fig.savefig(os.path.join(OUT, "places_average.png"), dpi=110)
    plt.close(fig)

    # 3. Garage builds against an even build.
    even = builds["even"]["last"]
    fig, ax = plt.subplots(figsize=(7.5, 3.0))
    vals = [builds[b]["last"] for b in BUILDS]
    ax.barh(BUILDS, vals, zorder=2, color=["#2f6db5" if b == "even" else "#8fb3d9" for b in BUILDS])
    ax.axvspan(even * 0.75, even * 1.25, color="#e8c34a", alpha=0.35, label="within 25% of even", zorder=0)
    for i, v in enumerate(vals):
        ax.text(v + 0.05, i, f"{v}", va="center", fontsize=9)
    ax.invert_yaxis()
    ax.set_xlabel("Last race reached, on average (average bot)")
    ax.set_title("What the garage build is worth")
    ax.legend(frameon=False, fontsize=9, loc="lower right")
    fig.tight_layout()
    fig.savefig(os.path.join(OUT, "builds.png"), dpi=110)
    plt.close(fig)

    # The page.
    L = []
    L.append("# Dust 'n Rust: playtest dashboard\n")
    L.append(f"Monte Carlo bots on commit `{commit}`, {date.today().isoformat()}: {RUNS:,} runs per bot and per "
             f"build, {RUNS * 2:,} for the perks. Made by `tools/playtest_report.py`; the raw bot output is in "
             "[`raw/`](raw/). The bots steer worse than people do, so use these numbers to compare versions of "
             "the game, not to predict how far you will get.\n")
    L.append("## At a glance\n")
    L.append("| Bot | Last race (average) | Seconds a race | Time in the sand | Damage taken a race | Rivals wrecked a race | Garage levels bought a run |")
    L.append("|---|---|---|---|---|---|---|")
    for b in BOTS:
        r = bots[b]
        L.append(f"| {b} | **{r['last']}** | {r['secs']} | {r['sand']}% | {r['damage']} | {r['wrecked']} | {r['levels']} |")
    L.append("")
    L.append("Targets from `CLAUDE.md`: the average bot near race 5.5, and no single upgrade tree more than about "
             "25% above or below an even build.\n")
    L.append("## How far runs get\n")
    L.append("![Share of runs still going at each race, per bot](runs_by_race.png)\n")
    L.append("A run ends when the rig is wrecked or comes last. Every 4th race is a warlord duel. The bots stop after "
             "race 30, so the expert's drop at the end is that limit, and its average would be a little higher without it.\n")
    L.append("## Places, race by race (average bot)\n")
    L.append("![Average bot's places in races 1 to 10](places_average.png)\n")
    L.append("| Race | Runs | 1st | 2nd | 3rd | 4th | Wrecked |")
    L.append("|---|---|---|---|---|---|---|")
    for r in bots["average"]["rows"]:
        if r["runs"] < 20:
            continue
        name = f"{r['race']} (duel)" if r["duel"] else str(r["race"])
        L.append(f"| {name} | {r['runs']} | " + " | ".join(f"{p}%" for p in r["p"]) + " |")
    L.append("")
    L.append("## Garage builds\n")
    L.append("![Last race reached by each garage build](builds.png)\n")
    L.append("| Build | Last race | vs even |")
    L.append("|---|---|---|")
    for b in BUILDS:
        v = builds[b]["last"]
        L.append(f"| {b} | {v} | {100 * (v - even) / even:+.0f}% |")
    L.append("")
    L.append("## Perks (average bot)\n")
    L.append("The last race reached by runs that took each perk, with the number of runs. Perks deeper in a tree "
             "are only bought by runs that already got far, so compare each perk with the other side of its fork "
             "(the pairs in each row), not down the table.\n")
    L.append("| Perk | Last race | Runs | Fork partner | Last race | Runs |")
    L.append("|---|---|---|---|---|---|")
    p = perks["perks"]
    for i in range(0, len(p) - 1, 2):
        a, b = p[i], p[i + 1]
        L.append(f"| {a[0]} | {a[1]} | {a[2]} | {b[0]} | {b[1]} | {b[2]} |")
    L.append("")
    L.append("## Weapons: hits per use (average bot)\n")
    L.append("| " + " | ".join(perks["hits"].keys()) + " |")
    L.append("|" + "---|" * len(perks["hits"]))
    L.append("| " + " | ".join(str(v) for v in perks["hits"].values()) + " |")
    L.append("")
    L.append("## The bots\n")
    L.append("- **novice:** reacts after 5 frames, never drifts, often fumbles.")
    L.append("- **average:** 3 frames, drifts half the bends, fumbles now and then.")
    L.append("- **drifter:** drifts every bend with a person's reactions (used to tune drifting).")
    L.append("- **expert:** 1 frame, drifts every bend, no fumbles.")
    L.append("")
    L.append("They steer like the rivals, but late and clumsily, use items as the rivals do, and shop in the "
             "garage by the build named. Source: `test/montecarlo.cpp`.\n")
    with open(os.path.join(OUT, "README.md"), "w") as f:
        f.write("\n".join(L))
    print("wrote", os.path.relpath(OUT, ROOT))


if __name__ == "__main__":
    sys.exit(main())
