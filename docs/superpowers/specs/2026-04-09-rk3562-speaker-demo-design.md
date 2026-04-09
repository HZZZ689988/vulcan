# RK3562 Android Fixed Prompt Tone Demo Design

## Summary

Build a minimal Android demo application for the RK3562 P04 board that proves the board speaker path works end to end. The app shows a single on-screen button. When the user taps the button, the board speaker should play one fixed prompt tone bundled inside the APK.

This work is intentionally independent from the STM32 firmware in this repository. The firmware project is only being used as the current workspace.

## Goals

- Verify that the RK3562 Android board can drive the connected speaker through the board's built-in speaker output path.
- Provide a touch-friendly screen UI with one obvious action.
- Bundle the prompt tone inside the APK so the demo has no runtime dependency on network or external storage.
- Keep the first version focused on development bring-up and debugging.

## Non-Goals

- No integration with the STM32 firmware, UART, CAN, or external triggers.
- No boot auto-start behavior in the first version.
- No background service.
- No multiple sound choices.
- No root-only or framework-level Android modification.
- No dependence on remote server, USB disk, TF card, or user file picking.

## Target Environment

- Hardware: PET RK3562 P04 Android board
- OS from board manual: Android 13
- Audio output target: board speaker connector (`SPK`, 2 channels, 15W in manual)
- Input method: touch screen

## User Flow

1. Install and launch the demo APK on the RK3562 board.
2. The main screen shows a large `播放提示音` button and a small status label.
3. Initial status is `就绪`.
4. When the button is pressed, the app starts playback of the bundled prompt tone.
5. While playback is active, status changes to `播放中`.
6. When playback completes, status returns to `就绪`.
7. If playback initialization or runtime fails, status changes to `播放失败`.

## Functional Requirements

### UI

- One main screen only.
- One large, touch-friendly button labeled `播放提示音`.
- One status text field with these states:
  - `就绪`
  - `播放中`
  - `播放失败`
- Layout should be simple and readable on the connected display.

### Audio

- Use one fixed prompt tone bundled in `res/raw`.
- Use Android `MediaPlayer` for the initial implementation.
- The app should not ask the user to choose a file.
- Repeated button presses while audio is already playing should restart playback from the beginning so every tap gives audible feedback.

### Error Handling

- If the audio resource cannot be created or prepared, show `播放失败`.
- If playback errors occur, release the broken player instance and move UI back to a safe state.
- The app should avoid crashes caused by repeated taps.

## Technical Design

### Architecture

- Single-activity Android app.
- Main activity owns:
  - the button
  - the status text
  - a `MediaPlayer` instance or helper wrapper
- Prompt tone file is packaged as an app resource.

### Playback Strategy

- Create or prepare the player from the packaged raw resource.
- On tap:
  - if idle, start playback
  - if already playing, seek or recreate and restart playback from the beginning
- Listen for completion and error callbacks to keep UI state consistent.
- Release player resources when the activity is destroyed.

### Audio Routing Assumption

This app relies on Android's normal audio routing. If the RK3562 system image, speaker wiring, amplifier path, or volume settings are incorrect, the app may report successful playback while no audible sound is heard. That case is treated as a platform bring-up issue rather than an app logic issue.

## Validation Plan

### App-Level Success Criteria

- The app installs and launches on the RK3562 board.
- The button is visible and tappable on the target screen.
- Tapping the button changes status to `播放中`.
- The prompt tone finishes and status returns to `就绪`.
- Repeated tapping does not crash the app.

### End-to-End Success Criteria

- With speaker wiring complete and Android volume enabled, tapping the button produces audible sound from the board speaker.

### Debug Triage

- `播放中` but no sound:
  - check Android media volume
  - check current audio output routing
  - check speaker wiring on the `SPK` connector
  - check board image audio driver / amplifier enable state
- `播放失败`:
  - check raw resource packaging
  - check `MediaPlayer` initialization
  - check format compatibility of the bundled sound file

## Implementation Boundaries For First Version

- Keep the implementation small and easy to debug.
- Prefer a short `wav` or `mp3` prompt tone with known Android compatibility.
- No settings page.
- No persistent logs beyond normal Android logcat use.
- No attempt to optimize for extremely low latency in this version.

## Open Decisions Confirmed So Far

- The work is fully on RK3562 Android and unrelated to the current STM32 firmware.
- The demo only needs one on-screen button and one fixed prompt tone.
- Installing and running a custom APK on the board is allowed.
- The current phase is development/debug, so minimum viable functionality is preferred over completeness.

## Final Confirmation Checklist

The following defaults are what implementation will assume unless the user asks to change them:

- App type: native Android demo app
- Playback API: `MediaPlayer`
- Audio asset location: packaged inside APK
- Screen behavior: one page only
- Button label: `播放提示音`
- Status labels: `就绪`, `播放中`, `播放失败`
- Trigger style: manual touch only
- First-version scope: no auto-start, no serial/CAN trigger, no multi-sound support

