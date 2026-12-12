---
alwaysApply: true
---

## Project Overview

This is a Pebble smartwatch application written in C using the Pebble SDK.

## Supported Platforms

- emery (Pebble Time 2, rectangular colour)
- gabbro (Pebble Round 2, round colour)

Check every screen on both.

## Commands

```bash
# Build the app for all platforms
pebble build

# Clean build artifacts
pebble clean

# Install the app on specific emulator
pebble install --emulator emery

# Screenshot the running emulator
pebble screenshot --scale 6 --no-open screenshot.png
```

If you need more information on the `pebble` command or a sub-command, append `--help`.

## Verify your work

After every change, build, install, look at the result and read the logs. Do not stop at a successful build.

```bash
pebble build
pebble install --emulator emery --logs   # streams APP_LOG output; Ctrl-C once the app is up
pebble screenshot --scale 6 --no-open screenshot.png   # then view screenshot.png
pebble emu-button click select                          # drive the app
pebble screenshot --scale 6 --no-open screenshot.png   # check the new state
```

`pebble logs --emulator emery` streams until Ctrl-C, so run it in a second terminal or in the background while you interact with the app, and stop it before moving on.

Only keep a connection open (`pebble logs`, `--logs`) while you actually need its output. On a physical watch (`--phone` / `--cloudpebble`), an open log stream keeps Bluetooth active and drains the battery of the watch and phone. Leave out `--logs` when you only need to install, and stop any log stream as soon as you have what you need.

Repeat with `--emulator <platform>` for each platform in `targetPlatforms` in package.json. The round gabbro display needs its own check.

### Headless Environments

If you're running in an environment without a window server (e.g., headless Linux, Docker, CI), you must add `--vnc` to **all commands that interact with the emulator**. This includes app installs, screenshots, button presses, and any `emu-*` commands:

```bash
pebble install --emulator emery --vnc
pebble screenshot --vnc --scale 6 --no-open screenshot.png
pebble emu-button --emulator emery --vnc click select
```

The `--vnc` flag enables a VNC-based display backend that doesn't require X11.

## Project Structure

```
src/c/           - C source files for the watchapp
src/pkjs/        - PebbleKitJS files (currently empty)
worker_src/c/    - Worker source files (optional, not present)
resources/       - Fish artwork (SVG source and generated PDC)
tools/           - Scripts run by hand, such as the SVG to PDC converter
```
## Architecture

- `src/c/main.c` starts a random level each time the app opens.
- `src/c/level.c` is the table of levels (theme, fish size, fish density, fish speed, fish interval, fish pause, lure affect rate, lure cooldown, bite rate, catchable move rate).
- `src/c/game.c` is the game window. `game_start(level)` opens it on any level. It owns the pond, and starts and stops it as the window appears and disappears.
- `src/c/pond.c` holds the fish and moves them. Each swim is one SDK `Animation` lasting a random interval; when it ends, the fish rests on an `AppTimer` for a random number of intervals, then picks a new target inside the pond.
- `src/c/art.c` loads a PDC image and draws it at any scale, angle and colour. All copies on screen share one image.
- `src/c/fish.c` draws fish with the fish art.
- `src/c/lure.c` is the lure fixed in the middle of the screen. `lure_bob()` runs the bob animation and sends out a ripple; `game.c` calls it on a tap anywhere or on SELECT, then ignores input until the backlight goes off or `lure_cooldown` ends, whichever is first.

The pond is always exactly one screen. Scales and densities are whole-number percentages, fish speeds are pixels per interval, and intervals are milliseconds. Pond positions are in 1/8 pixel.

Colours come from the Pebble colour picker's "sunlight" hex values. Look up the matching `GColor` name; `GColorFromHEX` gives the wrong colour for them.

Each `resources/*.pdc` is generated from the SVG of the same name by `tools/svg2pdc.py`. `lure.svg` is a redraw of `originals/lure.svg` using lines, because Figma exported the original as outlined shapes. The SDK does not convert it during the build.

A 1x fish is half the size of `fish.svg` (`SIZE_AT_1X_PERCENT` in `fish.c`). Each fish gets a random scale from the level's `fish_size`, on top of that base size. Each ripple hits each fish once, as it passes the fish's centre. `lure_affect_rate` is the chance that the hit interrupts the fish's swim or rest and starts a normal swim toward the lure.

