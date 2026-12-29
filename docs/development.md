# Development

Run commands from the repository root unless shown otherwise.

## Build from source

Each chip family has one PlatformIO environment. Choose `shared_esp32`,
`shared_esp32s3` or `shared_esp32c6` and the exact board ID from
[board_presets.def](../firmware/src/board_presets.def). For example, for
the Waveshare AMOLED 2.16 with an S3, use the same Python environment as
[firmware CI](../.github/actions/setup-pio/action.yml).

```bash
export PLATFORMIO_BUILD_FLAGS='-DCLAWD_VERSION=\"v3.0.0-dev\"'
pio run -d firmware -e shared_esp32s3
python tools/ci/merge_firmware.py --env shared_esp32s3 --version v3.0.0-dev \
  --usb-preset waveshare_amoled_216
pio test -d firmware -e native
python3 firmware/test/registry/run.py
```

The packaging command prints an esptool command. Check the preset and
replace `PORT` with the device port before running it. This writes the
bootloader, partition table, OTA selection data, application and preset,
leaving NVS settings and Bluetooth bonds intact. Direct PlatformIO upload
cannot select the board or install its layout. For normal installations,
use Flash in the desktop app.

For a complete test package, download and extract the **shared-catalog**
artifact from a successful Firmware run. The first command below validates
the assets offline. The second opens Flash with this catalog. Run both
from `desktop/` and set `dist` to the extracted directory.

```bash
dist=/absolute/path/to/shared-catalog
cargo run --locked -p clawdmeter-flash --example flash_local -- "$dist" --verify
cargo run --locked -p clawdmeter-app --bin clawdmeter -- --window flash --manifest "$dist/manifest-v3.json"
```

For Bluetooth testing use a tray built from the same source. Quit the
installed tray first, then run `cargo run --locked -p clawdmeter-app --bin clawdmeter`
in another terminal in `desktop/`. Keep it running through reboot and
confirmation. See [update eligibility](porting/adding-a-board.md#flash-and-bluetooth-updates).

If a build fails on a framework header that exists, such as
`SD.cpp: fatal error: ff.h`, an env with `lib_ignore` has left the shared
framework package edited (a metadata scan, which the VS Code extension runs
whenever it loads such an env, applies the edit without undoing it). Run
`python3 tools/ci/restore_pio_build_scripts.py` before building the failing
env; the next scan of a `lib_ignore` env edits it again.

The desktop app uses Rust 1.90 or newer. Install the Linux packages listed
in [the build dependency action](../.github/actions/linux-desktop-deps/action.yml), then:

```bash
cd desktop
cargo run -p clawdmeter-app --release
cargo test --workspace
```

The workspace separates usage/configuration (`clawdmeter-core`), Bluetooth
(`clawdmeter-ble`), firmware downloads and flashing (`clawdmeter-flash`), and
the tray, GPUI window, and hook integration (`clawdmeter-app`).

## Simulator and releases

Use the [firmware simulator](simulator.md) to review layouts and Clawd's
behavior without hardware. See [font generation](fonts.md) for font builds.
Desktop reference images are in
[desktop/docs/screenshots](../desktop/docs/screenshots/).

The [release workflow](../.github/workflows/release.yml) accepts tags in the
form `vMAJOR.MINOR.PATCH` from major 3, with an optional suffix. It packages
one application per chip, USB assets, desktop archives, checksums and
ESP Web Tools manifests. The v3 desktop uses `manifest-v3.json`. Each row
names a shared application, a USB boot prefix for the chip and flash size,
and a 4 KiB board preset. Bluetooth sends only the application.

The fork uses
`-ru.N` and `-ru.bit.N` for stable releases. Tags containing `-alpha`, `-beta`
or `-rc` publish prereleases, which the normal update check ignores.

To check a full release before publishing, run **Actions → Release → Run
workflow** with the proposed version. Changes to `tools/packaging/release-version`
or the release workflow on `main` also build a preview. Download the `dist`
artifact and check `SHA256SUMS`. Only pushing a version tag publishes a
release. The tag always determines the published version. Put optional
release notes in `docs/releases/<tag>.md`.

The desktop accepts firmware in its own SemVer major. The board can still
cross from an official 2.9.x installation to v3 through desktop v3. See
[Bluetooth updates](protocol.md#firmware-updates) for the startup checks.

### Legacy firmware during the v3 rollout

Stable releases carry the original `manifest.json` and 35 dedicated images
from this fork's `v2.9.1-ru.bit.4` for older installers. The package job
checks the pinned manifest digest and the published checksums before
copying the files. Clear `LEGACY_FIRMWARE_TAG` to stop distributing them.

To regenerate the first-boot lookup, run `python3 tools/packaging/legacy_boards.py
<v2.9.0-dir> <v2.9.1-dir> <v2.9.2-dir> <v2.9.1-ru.bit.4-dir>` with
the exact release files, including `manifest.json` and `SHA256SUMS`.
The first three are upstream firmware sets. The fourth is the fork's release.

See the [porting guide](porting/adding-a-board.md) for the full checklist.
A new board needs a display-name entry in `tools/ci/make_manifest.py` as
well as its registry entry and desktop board assets. Firmware CI builds
three applications, verifies the catalog, exercises the host registry,
runs native tests and captures the simulator. Desktop
CI runs formatting, linting, and workspace tests on Linux, plus core tests
on macOS and Windows.
