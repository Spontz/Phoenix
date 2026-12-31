## Why

There is no way to get a video of a demo. Screen capture drops frames, records the debug
panels and depends on the machine keeping up in real time. Cacablu needs to ask Phoenix to
render the demo to a video file, follow its progress, show errors and cancel it.

## What Changes

- Phoenix records a time range of the demo to `data/output/`, rendering frame by frame outside
  real time (every frame is rendered and written, whatever the speed of the machine), with the
  demo audio mixed sample-accurately.
- Two formats: **AVI** with uncompressed video and PCM audio, and **MP4** with H.264 (CRF 16,
  BT.709) and AAC audio. FFmpeg does not allow uncompressed video in MP4, and Windows cannot
  play lossless H.264 or PCM audio inside MP4, so the uncompressed format is AVI.
- WebSocket messages to start, cancel and query a recording, and to report progress, errors
  and warnings. Only the editor API (slave mode) offers it.
- While recording, the engine shows the frames without the debug panels, ignores input and
  transport commands, and rejects changes to the project.
- The editor API reports failed requests with their HTTP status (today every answer is
  `200 OK`), which the new rejections need.

## Capabilities

### New Capabilities
- `demo-video-recording`: recording a demo to a video file on request of the editor.
- `editor-api-errors`: HTTP status of editor API errors.

### Modified Capabilities

## Impact

- New `Engine/src/core/recording/`; changes in `DemoKernel`, `SoundManager`, `Video`,
  `VideoManager`, `EditorApiServer`.
- Paired with Cacablu `specs/034-engine-recording-panel`.
- No change to scripts, shaders or the data layout, apart from the new `data/output/` folder.
