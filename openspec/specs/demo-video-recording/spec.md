# demo-video-recording Specification

## Purpose

Define how Phoenix records a demo to a video file when the editor asks for it.

## Requirements

### Requirement: Recording is requested through the editor API
In slave mode, Phoenix SHALL accept the WebSocket message `recording.start` with `requestId`,
`startTime`, `endTime`, `fps`, `format` (`avi` or `mp4`) and `fileName`, and SHALL answer with
`recording.status` messages.

#### Scenario: Valid request
- **WHEN** a valid `recording.start` arrives while nothing is being recorded
- **THEN** Phoenix sends `recording.status` with state `preparing`, then `recording` with
  progress, `finalizing` and `completed` with the path of the file

#### Scenario: Standalone mode
- **WHEN** Phoenix runs without slave mode
- **THEN** there is no editor API and nothing can start a recording

### Requirement: Requests are validated
Phoenix SHALL answer state `failed` with a code and a readable message, and SHALL not create any
file, when a field is missing or has the wrong type, the range is not
`0 <= startTime < endTime <= demo end` or is shorter than one frame, `fps` is not an integer from
1 to 120, `format` is unknown, the file name is not a plain file name ending in the extension of
the format, the file already exists, the disk has not enough space, or a recording is active.

#### Scenario: Path in the file name
- **WHEN** `fileName` is `..\\video.mp4`
- **THEN** the status is `failed` with code `invalid-file-name` and nothing is written

#### Scenario: Recording already active
- **WHEN** a second `recording.start` arrives during a recording
- **THEN** Phoenix answers `failed` with code `recording-busy` for that request and the active
  recording continues

### Requirement: Every frame is recorded at the requested rate
The video SHALL contain `round((endTime - startTime) * fps)` frames, frame `i` showing the demo at
`startTime + i / fps`, independently of the speed of the machine. Its size SHALL be the render
viewport, to the nearest width multiple of 4 and height multiple of 2.

#### Scenario: Slow machine
- **WHEN** rendering a frame takes longer than `1 / fps`
- **THEN** no frame is skipped or duplicated

### Requirement: The video matches watching the demo
Phoenix SHALL render as when playing: stateful sections active at `startTime` are simulated from
their start before recording, videos show the frame of the demo time, and debug panels, grid and
axes are not drawn.

#### Scenario: Starting in the middle of an emitter
- **WHEN** recording starts 5 seconds after an emitter section started
- **THEN** the first frame has the particles emitted during those 5 seconds

### Requirement: Audio is recorded with the video
The file SHALL contain the sounds of the sound sections, 44.1 kHz stereo, sample accurate with the
video. When sound is disabled the file SHALL have a silent track and Phoenix SHALL send a warning.

#### Scenario: Music starting before the range
- **WHEN** a sound section started before `startTime`
- **THEN** the video starts at the matching position of the music

### Requirement: Output files
Files SHALL be written to `data/output/` (created if needed). `avi` SHALL hold uncompressed BGR24
video and PCM audio; `mp4` SHALL hold H.264 video at CRF 16 (BT.709) and AAC audio. A file SHALL
only appear with its final name when the recording completes.

#### Scenario: Failed recording
- **WHEN** writing fails, for example because the disk is full
- **THEN** the status is `failed` with a message, and the partial file is deleted

### Requirement: Cancellation
`recording.cancel` SHALL stop the recording at the next frame, delete the partial file and report
state `cancelled`. `ESC` in the engine window SHALL do the same, and closing the window SHALL
cancel before exiting.

#### Scenario: Cancel from the editor
- **WHEN** `recording.cancel` arrives during the recording
- **THEN** within one frame the status is `cancelled` and no file is left

### Requirement: Progress and status
While active, Phoenix SHALL send `recording.status` at least every 500 ms, except while a single
frame is being rendered, with state, progress (recorded frames / total frames), frame, total
frames, resolution and file. A client SHALL receive the current status when it connects and when
it sends `recording.query`.

#### Scenario: Editor reconnects
- **WHEN** a client connects during a recording
- **THEN** it receives the status of the active recording and can cancel it

### Requirement: The project is locked while recording
While recording, Phoenix SHALL ignore transport and input commands and local input other than
`ESC`, SHALL answer `409` with code `recording-busy` to asset, graphics, demo settings, section
and loop changes, and SHALL send a warning with code `change-rejected`.

#### Scenario: Section edited during recording
- **WHEN** the editor sends a section update during a recording
- **THEN** Phoenix answers `409`, the sections are not changed and the recording continues

### Requirement: The engine returns to its previous state
When a recording ends for any reason, Phoenix SHALL restore demo time, play or pause state, frame
rate setting and audio output, and SHALL re-initialize the sections as after a seek.

#### Scenario: Recording while paused
- **WHEN** a recording started with the demo paused at second 12 ends
- **THEN** the demo is paused at second 12
