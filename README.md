<h1>
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/assets/citrus-wordmark-dark.webp">
    <img src="docs/assets/citrus-wordmark-light.webp" alt="Citrus" width="300">
  </picture>
</h1>

![Citrus](screenshot.png)

Floating radial file converter and quick tools for [Omarchy](https://omarchy.org/) and Hyprland, inspired by [Tangerine for Mac](https://tangerineformac.com). Citrus renders as a frameless, transparent Wayland `wlr-layer-shell` overlay right at your cursor — no tiled window, no titlebar, and it auto-dismisses once your conversion finishes.

All conversions run 100% locally on your machine using standard Linux CLI tools (`magick`, `ffmpeg`, `gs`, `poppler`, `qpdf`, `libreoffice`, `tar`, `zip`, `zbarimg`) and never modify your original files.

## Inspiration & Credit

Citrus was inspired by [**Tangerine for Mac**](https://tangerineformac.com) — we loved its effortless cursor-first radial file conversion workflow so much that we built a native open-source counterpart for Linux (Omarchy & Hyprland). If you're on macOS, check out the original Tangerine!

## Install (Omarchy / Arch Linux)

```sh
git clone https://github.com/tony-roslund/citrus.git
cd citrus
./bin/install
```

This builds Citrus with `qmake6` + `make` and installs the Arch package (`citrus` binary, desktop entry, icon, and [HELP.md](HELP.md)).

### Optional: Global Hyprland Keybinding (Omarchy)

Add this to `~/.config/hypr/bindings.lua` and run `hyprctl reload` to summon or toggle Citrus from anywhere:

```lua
-- Citrus: floating radial file converter overlay.
o.bind("SUPER + ALT + C", "Citrus", "citrus")
```

## Workflows

- **Copy & Summon:** Copy files in your file manager (`Ctrl+C`) and summon Citrus — the radial wheel pops up directly at your cursor with valid formats ready. Click a slice or press `1`–`8`, and it converts and fades away.
- **Drag & Drop-to-Slice:** Summon Citrus with no files to get a compact floating drop-orb (clicks outside pass straight through to apps underneath). Drag any file over the orb to bloom the matching radial wheel, and drop straight onto a format slice to convert in one motion.
- **Right-Click / CLI:** Open files with Citrus from your file manager or run `citrus photo.png`. Running `citrus` a second time toggles the overlay off.
- **Built-in Help:** Click **`? Help`** on the orb or wheel center, press **`?`** / **`F1`**, or run `citrus guide` in a terminal. See [HELP.md](HELP.md) for the full guide.

## Supported Conversions & Tools

| Category | Convert Formats | Quick Tools |
| :--- | :--- | :--- |
| **Images** | PNG, JPEG, WebP, AVIF, HEIC, TIFF, GIF, PDF, ICO | Compress, Strip EXIF, Resize 50%, Fit 1920px, Grayscale, Square Crop, Read QR, Combine to PDF |
| **Video** | MP4, MOV, MKV, WebM, AVI, GIF, MP3, WAV | Compress, Make GIF, Extract Audio, Mute, Snapshot, 2x Speed, 720p, Strip Metadata |
| **Audio** | MP3, M4A, WAV, FLAC, OGG, Opus, AIFF | Compress, Normalize, Mono, 1.5x Speed, Trim Silence, Strip Metadata |
| **PDF** | PNG, JPEG, TIFF, TXT | Compress, Merge PDFs, Split Pages, Linearize, Extract Text, Page PNGs |
| **Documents** | PDF, DOCX, ODT, TXT, HTML, RTF | Export PDF, Plain Text, Zip Files |
| **Subtitles** | SRT, VTT, ASS, TXT | Strip Timestamps, Zip Files |
| **Archives** | ZIP, TAR.GZ, TAR.ZST, TAR.XZ, TAR | Extract to Folder, Repack TAR.ZST, Repack ZIP |
| **Mixed Files** | ZIP, TAR.GZ, TAR.ZST | Bundle as ZIP, TAR.GZ, or TAR.ZST |

## Keyboard Shortcuts

| Key | Action |
| :--- | :--- |
| `1`–`8` | Trigger a radial wheel slice directly |
| `Space` / `Enter` | Run the selected format or tool |
| `Tab` | Switch between **Convert** and **Tools** wheels |
| `←` / `→` / `H` / `L` | Rotate wheel selection |
| `O` | Open files via desktop portal |
| `Ctrl+V` | Paste file paths from clipboard |
| `D` | Choose a custom output folder |
| `X` / `Backspace` | Clear queued files |
| `Ctrl+Z` / `Ctrl+Shift+Z` | Undo or redo the last export |
| `Drag center` / `Shift + Arrows` | Move the floating overlay |
| `?` / `F1` | Toggle the built-in help guide |
| `Esc` / Right-click | Cancel conversion or dismiss overlay |

## Headless CLI

```sh
citrus guide                              # Print the built-in help guide
citrus formats photo.png --json           # List valid formats and tools
citrus convert webp photo.png --json      # Convert headlessly
citrus tool compress hero.jpg --out ./exports --json
citrus tool merge-pdf part1.pdf part2.pdf --json
citrus skill install                      # Install the bundled agent skill
```

## Development

```sh
./bin/build     # Compile build/citrus with qmake6 + make
./bin/test      # Run the offscreen Qt Test suite
./bin/install   # Build and install the Arch package
```

## License

MIT — see [LICENSE](LICENSE).
