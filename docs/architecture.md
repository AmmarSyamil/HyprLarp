# Architecture

`src/main.cpp` delegates to `app/Application`. The first playback instance holds the producer lock and forks a background producer; each playback invocation runs a consumer. The producer inherits the lock, so stopping the first consumer does not start a second producer while other consumers are active. `--setting` opens the GUI; `--producer` runs the producer in the foreground.

| Module | Responsibility |
| --- | --- |
| `src/app` | Command-line modes, instance lock, process startup, readiness |
| `src/config` | Shared path resolution, JSON validation and atomic saves |
| `src/producer` | Video selection, playback timing, publication, shutdown |
| `src/video` | FFmpeg decode and packed RGBA conversion, with no IPC dependency |
| `src/ipc` | Mapped memory, frame slots, consumer registry, startup layout format |
| `src/consumer` | Frame selection, layout refresh, terminal session lifecycle |
| `src/hyprland` | Unix socket transport, compositor commands and events, client/workspace queries |
| `src/geometry` | Viewport calculation and crop-to-cell placement |
| `src/terminal` | Terminal process discovery and grid measurement |
| `src/rendering` | Kitty commands and the lifetime of each transmitted frame |
| `src/gui` | Settings window, workspace preview, and draggable video overlay |

The producer owns the decoder and the ring. It waits for a frame's playback timestamp before publishing it. At the end of a loop it checks for a new video path. Once the new source has decoded its first frame and a replacement ring is ready, the producer swaps to that ring; a failed switch keeps the current source. Consumers reopen the ring and recompute their crop when its inode changes.

The producer still publishes the startup workspace snapshot on `/HyprLarp_layout`. Live consumers do not read that snapshot: they use their own terminal measurements and Hyprland events, with periodic refresh as a fallback. `WindowQuery` uses `HyprlandIPC`, which uses `SocketTransport`; transport does not depend on either higher-level module.

Resource owners release file descriptors, mappings, FFmpeg contexts, and SHM names on teardown. Consumers register their **application** PIDs, not Kitty's, so a dead consumer can be pruned independently of its terminal. The producer exits when the registry no longer contains a live consumer. Signals request normal shutdown rather than running cleanup inside the signal handler.
