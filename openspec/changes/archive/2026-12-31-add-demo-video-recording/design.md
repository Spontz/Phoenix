## Context

The main loop (`DemoKernel::Run`) advances demo time with the wall clock. Sound is mixed in the
miniaudio device callback, videos decode in a worker thread that follows that clock, and the
ImGui panels are drawn into the window. The editor API runs on its own thread and hands requests
to the main thread.

Checked with the FFmpeg build of the project (8.1.2, libx264): the MP4 muxer rejects rawvideo;
AVI with BGR24 + PCM is played by Windows; MP4 with PCM audio or lossless H.264 is not.

## Goals / Non-Goals

**Goals:** frame exact video, sample exact audio, same image as watching the demo, cancellable
at any time, clear errors, engine state restored afterwards.

**Non-Goals:** recording faster than one frame per main loop iteration, resolutions other than
the render resolution, several simultaneous recordings, recording without the editor.

## Decisions

- **Fixed time step.** Frame `i` shows demo time `start + i / fps`; `m_frameTime`,
  `m_realFrameTime` and `m_fps` are set to the recording values, so expressions, emitters,
  `efxAccum` and `efxMotionBlur` behave as at a steady `fps`. One frame per loop iteration, so
  cancel messages are handled between frames.
- **Pre-roll.** Sections are re-initialized and simulated (not captured) from the earliest start
  of the stateful sections active at `start` (emitters, `efxAccum`, `compute3D`,
  `setExpression`), and at least two frames, so trails, particles, variables and motion blur
  match live playback.
- **Offscreen target.** The sections render into a framebuffer of the window size (4x MSAA if
  enabled, resolved before reading), so a minimized or covered window records the same. The
  letterboxed viewport is scaled (nearest filtering) to the nearest width multiple of 4 and height
  multiple of 2: the viewport can be one pixel short (1919x1080 for aspect 1.7777) and cropping
  would lose columns. The window shows the frames as rendered.
- **Audio.** The device is stopped and the sounds are mixed on the main thread, after the
  sections of each frame, `floor((i+1)*44100/fps) - floor(i*44100/fps)` samples per frame. The
  FFT of `beat` is fed with the same samples.
- **Videos.** The decoding worker is stopped and each frame is decoded synchronously up to the
  demo time, seeking backwards to a keyframe when time goes back.
- **Writer.** One class wraps FFmpeg: AVI (rawvideo BGR24, pcm_s16le) and MP4 (libx264
  `preset medium`, `crf 16`, yuv420p BT.709, AAC 256 kb/s, faststart). It writes to
  `<name>.part` and renames on success; the file is deleted on cancel or failure. Finishing runs
  on a worker thread so progress messages continue while the MP4 index is rewritten.
- **Protocol.** WebSocket, like the other runtime commands: `recording.start`,
  `recording.cancel`, `recording.query` in; `recording.status` and `recording.warning` out. The
  status is published at least every 500 ms while active and sent to every client on connect.
- **Project lock.** The editor API answers `409` to asset, graphics, settings, section and loop
  changes while recording, without blocking the server thread. The lock is set by the server thread
  as soon as `recording.start` arrives, so no change can slip in before the main thread handles it.
- **Text encoding.** System error messages and narrow paths use the ANSI code page; they are
  converted to UTF-8 before being sent, or the browser would close the WebSocket.
- **Shutdown.** The server closes one loop iteration after the last publish, so the editor receives
  `cancelled` when Phoenix is closed during a recording.

## Risks / Trade-offs

- AVI files are huge (1920x1080 at 60 fps is about 373 MB/s) → free space is checked before
  starting and write errors stop the recording with a message.
- Re-initializing sections changes the state after recording → it is the same as a seek.
- Changing `sendJson` changes the HTTP status seen by Cacablu → Cacablu already checks
  `response.ok`.
