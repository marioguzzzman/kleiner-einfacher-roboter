"""Voice tools for Little Dog, for the xiaozhi voice assistant.

An MCP server: it tells xiaozhi which tools exist (walk, walk backward,
turn, stop, sit, stand, status). When you speak, xiaozhi picks a tool and this script sends the
matching command to the robot over WiFi (the little_dog_tuner firmware).

Don't run this file directly: run  python bridge.py  (see README.md).
Note: stdout carries the MCP messages, so nothing here may print to it.
"""
import json
import os
import sys
import urllib.error
import urllib.request

try:  # mcp 2.x
    from mcp.server.mcpserver import MCPServer as Server
except ImportError:  # mcp 1.x (the version xiaozhi's docs use)
    from mcp.server.fastmcp import FastMCP as Server

ROBOT_URL = os.environ.get("ROBOT_URL", "http://littledog.local").rstrip("/")

mcp = Server("LittleDog")


def robot(path: str) -> str:
    """Send a command to the robot and describe the result in one sentence.

    Problems come back as a sentence too (not an exception), so xiaozhi can
    say them out loud instead of a generic error.
    """
    try:
        with urllib.request.urlopen(ROBOT_URL + path, timeout=4) as r:
            return describe(json.loads(r.read().decode("utf-8")))
    except (urllib.error.URLError, OSError, ValueError) as e:
        print(f"[tools] {ROBOT_URL}{path} failed: {e}", file=sys.stderr, flush=True)
        return "I can't reach the robot. Is it switched on and on the home WiFi?"


def describe(s: dict) -> str:
    if s.get("blocked"):
        state = "stopped by an obstacle"
    elif s.get("walking"):
        state = {
            "forward": "walking forward",
            "backward": "walking backward",
            "left": "turning left",
            "right": "turning right",
        }.get(s.get("move"), "walking")
        left = s.get("stepsLeft", -1)
        if isinstance(left, int) and left > 0:
            state += f" ({left} steps to go)"
    elif s.get("sitting"):
        state = "sitting"
    else:
        state = "standing"
    dist = s.get("dist", -1)
    seen = f", nearest obstacle {dist} cm" if isinstance(dist, (int, float)) and dist > 0 else ""
    return f"The robot is {state}{seen}."


def steps_arg(steps: int) -> str:
    """0 = keep going until stop; otherwise that many full steps (1-50)."""
    return f"&n={max(1, min(50, int(steps)))}" if steps and steps > 0 else ""


@mcp.tool()
def little_dog_walk(steps: int = 0) -> str:
    """Make the Little Dog robot walk forward. steps = how many full steps
    (1-50); 0 = keep walking until told to stop. It stops by itself at obstacles."""
    return robot("/cmd?c=walk" + steps_arg(steps))


@mcp.tool()
def little_dog_walk_backward(steps: int = 3) -> str:
    """Make the Little Dog robot walk backward (back up). steps = how many full
    steps (1-50); 0 = keep going until told to stop. Works even next to an obstacle."""
    return robot("/cmd?c=back" + steps_arg(steps))


@mcp.tool()
def little_dog_turn(direction: str, steps: int = 2) -> str:
    """Turn the Little Dog robot on the spot. direction = "left" or "right".
    steps = how many full turning steps (1-50); 0 = keep turning until told to stop."""
    d = direction.strip().lower()
    if d not in ("left", "right"):
        return 'Direction must be "left" or "right".'
    return robot(f"/cmd?c={d}" + steps_arg(steps))


@mcp.tool()
def little_dog_stop() -> str:
    """Stop the Little Dog robot and stand still with its legs straight."""
    return robot("/cmd?c=stop")


@mcp.tool()
def little_dog_sit(depth: int = -1) -> str:
    """Make the Little Dog robot sit down (back lowered). depth = how low the
    back goes, 0 (barely) to 100 (lowest); leave it out to use the saved
    setting. Use stand to get up."""
    if depth >= 0:
        robot(f"/set?k=sitRear&v={max(0, min(100, int(depth)))}")
    return robot("/cmd?c=sit")


@mcp.tool()
def little_dog_stand() -> str:
    """Make the Little Dog robot stand up straight (also gets up from sitting)."""
    return robot("/cmd?c=center")


@mcp.tool()
def little_dog_status() -> str:
    """Tell what the Little Dog robot is doing and how far the nearest obstacle is."""
    return robot("/state")


if __name__ == "__main__":
    mcp.run(transport="stdio")
