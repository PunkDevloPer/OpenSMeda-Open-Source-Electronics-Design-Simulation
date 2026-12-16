# Tabler Icons (subset)

Source: `@tabler/icons` 3.58.0, `icons/outline/*.svg`, downloaded from
https://unpkg.com/@tabler/icons@3.58.0/ on 2026-12-13 (arrows-exchange, circle-dot,
circle-off, file-import, link, pencil, reload, terminal-2 and unlink on 2026-12-16). License: MIT, see `LICENSE`
(Copyright (c) 2020-2026 Paweł Kuna). Upstream: https://tabler.io/icons

Files are unmodified, except the `sim-*.svg` files, which are copies with a fixed stroke
color (simulation state icons):

| File | From | Stroke |
|---|---|---|
| sim-start.svg | player-play.svg | #1D9E75 |
| sim-stop.svg | player-stop.svg | #E24B4A |
| sim-debug.svg | bug.svg | #BA7517 |
| sim-pause.svg | player-pause.svg | #8A909A |
| sim-resume.svg | player-play.svg | #BA7517 |

They are mapped to the old resource aliases in `src/application.qrc` (for example
`new.svg` → `file-plus.svg`), so the code that uses those aliases is unchanged.
Monochrome icons are tinted with the theme color by `ThemeManager::icon()`.
