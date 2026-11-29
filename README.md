# Citrus

![Citrus](screenshot.png)

Floating radial file converter and quick tools for Omarchy, inspired by Tangerine for Mac. Citrus renders as a frameless, transparent Wayland `wlr-layer-shell` overlay right at your cursor — no tiled window, no titlebar, and it auto-dismisses once your conversion finishes.

## Workflows

- **Copy & Summon:** Copy files in your file manager (`Ctrl+C`) and launch Citrus — the radial wheel pops up directly under your cursor with valid formats ready. Click a slice or press `1`–`8`, and it converts and fades away.
- **Drag & Drop-to-Slice:** Launch Citrus with no files to summon a compact floating drop-orb (clicks outside pass straight through to apps underneath). Drag any file over the orb and it blooms into the matching radial wheel — drop directly onto a format slice to convert in one motion.
- **Right-Click / CLI:** Open files with Citrus from your file manager or run `citrus photo.png`. Running `citrus` a second time toggles the overlay off.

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
| `Esc` / Right-click | Cancel conversion or dismiss overlay |
| `?` | Toggle the shortcuts overlay |

## Headless CLI

```sh
citrus formats photo.png --json
citrus convert webp photo.png --json
citrus tool compress hero.jpg --out ./exports --json
citrus tool merge-pdf part1.pdf part2.pdf --json
citrus skill install
```

## Build & Install

```sh
./bin/build     # Compile build/citrus with qmake6 + make
./bin/test      # Run the offscreen Qt Test suite
./bin/install   # Build and install the Arch package into the launcher
```

## License

MIT — see [LICENSE](LICENSE).
