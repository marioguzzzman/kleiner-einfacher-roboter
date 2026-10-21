# Vendored DW3000 library — do not edit

| | |
|---|---|
| Source | <https://github.com/Makerfabs/Makerfabs-ESP32-UWB-DW3000/tree/main/Dw3000> |
| Commit | `9d449b8bdb07f464791cf09ec3b36aeb3c4f6595` (2026-07-01, "Update lib") |
| Copied | `src/`, `library.json`, `library.properties`, `keywords.txt` — byte-for-byte, no changes |
| Authors | NConcepts (Arduino port), Decawave Ltd (device driver); maintained by Makerfabs |

## Licensing

Upstream ships **no LICENSE file**. Its metadata and headers point in different directions:

- `library.json` declares `"license": "Apache-2.0"`.
- The driver sources carry `Copyright … Decawave Ltd, Dublin, Ireland. All rights reserved.`

This library is **not** covered by this repository's MIT license. Check the upstream terms
before you redistribute builds.

## Updating

Don't patch files here. Configure board-specific values from the outside instead: every
`DW3000_PIN_*` macro in `dw3000_board_config.h` is `#ifndef`-guarded, so set it with a
`-D` build flag. To move to a newer upstream version, replace the whole folder with that
version and update the commit hash above. Then regenerate the API reference with
`python scripts/gen_dw3000_api_md.py` (writes `docs/DW3000_API.md`).
