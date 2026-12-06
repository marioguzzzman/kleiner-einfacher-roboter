# Voice control with xiaozhi

Talk to a [xiaozhi](https://docs.xiaozhi.me/en/getting-started/) voice
assistant to control Little Dog: "walk", "walk five steps", "back up",
"turn left", "stop", "sit down lower", "stand up", "what are you doing?".

```
you speak → xiaozhi device → xiaozhi.me cloud → bridge.py (your PC) → home WiFi → robot
```

xiaozhi supports MCP: you give the assistant extra tools, and it calls them
when what you say matches. `little_dog_mcp.py` defines seven tools,
each one a call to the robot's `little_dog_tuner` firmware:

| Tool | Parameters |
|---|---|
| `little_dog_walk` | `steps` (0 = until stop) |
| `little_dog_walk_backward` | `steps` (default 3) |
| `little_dog_turn` | `direction` (left/right), `steps` (default 2) |
| `little_dog_stop` | none |
| `little_dog_sit` | `depth` 0-100 (optional, else the saved pose) |
| `little_dog_stand` | none |
| `little_dog_status` | none |

xiaozhi fills in the parameters from what you say. `bridge.py` connects those tools to
your xiaozhi agent and reconnects by itself if the connection drops.

The PC has to stay on with `bridge.py` running while you use it.

## Passwords stay out of git

Three secrets, each in a file that `.gitignore` excludes. Each comes with an
`.example` copy (blank values) that is committed:

| Secret | Private file | Committed example |
|---|---|---|
| Robot's own WiFi password (`LittleDog`) | `firmware/little_dog_tuner/secrets.h` | `secrets.example.h` |
| Your home WiFi name + password | same `secrets.h` | same |
| xiaozhi MCP endpoint address | `integrations/xiaozhi/.env` | `.env.example` |

## Setup

1. **Robot on your home WiFi.** In `firmware/little_dog_tuner/secrets.h`, fill
   in `HOME_WIFI_SSID` and `HOME_WIFI_PASS`, then upload `little_dog_tuner`.
   The Serial Monitor (115200) prints `Home WiFi OK: http://<ip>`. Open
   http://littledog.local (or that IP) on the PC to check. The robot's own
   `LittleDog` network stays on as before.

   The ESP32-C3 only joins **2.4 GHz** WiFi.

2. **The endpoint.** Sign in at https://xiaozhi.me/console/, open the agent
   your device uses, then *configuration → extension capabilities → MCP
   endpoint*, and copy the address. It works like a password: keep it out of
   git, screenshots and chats.

3. **The `.env` file.** In this folder, copy `.env.example` to `.env` and paste
   the address after `MCP_ENDPOINT=`. Set `ROBOT_URL=http://<the robot's ip>`
   (from the Serial Monitor). The `littledog.local` name works, but on Windows
   looking it up can take over 10 seconds, too slow for voice commands. To
   keep the IP from changing, reserve it for the robot in your router's DHCP
   settings.

4. **Install and run** (Python 3.10 or newer), from this folder:

   ```powershell
   python -m venv .venv
   .venv\Scripts\python -m pip install -r requirements.txt
   .venv\Scripts\python bridge.py
   ```

   It prints `[bridge] connected to xiaozhi`. Keep the window open.

5. **Check.** Refresh the tool list in the xiaozhi console: the seven
   `little_dog_…` tools should appear. After changing the tools, restart
   `bridge.py` (Ctrl-C, then run it again). Then say "make the little dog walk".
   The conversation records in the console show whether a tool was called.

## Notes

- If the robot is off or unreachable, the tools answer "I can't reach the
  robot…" so xiaozhi tells you instead of failing silently. Details go to the
  bridge window.
- Adjust the sit pose with the sliders on the tuner page, then SAVE.
- Adding a tool: copy one of the `@mcp.tool()` functions in
  `little_dog_mcp.py`, give it a clear docstring (xiaozhi reads it to decide
  when to call the tool), and restart `bridge.py`.
- `bridge.py` is a small rewrite of the role `mcp_pipe.py` plays in xiaozhi's
  official example ([78/mcp-calculator](https://github.com/78/mcp-calculator)).
