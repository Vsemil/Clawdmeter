# What this fork changes

A fork of [HermannBjorgvin/Clawdmeter](https://github.com/HermannBjorgvin/Clawdmeter)
2.3.3 that turns the device into a desk-side usage monitor in Russian or
English. Verified on the Waveshare ESP32-S3-Touch-AMOLED-2.16 with the macOS
app. Every payload key below is additive: upstream firmware ignores them, and
this firmware behaves like upstream when the app doesn't send them.

## Language

- Every firmware string is in a per-language table (`firmware/src/lang.cpp`,
  `ui_text.h`): English and Russian, the whimsical verbs included.
- The app's `lang = en|ru` goes out as `lg`; the device keeps it in NVS and
  restarts into it, so the layout is sized for that language's words.
  `test_layout` checks every panel in both.
- Cyrillic companion fonts for every UI size, wired through `.fallback`:
  Golos Text behind Styrene, PT Serif behind Tiempos, DejaVu Sans Mono behind
  the mono font (`tools/gen_cyr_fonts.sh`). Alert text keeps Cyrillic.

## Alerts

- Typed alerts (`k`): each kind has its caption, colour and melody on the
  device, and the big Clawd plays its own acts (a finished turn dances). The
  melodies are strikes of the ding at other notes (`melody.cpp`).
- A finished turn (and a refilled window) cheers with one of five pairs of
  official loops (dancing, jumping happy, jumping, waving), not always the
  same one; about one in three gets a fanfare instead: he walks out onto the
  meters and plays the trumpet scene (boards with the full-size performer).
- `done`: the Stop hook raises it for a turn of 45 s or more that left no
  shell task or agent running. Prompts the harness writes don't count as you;
  an idle prompt waiting on background work doesn't alert.
- The project (`pj`, the session's git root) follows the caption.
- Ranked alerts: a session waiting for you is never replaced by a
  lower-ranked alert, and a wait that loses the screen queues for it and comes
  back without ringing again.
- The device's own alerts: the session limit close (80 / 95 %) and the window
  refilled.
- `clawdmeter mcp`: an MCP server, so an assistant can put a message on the
  device (`show_message`, `clear_message`, `device_status`).

## Limits

- Codex on macOS and Linux can supply the meters from local session logs.
  Set `config_dirs = ~/.codex` and set `claude_path` to the absolute path of
  the executable `tools/codex-usage-cli`. The adapter reads the last recorded
  quota and reset time. A plan with only a weekly quota uses the weekly card.
- The model-scoped weekly limit (`f`/`fn`, e.g. Fable) at the right of the
  weekly card, read from the endpoint's `limits[]` entries.
- The wall-clock reset time after the countdown, where it fits.
- The reason the numbers aren't fresh (`er`: log in again, token expired,
  rate limited, no network) on the status line.

## Clawd

- A new official scene, `Clawd-Book.gif` (found by name probing on
  claude.ai): he puts on glasses and reads. It plays in the idle group's shows
  and the screensaver's calm dips.

## Calendar

- `calendar = eventkit | https ICS | .ics path`: reminders 15 and 5 minutes
  ahead (`cal_remind`) and "meeting started"; sent only once they reach the
  device. `tools/calnext` is the EventKit helper.
- Today's next meeting (`nm`) takes the title's place, in the status line's
  font; too long for the header, it scrolls and holds on its start.
  **Next meeting** on the Device page (`meeting_title`, default on) turns it
  off.

## Sound and resting

- A vertical swipe on the panel sets the device's own volume, 10 % per step,
  shown on the status line. A ding plays at the new level and the level is
  kept in NVS (`volume_swipe.cpp`). A touch now taps on its release, so a
  swipe never taps.
- Quiet hours (`quiet_hours`, `quiet_volume`): the app sends `vo`, which
  scales that volume; there is no boot ding.
- The status line says "Resting" when Claude isn't working, and the screen
  goes dark after 5 minutes of it with nobody at the device, USB power or not.

## A standalone fork

- Its own releases: tags `vX.Y.Z-ru.N` on upstream's X.Y.Z, published as full
  releases by `release.yml` (`-rc`/`-beta`/`-alpha` stay prereleases). The
  app's default `release_repo` is `Vsemil/Clawdmeter`, so it flashes this
  fork's firmware and offers its updates.
- Install links, the Nix flake, the package metadata and CODEOWNERS point
  here. Upstream's Claude bot workflows run only in upstream's repository.

## Desktop app in Russian

- Every window page, the setup wizard and the tray menu follow `lang`
  (`i18n::tr`/`trf`, English text as the key, tables in `i18n/ru/`). A test
  fails on any `tr`/`trf` literal without a translation.

## Tooling

- `tools/packaging/macos-app.sh` builds and installs `Clawdmeter.app` for this
  Mac, signed with a local certificate when there is one so macOS keeps its
  Bluetooth and calendar grants across rebuilds.
- Serial QA commands `lang`, `alert_kind`, `melody`, `volume`; `SIM_LANG` for the
  simulator.
