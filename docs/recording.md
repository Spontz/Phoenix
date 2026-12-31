# Recording a demo to video

Phoenix renders a range of the demo to a video file with its sound, when Cacablu asks for it.
Recording only works in slave mode (`slave 1` in [control.spo](configuration.md#controlspo)).

## From Cacablu

1. Start Phoenix in slave mode and connect Cacablu.
2. Open **Panels > Recording**.
3. Set the fields and press **Start Recording**.

| Field | Meaning | Default |
|---|---|---|
| Start time / End time | Range of the demo, in seconds | `0` to the end of the demo |
| Frame rate | 24, 25, 30, 50 or 60 frames per second | 60 |
| Format | `MP4 (H.264 + AAC)` or `AVI (uncompressed)` | MP4 |
| File name | Name of the file, without folders | `cacablu-YYYYMMDD-HHMMSS.mp4` |

The file is written to `data/output/`. An existing file is never overwritten. The bar shows the part
of the range already recorded and the box below shows the messages of the engine. **Cancel** stops
the recording and deletes the unfinished file. `Esc` in the Phoenix window does the same.

## What is recorded

- The demo, at the render resolution of [graphics.spo](configuration.md#graphicsspo) (to the nearest
  width multiple of 4 and height multiple of 2), without the debug panels, grid or axes.
- The sound of the `sound` sections, 44.1 kHz stereo, sample accurate. With `sound 0` the file has a
  silent track and Phoenix sends a warning.
- Exactly `(end - start) × frame rate` frames. Frame `i` shows the demo at `start + i / fps`, however
  long it takes to render: a slow computer records more slowly, but never skips frames.
- Sections that build their image over time (particle emitters, `efxAccum`, `compute3D`,
  `setExpression`) are first simulated from their start, so the first frame looks as when playing.
  A long emitter started much before `start` makes the preparation longer.

Videos of `drawVideo` sections are decoded frame by frame, so they stay synchronized. Sections that
depend on real input (mouse, keyboard) or on random values can differ from one recording to another.

## Formats

| Format | Video | Audio | Size at 1920x1080, 60 fps |
|---|---|---|---|
| MP4 | H.264 (CRF 16, BT.709, 4:2:0) | AAC 256 kb/s | Depends on the picture; usually a few MB per second |
| AVI | Uncompressed BGR24 | PCM 16 bit | About 373 MB per second (22 GB per minute) |

An "uncompressed MP4" is not possible: the MP4 container cannot hold raw video, so uncompressed
video is offered as AVI. Both formats play in Windows and load in common video editors. Use AVI as
a master for later compression, and MP4 to share.

Phoenix checks the free disk space before starting. The file is written as `<name>.part` and renamed
when complete; if Phoenix is killed during a recording, that `.part` file is left behind and can be
deleted.

## While recording

Playback, seeking, mouse and keyboard are ignored, and changes to the project (assets, graphics,
demo settings, sections, loop) are refused with `409 recording-busy`. Cacablu synchronizes the
project again afterwards if something was refused. The window shows the recorded frames, so it can
be minimized or covered. When the recording ends, the demo returns to the previous time and play or
pause state.

## Protocol

WebSocket messages at `ws://127.0.0.1:29100/ws` (full contract in the Cacablu repository,
`specs/034-engine-recording-panel/contracts/phoenix-recording.md`):

```json
{ "type": "recording.start", "requestId": "r1", "startTime": 0, "endTime": 10,
  "fps": 60, "format": "mp4", "fileName": "demo.mp4" }
{ "type": "recording.cancel", "requestId": "r1" }
{ "type": "recording.query" }
```

Phoenix answers `recording.status` (`idle`, `preparing`, `recording`, `finalizing`, `completed`,
`cancelled`, `failed`, with progress, frame, size, path, code and message) at least every 500 ms
while active, and on connect. `recording.warning` reports `sound-disabled`, `video-decode` and
`change-rejected`.

| Error code | Cause |
|---|---|
| `recording-busy` | Another recording is active |
| `invalid-request` | Missing or malformed field |
| `invalid-range` | Not `0 <= startTime < endTime <= demo end`, or shorter than one frame |
| `invalid-fps` | Not an integer from 1 to 120 |
| `invalid-format` | Not `mp4` or `avi` |
| `invalid-file-name` | Not a plain file name ending in the extension of the format |
| `file-exists` | The file already exists |
| `output-folder` | `data/output` cannot be created |
| `disk-space` | Not enough free space |
| `encoder` | The file or the encoder cannot be opened |
| `write` | Writing or finishing the file failed |
| `render` | The frames cannot be rendered or read |
