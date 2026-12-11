# HyprLarp
A Hyprland utility that transforms multiple Kitty terminal windows into a single synchronized video canvas.

HyprLarp automatically detects the layout of terminal windows on a workspace, calculates the visible region of each window, and renders only the appropriate portion of the video using the Kitty Graphics Protocol.

---
## Preview
https://github.com/user-attachments/assets/17e744c0-98ad-43b6-836a-fc83983d261c

---
## How It Works

One producer decodes and publishes timed RGBA frames to a shared-memory ring. A consumer in each Kitty terminal listens for Hyprland events, measures its terminal grid, and renders only the part of the video that overlaps that grid.

See [architecture](docs/architecture.md), [rendering](docs/rendering.md), and [development and testing](docs/development.md).

---

## Requirements


Currently supported on

- Arch Linux
- Hyprland
- Kitty Terminal

Building from source requires a C++20 compiler, CMake, `pkg-config`, FFmpeg, simdjson, nlohmann JSON, Qt 6 Widgets, and OpenCV (`core` and `videoio`).

---


## Installation
### AUR

```bash
yay -S hyprlarp
```

### Build from source

```bash
git clone https://github.com/AmmarSyamil/HyprLarp.git

cd HyprLarp
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
sudo cmake --install build
```

---
## Usage 
Launch the configuration utility

> [!WARNING]
> Higher-resolution videos are more demanding. For a first run, choose the small clip at [`assets/video.mp4`](assets/video.mp4).



```bash
hyprlarp --setting # or -s; does not require Kitty
```

From each Kitty terminal you want to use as part of the canvas:

```bash
hyprlarp
```


Start the producer manually

```bash
hyprlarp --producer # or -p; run from Kitty
```

Display help

```bash
hyprlarp --help # or -h
```

## Configuration
The settings GUI, producer, and consumers use the same JSON file. The default path is below. If `XDG_CONFIG_HOME` is set to an absolute directory, HyprLarp uses `HyprLarp.json` in that directory instead.

```text
~/.config/HyprLarp.json
```

Example

```json
{
    "videoPath": "/home/user/Videos/demo.mp4",

    "cornerLocation": [
        [0, 0],
        [1920, 0],
        [0, 1080],
        [1920, 1080]
    ]
}
```

## Limitations

Current limitations

- Kitty terminal only
- Hyprland only
- Single-workspace rendering
- Linux only
- Only maintained for Arch based distros
- Performance highly degrade on higher resolution videos (Recomend using small resolution videos for better result)

---

## AI Usage

Artificial intelligence was used as a development assistant for

- debugging difficult geometry calculations
- discussing viewport algorithms
- GUI prototyping (coloring and styling)
- documentation improvements

All architectural decisions, implementation, testing, and final code were completed and reviewed manually.

---


## License

MIT License
