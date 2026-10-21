"""Generate docs/DW3000_API.md from the vendored DW3000 driver headers.

Reads each public function declaration in lib/Dw3000/src/*.h together with
the /*! ... */ doc comment directly above it, and writes a Markdown
reference: signature, short description, parameters, return value, whether
the library implements it, and whether this project's sources call it.

Run from the platformio/ folder:
    python scripts/gen_dw3000_api_md.py
"""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LIB = ROOT / "lib" / "Dw3000" / "src"
SRC = ROOT / "src"
OUT = ROOT / "docs" / "DW3000_API.md"

# Headers with callable API, in reading order, with a section title.
HEADERS = [
    ("dw3000_device_api.h", "Device driver API (`dwt_*`)"),
    ("dw3000_shared_functions.h", "Shared helper functions"),
    ("dw3000_port.h", "Arduino port: SPI, reset, IRQ"),
    ("dw3000_uart.h", "Serial output helpers"),
    ("dw3000_mac_802_15_4.h", "IEEE 802.15.4 MAC helpers"),
]

# Order in which a ranging node calls the functions it uses.
USE_ORDER = [
    "UART_init", "spiBegin", "spiSelect", "dwt_softreset", "dwt_checkidlerc",
    "dwt_initialise", "dwt_setleds", "dwt_configure", "dwt_configuretxrf",
    "dwt_setrxantennadelay", "dwt_settxantennadelay", "dwt_setlnapamode",
    "dwt_setrxtimeout", "dwt_rxenable", "dwt_read32bitreg", "dwt_write32bitreg",
    "dwt_readrxdata", "dwt_writetxdata", "dwt_writetxfctrl", "dwt_starttx",
    "dwt_setdelayedtrxtime", "dwt_setrxaftertxdelay", "dwt_readtxtimestamplo32",
    "dwt_readrxtimestamplo32", "dwt_readclockoffset", "get_rx_timestamp_u64",
    "resp_msg_set_ts", "resp_msg_get_ts", "test_run_info",
]

ARGS = r"\([^;{)]*(?:\([^)]*\)[^;{)]*)*\)"
DECL_RE = re.compile(
    r"(?P<comment>/\*!.*?\*/\s*)?"                     # doc comment right above (optional)
    r"^(?P<decl>(?!static\b)(?!typedef\b)(?!#)"        # public declarations only
    r"[A-Za-z_][\w \t\*]*?\b(?P<name>\w+)\s*" + ARGS + r"\s*;)",
    re.S | re.M,
)
BODY_RE = re.compile(r"\b(\w+)\s*" + ARGS + r"\s*\{")
MACRO_RE = re.compile(r"^#define\s+(dwt_\w+)\(([^)]*)\)\s+(.+)$", re.M)
KEYWORDS = {"if", "while", "for", "return", "sizeof", "switch"}


def comment_lines(comment):
    lines = []
    for line in comment.splitlines():
        line = line.strip()
        line = re.sub(r"^/\*!-*", "", line)
        line = re.sub(r"\*/$", "", line)
        line = re.sub(r"^\*+ ?", "", line)
        lines.append(line.rstrip())
    return lines


def parse_comment(comment):
    """Return (brief, params, returns); params keep their continuation lines."""
    if not comment:
        return "", [], ""
    brief, params, returns = [], [], []
    mode = None
    for line in comment_lines(comment):
        low = line.lower().rstrip(":")
        if line.startswith("@fn"):
            continue
        if line.startswith("@brief"):
            mode = "brief"
            line = line[len("@brief"):].strip()
        elif line.startswith("@param"):
            mode = "param"
            params.append([line[len("@param"):].strip()])
            continue
        elif line.startswith("@return") or low.startswith("return "):
            mode = "return"
            line = re.sub(r"^@?return:?", "", line, flags=re.I).strip()
        elif low in ("input parameters", "output parameters"):
            mode = None
            continue
        elif not line:
            if mode == "brief" and brief:
                mode = None
            continue

        if mode == "brief":
            brief.append(line)
        elif mode == "param" and params:
            params[-1].append(line)
        elif mode == "return" and line:
            returns.append(line)

    # Drop a heading-only first line such as "DW3000 API Functions".
    if len(brief) > 1 and not brief[0].endswith((".", ":")) and brief[1].startswith("This"):
        brief = brief[1:]
    return " ".join(brief).strip(), params, " ".join(returns).strip()


def short(text, sentences=2):
    return " ".join(re.split(r"(?<=[.!?])\s+", text)[:sentences]).strip()


def read(path):
    return path.read_text(encoding="utf-8", errors="replace")


def strip_comments(code):
    code = re.sub(r"/\*.*?\*/", " ", code, flags=re.S)
    return re.sub(r"//[^\n]*", "", code)


def anchor(text):
    return re.sub(r"[^a-z0-9 _-]", "", text.lower()).replace(" ", "-")


