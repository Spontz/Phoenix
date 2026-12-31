## 1. Editor API

- [x] 1.1 Send the HTTP status before the CORS headers so errors are not reported as `200`
- [x] 1.2 Parse `recording.start`, `recording.cancel` and `recording.query`
- [x] 1.3 Publish `recording.status` / `recording.warning` and send the status on connect
- [x] 1.4 Answer `409` to project changes while recording and ignore transport and input

## 2. Recording engine

- [x] 2.1 FFmpeg writer for AVI and MP4 with temporary file, rename and delete
- [x] 2.2 Recorder: validation, disk space, offscreen target, pre-roll, fixed time step, capture
- [x] 2.3 Offline audio mixing in `SoundManager`
- [x] 2.4 Synchronous video decoding in `Video`
- [x] 2.5 Integrate in the main loop, block local input, restore state on every exit path

## 3. Validation

- [x] 3.1 Build Release and Debug
- [x] 3.2 Verify frame count, timing, image, colors and audio sync of both formats by decoding them
- [x] 3.3 Verify Windows plays both formats, also above 4 GB
- [x] 3.4 Verify errors, cancel, reconnect, project lock and state restore
- [x] 3.5 End to end from the Cacablu panel

## 4. Documentation

- [x] 4.1 Document recording in `docs/`, update `AGENTS.md` and `TODO.md`
