# Live preview (WebRTC)

Phoenix streams its window to the **Preview** panel of Cacablu over WebRTC, so the demo can be
watched and controlled from the editor.

## Activation

Opening the Preview panel in Cacablu turns streaming on, and closing it turns it off. It can also be
enabled at startup:

```bat
Phoenix.exe enableStreaming
```

or from the **Config** panel of the engine, with `Enable WebRTC preview streaming`.

Cacablu negotiates the connection (offer, answer and ICE candidates) through the editor API
WebSocket, so the preview needs slave mode. The API only listens on `127.0.0.1`: the editor runs on
the same computer.

## What is sent

- **Video:** H.264 of the Phoenix window, including the debug panels, so they can be used with the
  mouse and keyboard from the Preview panel. Use [recording](recording.md) for a clean video.
- **Audio:** the sound of the demo, converted to G.711 µ-law, 8 kHz mono. It is a monitoring
  signal; while the editor receives it, Phoenix does not play it on the local speakers.

## Settings

In the **Config** panel, while streaming is enabled:

| Setting | Default | Range |
|---|---|---|
| Max width / Max height | 1280 x 720 | Larger windows are scaled down keeping the aspect |
| FPS | 30 | 10 to 60 |
| Bitrate (Mbps) | 8 | 1 to 50 |
| Encoder preset | `ultrafast` | `ultrafast`, `veryfast`, `faster` |

The settings are not saved: they return to the defaults when streaming is enabled again.

Frames are captured at most at the FPS above, independently of the render rate. If encoding cannot
keep up, Phoenix drops preview frames instead of slowing down the demo.
