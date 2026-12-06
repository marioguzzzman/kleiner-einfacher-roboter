"""Connects the Little Dog tools to your xiaozhi agent.

xiaozhi.me gives each agent an "MCP endpoint" (a WebSocket address). This
script connects to it and passes messages to and from little_dog_mcp.py.
Keep it running while you talk to xiaozhi; it reconnects by itself.

Settings come from a .env file next to this script (git ignores it):
    MCP_ENDPOINT=wss://...      from the xiaozhi.me console
    ROBOT_URL=http://littledog.local
"""
import asyncio
import os
import sys
from pathlib import Path

import websockets

HERE = Path(__file__).resolve().parent
TOOLS = HERE / "little_dog_mcp.py"


def load_env(path: Path) -> None:
    """Read KEY=value lines into the environment (already-set values win)."""
    if not path.exists():
        return
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#") or "=" not in line:
            continue
        key, value = line.split("=", 1)
        os.environ.setdefault(key.strip(), value.strip().strip('"').strip("'"))


def log(msg: str) -> None:
    print(f"[bridge] {msg}", file=sys.stderr, flush=True)


async def run_once(endpoint: str) -> None:
    async with websockets.connect(endpoint, ping_interval=20) as ws:
        log("connected to xiaozhi")
        proc = await asyncio.create_subprocess_exec(
            sys.executable, str(TOOLS),
            stdin=asyncio.subprocess.PIPE,
            stdout=asyncio.subprocess.PIPE,
            env=os.environ.copy(),
        )

        async def ws_to_tools():
            async for msg in ws:
                if isinstance(msg, bytes):
                    msg = msg.decode("utf-8")
                proc.stdin.write(msg.rstrip("\n").encode("utf-8") + b"\n")
                await proc.stdin.drain()

        async def tools_to_ws():
            while True:
                line = await proc.stdout.readline()
                if not line:
                    raise RuntimeError("tool server stopped")
                await ws.send(line.decode("utf-8").rstrip("\n"))

        try:
            tasks = [asyncio.create_task(ws_to_tools()), asyncio.create_task(tools_to_ws())]
            done, pending = await asyncio.wait(tasks, return_when=asyncio.FIRST_COMPLETED)
            for t in pending:
                t.cancel()
            for t in done:
                t.result()
        finally:
            if proc.returncode is None:
                proc.kill()
                await proc.wait()


async def main() -> None:
    load_env(HERE / ".env")
    endpoint = os.environ.get("MCP_ENDPOINT", "").strip()
    if not endpoint:
        sys.exit("MCP_ENDPOINT is missing. Copy .env.example to .env and paste "
                 "the address from the xiaozhi.me console.")
    log(f"robot at {os.environ.get('ROBOT_URL', 'http://littledog.local')}")
    delay = 1
    while True:
        try:
            await run_once(endpoint)
            delay = 1
        except Exception as e:  # network drop, server restart, ...
            log(f"disconnected ({type(e).__name__}: {e}); retrying in {delay}s")
        await asyncio.sleep(delay)
        delay = min(delay * 2, 60)


if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        log("stopped")
