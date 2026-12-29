"""Measure how closing the shortcut affects a synthetic arrival curve."""
import argparse
import json
import subprocess
from pathlib import Path


def arrivals(binary, people, closed):
    example = Path(__file__).with_name("examples") / "run.jsonl"
    init = json.loads(example.read_text(encoding="utf-8").splitlines()[0])
    init["params"]["nodes"][0]["initial_persons"] = people
    frames = [init]

    def add(op, **params):
        frames.append(dict(init, request_id=str(len(frames)), operation=op, params=params))

    add("set_closure", **{"from": 0, "to": 2}, closed=closed, command_id="shortcut")
    add("apply_demand", **{"from": 0, "to": 2}, persons=people, command_id="trip")
    for _ in range(people + 20):
        add("step")
    payload = "".join(json.dumps(f) + "\n" for f in frames)
    result = subprocess.run([binary], input=payload, text=True, capture_output=True,
                            timeout=30, check=True)
    replies = [json.loads(line) for line in result.stdout.splitlines()]
    if len(replies) != len(frames):
        raise RuntimeError("Incomplete simulation")
    for frame, reply in zip(frames, replies):
        if not reply["ok"] or reply["request_id"] != frame["request_id"]:
            raise RuntimeError(reply)
    counts = [reply["result"]["completed_trips"] for reply in replies[2:]]
    if counts != sorted(counts) or counts[0] != 0 or counts[-1] != people:
        raise RuntimeError("Invalid or unfinished arrival curve")
    return counts[:counts.index(people) + 1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("--people", type=int, default=30)
    parser.add_argument("--csv", action="store_true")
    args = parser.parse_args()
    if not 1 <= args.people <= 500:
        parser.error("choose 1 to 500 people")
    curves = [arrivals(args.binary.resolve(), args.people, closed) for closed in (False, True)]
    if args.csv:
        print("second,open,closed")
        for t in range(max(map(len, curves))):
            print(t, *(curve[min(t, len(curve)-1)] for curve in curves), sep=",")
        return
    print("Shortcut    First    Half    All")
    for name, curve in zip(("Open", "Closed"), curves):
        times = [next(t for t, n in enumerate(curve) if n >= goal)
                 for goal in (1, (args.people + 1)//2, args.people)]
        print(f"{name:9} {times[0]:7}s {times[1]:6}s {times[2]:5}s")


if __name__ == "__main__":
    main()