A fish is catchable when its box, turned to its heading, overlaps the lure's box (`art_boxes_overlap()`). It then waits one interval at a time, and after each one rolls `bite_rate`, then `catchable_move_rate`. Ripples don't interrupt fish that are at the lure or about to be, because that would restart the wait.

On a bite, `game.c` hides the lure. A tap within `HOOK_MS` hooks the fish, which starts catch mode: the other fish fade out and keep swimming unseen, taps do nothing, and the fish is removed after `CATCH_MS`. With no tap the fish is removed straight away, as if it spat the lure. A hooking tap ignores the lure's cooldown and doesn't bob it. Fading covers pixels with water in a 4x4 pattern, because the watch can't blend colours. Caught fish are flagged, not removed from the array, because timers and animations point into it.

There is no level picker yet, and nothing happens when the pond is empty.

Tap gestures need `app_touch_navigation_enable(true)` as well as `window_set_touch_bridge_disabled(window, true)`. With only the second, which is all the SDK docs mention, the recognizer never fires. `pebble` has no command for simulating touch; click the emulator window, or send mouse events to an emulator started with `--vnc`.

## Agent Skill

The official Core Devices Pebble skill is in `.claude/skills/pebble-watchface/`. Use it when building features. This is a C watchapp, so start with `references/watchapp-guide.md`, and check both emery and gabbro on every change (the skill treats gabbro as a second pass).

## SDK Documentation

The full Pebble SDK documentation is available at https://developer.repebble.com.

An index of every page is at https://developer.repebble.com/llms.txt. Use it to discover what's available. Every page also has a Markdown version: append `.md` to any documentation URL to fetch plain Markdown instead of HTML (e.g. `https://developer.repebble.com/guides/events-and-services/buttons.md`). Prefer the `.md` form when reading docs.

Main Categories:
- Tutorials - Step-by-step learning (C watchface tutorial in 5 parts, advanced topics)
- Developer Guides - Comprehensive reference organized by topic

Key Sections:
- App Resources - Images, fonts, vector graphics, 256 resource limit
- User Interfaces - Layer hierarchy, TextLayer, MenuLayer, round vs rectangular displays
- Events & Services - Buttons, accelerometer, compass, health data, background workers
- Communication - Bluetooth AppMessage, PebbleKit JS/Android/iOS integration
- Graphics & Animations - Drawing APIs, property animations, vector graphics
- Debugging - App logs, GDB, common errors and solutions
- Best Practices - Multi-platform support, battery conservation, modular architecture
- Design & Interaction - Glance-first design, one-click actions, platform guidelines
- App Store Publishing - Submission requirements, assets, analytics

Key Entry Points:
- https://developer.repebble.com/tutorials/watchface-tutorial/part1 - C development start
- https://developer.repebble.com/guides/events-and-services/buttons - Button handling
- https://developer.repebble.com/guides/user-interfaces/layers - UI foundations

## Development Best Practices

- Whenever making changes, run `pebble screenshot --scale 6 --no-open screenshot.png` and view the screenshot to make sure it's what the user requested. If not, make more changes until it does what it's supposed to.

## Emulator Button Control

Control emulator buttons programmatically with `pebble emu-button`:

```bash
# Click a button (press and release)
pebble emu-button click select

# Long press (e.g., 2 seconds to exit app)
pebble emu-button click back --duration 2000

# Repeat clicks (e.g., scroll down 5 times)
pebble emu-button click down --repeat 5

# Faster repeat interval
pebble emu-button click up --repeat 3 --interval 100
```

**Actions:**
- `click` - Press then release (use `--duration` for long press)
- `push` - Hold button down (use `release` to let go)
- `release` - Release all buttons

**Buttons:** `back`, `up`, `select`, `down`

**Best Practices:**
- Use `click` for normal navigation and selection
- Use `click --duration 2000` for long press (e.g., back button to exit)
- Use `--repeat` to scroll through menus instead of multiple commands
- After making UI changes, take a screenshot to verify the result

## AI Interaction Guidelines

- When given an image of a watchface to replicate, describe the target watchface in precise detail. Note every visual element present, as well as size, alignment, font weight, spacing, and location.

## AI Code Review Guidelines

- Once you think you've fulfilled the user's request, ask yourself if you see any issues with the current screenshot, and if there are any differences between the screenshot and the reference image or the user's description. If so, fix them.