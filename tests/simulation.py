"""Exercise the JSON-lines executable on a synthetic network."""
import json
import subprocess
import sys
from pathlib import Path

example = Path(__file__).resolve().parents[1] / "examples" / "run.jsonl"


def exercise(binary):
    process = subprocess.Popen([binary], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
    replies = []

    def call(op, params, ok=True):
        message = dict(protocol_version=1, event_id="demo", request_id=str(len(replies)),
                       operation=op, params=params)
        print(json.dumps(message), file=process.stdin, flush=True)
        response = json.loads(process.stdout.readline())
        assert response["ok"] == ok, response
        result = response.get("result", response.get("error"))
        replies.append(result)
        return result

    for line in example.read_text().splitlines():
        frame = json.loads(line)
        call(frame["operation"], frame["params"])
    assert replies[1]["nodes"] == [0, 2] and replies[1]["distance_m"] == 2
    assert replies[2]["nodes"] == [0, 1, 2] and replies[2]["distance_m"] == 4
    assert replies[4]["in_transit_persons"] == 1
    assert replies[5]["completed_trips"] == 3 and replies[5]["second"] == 61
    assert call("state", {}) == replies[4]
    snapshot = call("snapshot", {})
    call("step", {})
    next_snapshot = call("snapshot", {})
    assert any(p["next"] == 1 for p in next_snapshot["packets"])
    call("restore", snapshot)
    call("step", {})
    assert call("snapshot", {}) == next_snapshot
    command = {"from": 0, "to": 2, "closed": True, "command_id": "block"}
    assert call("set_closure", command) == call("set_closure", command)
    call("set_closure", dict(command, closed=False), ok=False)
    assert call("route", {"from": 0, "to": 2, "accessible": False})["nodes"] == [0, 1, 2]
    call("apply_departure", {"section_id": 0, "persons": 999, "command_id": "invalid"}, ok=False)
    correction = call("apply_observation_correction", dict(section_id=2, observed_second=2,
                      estimate_count=4, lower_bound=3, upper_bound=5, command_id="measure"))
    assert correction["redistributed_persons"] == 2
    assert call("state", {})["estimated_onsite_persons"] == 5
    call("shutdown", {})
    assert process.wait(timeout=5) == 0
    return replies


if __name__ == "__main__":
    observed = exercise(sys.argv[1])
    if len(sys.argv) == 3:
        reference = exercise(sys.argv[2])
        for result in reference:
            result.pop("expected_daily_visitors", None)
            result.pop("visitor_count_source", None)
        assert observed == reference
    print(f"{len(observed)} responses verified")
