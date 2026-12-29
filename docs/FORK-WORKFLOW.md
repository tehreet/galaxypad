# Building the iPad fork

The stock PadMint catalog builds the original GalaxyPad. Its [checkout ownership
check](https://github.com/chrissotraidis/padmint/blob/06aedf6e91ae6f21f4790e0e86690cdd60434071/padmint/manifest.py)
also rejects a local checkout with the fork's origin. Reproduced from that
PadMint revision with both the fork origin and original upstream configured:

```sh
repo="$HOME/workspace/galaxypad"
/usr/bin/python3 -m padmint plan galaxypad --repo "$repo" \
  --revision "$(git -C "$repo" rev-parse HEAD)" --target ios
```

## Local device build

From the app checkout, run `bash scripts/build-fork-ipa.sh` for a private unsigned
IPA in `~/Downloads/GalaxyPad-QoL-<short SHA>.ipa`. To choose another location,
pass an unused absolute path ending in `.ipa`.

Alternatively, run the five steps from [the iOS recipe](../padmint.json) directly on an
Apple silicon Mac with Xcode 26 or later, the iOS SDK, Python 3, Git, CMake,
Ninja and at least 20 GB free. Start from a clean, reviewed app commit whose
engine pin is available from the configured remote. The simulator-named
scripts build for hardware when the SDK is set to `iphoneos`.

```sh
cd "$HOME/workspace/galaxypad" && (
  set -eu
  test -z "$(git status --porcelain)" || { echo "Use a clean checkout"; exit 1; }
  rev=$(git rev-parse HEAD)
  out="$HOME/Downloads/GalaxyPad-$rev.ipa"
  export GALAXYPAD_IOS_SDK=iphoneos GALAXYPAD_BUILD_JOBS=4
  bash scripts/bootstrap-dependencies.sh
  bash scripts/build-ios-simulator-core.sh
  bash scripts/build-ios-engine.sh
  bash scripts/build-ios-simulator-app.sh
  bash scripts/package-padmint-ipa.sh "$out"
)
```

Packaging refuses an existing output. Keep the unsigned IPA private and use
the usual sideloading tool to sign and install it. Import a personal USA
RMGE01 revision 0 WBFS on the iPad. Keep the last working IPA locally.

## Updating both forks

1. In each checkout, verify `git remote -v` shows the fork as `origin` and
   chrissotraidis as `upstream`. Fetch with `git fetch upstream main`. For
   shallow clones, fetch missing history before comparing merge bases.
2. On a fresh app integration branch, review upstream changes including
   `git diff HEAD upstream/main -- .gitmodules config/dependencies.lock.json ref/galaxypad-engine`.
   Identify which engine revision the new app expects. Avoid blindly
   pairing the newest engine with an older app.
3. In the separate engine checkout, integrate the iPad changes on that
   engine base. Test the engine and make its commit available in the fork
   before distributing a dependent app commit.
4. In the app integration branch, reconcile upstream changes, preserving
   the engine fork URL in both `.gitmodules` and the lock. Fetch and check
   out the tested full SHA in a clean `ref/galaxypad-engine`. Stage the
   gitlink, matching `galaxyPadEngine` revision in the lock and dependency
   documentation together. Confirm the staged pin before committing:

   ```sh
   pin=$(python3 scripts/dependency-lock.py --revision galaxyPadEngine) &&
     test "$pin" = "$(git rev-parse :ref/galaxypad-engine)" &&
     test "$pin" = "$(git -C ref/galaxypad-engine rev-parse HEAD)"
   ```

5. Run `bash scripts/bootstrap-dependencies.sh`, then
   `bash scripts/check-repository.sh`. Record both Git revisions, SDK and
   compiler versions, IPA hash and device results. Follow [CONTRIBUTING](../CONTRIBUTING.md)
   for release evidence and checks.

## Disposable iPad smoke test

- Record the device, OS, signing account, sideloading tool and effective
  bundle ID privately. Use the same identity for each in-place update.
  Changing the bundle ID creates a separate installation.
- Create a disposable save and record the slot and star count. Relaunch,
  then install the candidate over the baseline without uninstalling.
  Check the same slot and **Game Data & Saves → Game Data & Save Status**.
- Test touch and controller navigation, audio, pause, background and resume.
  Compare the same scene with helpers off and on. Verify preferences after
  relaunch and check that disabling a helper removes its action.
- Reinstall the known-good build with the same identity and verify the
  slot again. Stop if signing or installation fails. Reinstalling an IPA
  cannot restore overwritten save data. This test does not verify backup
  export or recovery of valuable saves.

## Quality of Life

During gameplay, open **⋯ → Quality of Life**. All options start off.

- **Auto-Collect Star Bits** picks up visible, eligible Star Bits while normal pointer collection is allowed. No button assignment is required.
- **Instant Dialogue** reveals new dialogue pages immediately while keeping scripted waits and manual advancement.
- **Skip Cutscenes** lets you hold A for 90 game frames (about 1.5 seconds) during a movie or galaxy entry. Keep holding to fast-forward supported scripted demos. Release to stop. Conversations, choices and save prompts require normal input. The scene update approach follows [MacioGalaxy](https://github.com/classicrob/MacioGalaxy/blob/60662da6f5d0e95467637eee4ebab3282eeaf863/src/Game/System/CutsceneSkip.cpp).
- **Persistent Lives** restores 1–99 lives from the selected file on load. Save normally before quitting. New files, game over and invalid counts start at four. Turning this off restores the original behavior on next load.
- Open **Touch Shortcuts** for the two on-screen buttons below.

- **Collect Visible Star Bits** adds a touch button that gathers visible Star Bits once per tap.
- **Shoot Nearest Enemy** adds a touch button that spends a Star Bit when a target is available.
- **Left Stick Click (L3)** assigns one of those actions independently of the touch buttons. Right stick click still recenters the pointer.
- **Reset Quality of Life Settings** clears all options, both buttons and the L3 assignment.

The buttons appear beside **⋯** when touch controls are visible. If connecting
a controller hides them, use **⋯ → Show Touch Controls**. Confirm settings
survive relaunch and that holding L3 while closing a menu does not fire an action.

## Controller, movement and level select

In **⋯ → Quality of Life**, open **Flydigi Apex 5** to see the active gamepad
name reported by iPadOS. Use the controller's native iOS mode. A controller may
identify as a generic gamepad. GalaxyPad uses the extended gamepad inputs.
If separate paddle inputs are available, turn on **Use Separate Paddles**.
Paddle 1 temporarily aims during orbit, 2 spins, 3 jumps and 4 crouches.
For mirrored paddles, a suggested controller-side layout is R3, L3, X and A.
If the Apex appears as Xbox Wireless Controller, open **Flydigi Apex 5**,
enable **Orbit Camera** and **Hold R3 to Aim**, then hold R3 or a paddle
mapped to R3 for the pointer. Release to orbit again. The physical click
and its mirror always share the same action.
The app does not change the controller's onboard profiles.

- **Camera** enables orbit on supported views. Click R3 to aim the Star Pointer.
  Click again to recenter and orbit. Hold LB for tilt. Scripted cameras retain control.
  Set each axis speed and inversion independently. The camera and movement
  sticks have separate dead zones, initially 15%.
- **Movement** enables Odyssey-style physics. **Jump to Dive** adds a dive
  when pressing Jump during a ground pound before landing. Cap actions remain
  outside this build. To steer with the pointer choose **Left Stick Click (L3) →
  Hold to Move Toward Pointer** and hold L3 while aiming. Left-stick movement wins.
- **Level Select & Progress** groups missions by dome. Stars belong to the
  loaded file. Best times and clear counts span all files. After the first
  Grand Star, enter a mission from normal gameplay when pausing is allowed.
  Confirming a jump leaves the current level. Collecting stars in locked
  galaxies can change progression in your normal save.

## Settings navigation

Tap **⋯** or hold **LB** and press **Menu**. Use the D-pad or left stick to
move up and down. **A** selects, **Right** enters a submenu, and **B** or
**Left** goes back. Press **Menu** or tap **Done** to resume. Settings stay
open after changes, including when using touch. Commands that present a
separate dialog hand control to that dialog. Menu alone during gameplay
still sends the game's pause command.

## Optional assists and mission restart

Open **Quality of Life → Gameplay Assists**. Each option starts off.

- **Faster Star Collection** runs regular Power Star celebrations at up to
  four times normal speed. Grand Stars keep their original timing.
- **Skip Startup Splash** takes effect on the next launch. Save loading,
  archive checks and the A+B title prompt remain.
- **Infinite Lives** prevents deaths from consuming lives. It does not fill
  the life counter or change the save format.
- **Unlimited Star Bit Shots** allows firing with an empty counter. Gifts
  and story payments still require collected Star Bits.

Under **Quality of Life → Hide Idle Pointer**, choose Never (default), 2, 5
or 10 seconds. Move the pointer to restore it. Touch contact, aiming and
holding A or B keep it active.

Use **Quality of Life → Restart Mission → Restart Now** to reload the selected
mission from its start. This discards unsaved mission progress. Press B to
cancel before choosing Restart Now. The action requires a recognized mission
after the first Grand Star, during normal gameplay when pausing is allowed.
