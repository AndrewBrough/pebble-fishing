# Pebble Fishing

A fishing game for Pebble watches, written in C with the Pebble SDK. It currently opens straight into a random level, with three fish swimming around a one-screen pond and a lure in the middle. Tap anywhere, or press SELECT, to bob the lure and send out a ripple. A fish that stops on the lure may bite it, which hides the lure. Tap within 1 second to hook the fish, and it's caught 3 seconds later. Otherwise it spits the lure and is gone for good.

| Watch | Platform name | Screen |
| --- | --- | --- |
| Pebble Time 2 | `emery` | 200×228, rectangular |
| Pebble Round 2 | `gabbro` | 260×260, round |

Run every command below from this folder.

## Set up a new Mac

You need [Homebrew](https://brew.sh). This is already done on the original development MacBook.

```sh
brew install node libpng uv
uv tool install --python 3.13 pebble-tool
pebble sdk install latest
```

If `pebble` is not found afterwards, run `uv tool update-shell` and open a new terminal.

## Build

```sh
pebble build
```

This builds for both watches and writes the app to `build/pebble-fishing.pbw`. If a build behaves oddly, run `pebble clean` and build again.

## Run in the emulator

Build first, then install on the watch you want.

Pebble Time 2:

```sh
pebble install --emulator emery
```

Pebble Round 2:

```sh
pebble install --emulator gabbro
```

Add `--logs` to either command to stream the app's log output. Press Ctrl-C to stop it.

Useful while it is running (swap `emery` for `gabbro` as needed):

```sh
pebble emu-button --emulator emery click select
pebble screenshot --emulator emery --no-open screenshot.png
pebble kill
```

`emu-button` accepts `back`, `up`, `select` and `down`. `pebble kill` stops all running emulators.

If you see "Connection refused", the emulator may still be starting, so run the install again. If it keeps failing, run `pebble kill`, then `pebble wipe` (which clears the emulators' saved data), and install again.

## Change a level or the artwork

Levels are listed in `src/c/level.c`. Each one sets:

- `theme`: the water, fish fill and fish stroke colours.
- `fish_density_percent`: how many fish are in the pond. 100 is one fish.
- `fish_speed`: the shortest and longest distance a fish swims in one interval, in pixels.
- `fish_interval`: the shortest and longest interval, in milliseconds. One swim takes one interval.
- `fish_pause`: the fewest and most intervals a fish rests between swims.
- `lure_affect_rate`: the percent chance that a ripple draws a fish it hits toward the lure.
- `lure_cooldown`: the longest wait between bobs, in milliseconds. The lure is also ready again as soon as the backlight goes off.
- `bite_rate`: the percent chance that a fish waiting at the lure bites, checked after each interval.
- `catchable_move_rate`: the percent chance that a fish at the lure swims off, if it didn't bite.
- `fish_size`: the smallest and largest fish, in percent of the normal size. Each fish gets a random size in this range.

The defaults are at the top of `src/c/level.h`.

The artwork is `resources/fish.svg` and `resources/lure.svg`. After changing one, convert it to the format the watch uses, then build. Draw with lines rather than outlined shapes; in Figma, don't use Outline Stroke.

```sh
python3 tools/svg2pdc.py resources/fish.svg resources/fish.pdc
python3 tools/svg2pdc.py resources/lure.svg resources/lure.pdc
```

## Test

There are no automated tests yet, and the `pebble` tool has no test command. Until there are, check each change by hand:

1. Run `pebble build` and confirm it finishes successfully.
2. Run `pebble doctor` to look for code tied to one screen size or watch.
3. Run `pebble screenshot --all-platforms` to capture the app on both watches, then look at the images in `screenshots/`.
4. Install on each emulator with `--logs`, try the buttons, and watch for errors.

## Publish to the Pebble appstore

There is no review queue: apps go live as soon as they are submitted.

### Before you publish

- Set `version` in `package.json`. Use only numbers and dots, and a version you have not released before.
- Leave `uuid` in `package.json` alone. It links new releases to the existing listing.
- Run the checks under [Test](#test).
- Have a description ready. The category for this app is Games.
- Optionally prepare icons (80×80 and 144×144). The appstore generates them if you leave them out.

### From the command line

```sh
pebble login
pebble publish
```

`pebble login` opens a browser to sign in with Google, GitHub or Apple. Use the same method each time.

`pebble publish` builds the app, captures screenshots and uploads it. The first time, it asks for the listing details. After that, it uploads a new release of the same app. To include release notes:

```sh
pebble publish --release-notes "What changed"
```

Afterwards, check the release state and visibility in the [Developer Dashboard](https://developer.repebble.com/dashboard).

### From the website

Use this route to choose the visibility before the app goes live. Run `pebble build`, open the [Developer Dashboard](https://developer.repebble.com/dashboard), click **New** and upload `build/pebble-fishing.pbw`. Choose **Unlisted** to share it by link only. For later versions, open the app and click **New Release**.

More detail: [Preparing a submission](https://developer.repebble.com/guides/appstore-publishing/preparing-a-submission/) and [Publishing an app](https://developer.repebble.com/guides/appstore-publishing/publishing-an-app/).

## AI agent skill

The official [Core Devices Pebble skill](https://github.com/coredevices/pebble-watchface-agent-skill) is installed in `.claude/skills/pebble-watchface/` (copied from commit `ea2e01e`). To update it, clone that repository and copy its `skills/pebble-watchface` folder over this one. See [Building with AI coding agents](https://developer.repebble.com/guides/ai-agents/).
