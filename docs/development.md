# Development and verification

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The executable is `build/hyprlarp`. CMake exports `build/compile_commands.json` for editor tooling and `clang-tidy`. Set `-DBUILD_TESTING=OFF` to build without tests. The old standalone `producer`, `consumer`, `consumer_debug`, and `GUI` targets were retired; use `hyprlarp --producer`, `hyprlarp`, or `hyprlarp --setting` instead. Restart any running producer and consumers together before using the new build.

The tests cover config round-tripping, viewport geometry, fragmented Unix socket responses, cross-process frame reads and ring replacement, Kitty frame staging and escape commands, decoding and rewind, Qt settings offscreen, and CLI help. The IPC tests may report a skip in a sandbox that prohibits POSIX SHM objects or Unix sockets. Prototypes under `experiments/` are not build targets.

Format production and test sources with `clang-format` before submitting changes. For a targeted lint check, run `clang-tidy -p build src/app/Application.cpp`. Use PascalCase for modules and types, camelCase for functions and locals, a trailing underscore for private data members, and UPPER_SNAKE_CASE for constants.

## Live Hyprland/Kitty checklist

- Open `build/hyprlarp --setting`, select `assets/video.mp4`, drag and resize the overlay, save, then reopen the GUI and confirm it reloads the saved placement.
- Run `build/hyprlarp` in a Kitty terminal overlapping the video rectangle. Verify a complete playback loop and check that playback stops when the terminal moves outside the rectangle.
- Start playback from a second Kitty window on the same workspace. Move and resize both windows and confirm that adjacent crops stay aligned. Stop the first consumer with Ctrl+C; the second should continue.
- Save a different video source in settings. Expect the producer to switch at the end of the current loop. An unreadable source should leave the old source running; check `/tmp/hyprlarp_producer.log`.
- Stop all consumers. Check that the background producer exits and its shared-memory names disappear. The foreground producer can also be stopped with SIGINT or SIGTERM.
- For a CPU and RSS comparison, test both builds with the same clip, workspace, window sizes, and time interval. Measure producer and consumer processes separately.

Set `HYPRLARP_DEBUG=1` to enable debug logging on stderr. Background producer logs go to `/tmp/hyprlarp_producer.log`.