def main():
    used = set(re.findall(r"\b(\w+)\s*\(", "\n".join(read(p) for p in SRC.rglob("*.cpp"))))
    implemented = set(BODY_RE.findall(strip_comments("\n".join(read(p) for p in LIB.glob("*.cpp")))))

    sections = []
    seen = set()  # a function declared in two headers is listed under the first one only
    for header, title in HEADERS:
        entries = []
        for m in DECL_RE.finditer(read(LIB / header)):
            name = m.group("name")
            if name in seen or name in KEYWORDS:
                continue
            seen.add(name)
            brief, params, returns = parse_comment(m.group("comment"))
            entries.append({
                "name": name,
                "decl": " ".join(m.group("decl").split()),
                "brief": brief,
                "params": params,
                "returns": returns,
                "impl": name in implemented,
                "used": name in used,
            })
        if entries:
            sections.append((header, title, entries))

    macros = [{"name": n, "args": a, "body": " ".join(b.split()), "used": n in used}
              for n, a, b in MACRO_RE.findall(read(LIB / "dw3000_device_api.h"))]

    funcs = [e for _, _, es in sections for e in es]
    n_doc = sum(1 for e in funcs if e["brief"])
    n_missing = sum(1 for e in funcs if not e["impl"])
    n_used = sum(1 for e in funcs + macros if e["used"])

    md = [
        "# DW3000 driver API reference",
        "",
        "Generated from the doc comments of the vendored driver in `lib/Dw3000/src/` "
        "(*DW3000 C0 Device Driver 04.00.00*, Makerfabs repo @ `9d449b8`) by "
        "`scripts/gen_dw3000_api_md.py`. **Don't edit by hand**: rerun the script after "
        "re-vendoring the library or changing which functions `src/` calls.",
        "",
        f"- **{len(funcs)} functions** and **{len(macros)} macros**; {n_doc} functions have "
        "a description in the source.",
        f"- **{n_used}** are called by this project, marked ✅. See "
        "[Used by this project](#used-by-this-project).",
        f"- **{n_missing}** declared functions have **no implementation** in the library, "
        "mostly leftovers of the DW1000 Arduino port. They're marked ⚠; calling them fails "
        "to link.",
        "- Descriptions are shortened to their first sentences; see the header for the full "
        "text.",
        "- Register and bit names are in `dw3000_regs.h`, and `DWT_*` constants are in "
        "`dw3000_device_api.h`. For register details, see the DW3000 User Manual (Qorvo).",
        "",
        "## Contents",
        "",
    ]
    for header, title, entries in sections:
        md.append(f"- [{title}](#{anchor(title)}) — `{header}`, {len(entries)} functions")
    md.append(f"- [Register access macros](#register-access-macros) — `dw3000_device_api.h`, "
              f"{len(macros)} macros")
    md.append("- [Used by this project](#used-by-this-project)")
    md.append("")

    for header, title, entries in sections:
        md += [f"## {title}", "", f"Header: `{header}`", "",
               "| Function | Description | Used |", "|---|---|:---:|"]
        for e in entries:
            desc = short(e["brief"]).replace("|", r"\|") or "*(no description in source)*"
            if not e["impl"]:
                desc = "⚠ *not implemented.* " + desc
            md.append(f"| [`{e['name']}`](#{e['name'].lower()}) | {desc} | "
                      f"{'✅' if e['used'] else ''} |")
        md.append("")

        for e in entries:
            md += [f"### `{e['name']}`", "", "```c", e["decl"], "```", ""]
            if not e["impl"]:
                md += ["> ⚠ Declared in the header, but the library has no implementation. "
                       "Calling it fails to link.", ""]
            if e["used"]:
                md += ["✅ Used by this project.", ""]
            md += [short(e["brief"], 3) or "*No description in source.*", ""]
            if e["params"]:
                md += ["**Parameters:**", ""]
                for first, *more in e["params"]:
                    first = " ".join(first.split())
                    first = re.sub(r"\s+-\s+", " — ", first, count=1)
                    first = re.sub(r"^(\w+):", r"\1 —", first)
                    head, _, rest = first.partition(" ")
                    md.append(f"- `{head}` {rest}".rstrip())
                    md += [f"  - {' '.join(line.split())}" for line in more if line.strip()]
                md.append("")
            if e["returns"]:
                md += [f"**Returns:** {e['returns']}", ""]
        md.append("")

    md += ["## Register access macros", "",
           "Function-like macros in `dw3000_device_api.h`. They expand to the "
           "`dwt_*offsetreg` functions above.", "",
           "| Macro | Expands to | Used |", "|---|---|:---:|"]
    for mc in macros:
        md.append(f"| <a id=\"{mc['name'].lower()}\"></a>`{mc['name']}({mc['args']})` | "
                  f"`{mc['body']}` | {'✅' if mc['used'] else ''} |")
    md.append("")

    md += ["## Used by this project", "",
           "Library functions and macros that `src/` calls, in the order a ranging node "
           "uses them:", ""]
    used_names = {e["name"] for e in funcs + macros if e["used"]}
    listed = [n for n in USE_ORDER if n in used_names]
    listed += sorted(used_names - set(listed))
    md += [f"- [`{n}`](#{n.lower()})" for n in listed]
    md.append("")

    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text("\n".join(md), encoding="utf-8", newline="\n")
    print(f"wrote {OUT.relative_to(ROOT)}: {len(funcs)} functions, {len(macros)} macros, "
          f"{n_doc} documented, {n_missing} not implemented, {n_used} used")


if __name__ == "__main__":
    main()
