# lightsd

Device-independent notification light daemon for Sailfish OS. It shows
incoming calls, notifications and the charging level on whatever lights a
device has: a single LED, a strip, segments or a matrix.

## Layers

| Layer | Where | What |
|---|---|---|
| Device description | `/usr/share/lightsd/devices/<name>.json` (device adaptation) | Backends, elements with abstract coordinates, groups, roles, calibration, effects, events and the choices offered |
| Selection | `/etc/lightsd/lightsd.conf` (device adaptation) | `description=<name>`, optional `group=` (default `users`) |
| Backends | `src/backends` | `sysfs-frame` (one file takes a whole frame), `sysfs-files` (one file per light), `leds-class` |
| Effects | `src/effects` | `meter`, `sequence`, `sweep`, `random`, `fill`, `pulse`, `hold`, `frames`, `raster`, `chain`; they draw on element coordinates, never on hardware indices |
| Sources | `src/sources` | mce (charger, battery, CPU keepalive), sensorfw (movement), voicecall-manager (ringing), session bus monitor (notifications) |
| Engine | `src/engine.*` | Priority call > notification > charging; the top event owns all lights |
| Output | `src/output.*` | brightness, per-element scale and gamma, minimum level, quantisation, rate limit |
| Settings | dconf `/desktop/lightsd`, Settings > Lights (`settings/`) | Per event: enabled, effect; brightness |

## Session bus API

`org.lightsd` `/org/lightsd` `org.lightsd.Lights`:

- `Capabilities() -> s`: JSON with the device name, events and effect choices
- `Preview(s effect, d seconds)`: plays an effect once, on top of everything

## Tools

    lightsd --list
    lightsd --writable
    lightsd --capabilities
    lightsd --preview EFFECT [SECONDS] [--level PERCENT]

## Permissions

`lightsd-permissions.service` runs as root after Android has booted. It
makes the files `lightsd --writable` lists group-writable for the configured
group, and nothing else, so the daemon runs unprivileged in the user session.
