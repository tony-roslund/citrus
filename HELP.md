# Citrus Help Guide

Citrus is a fast, local floating file converter and quick-tools overlay for Omarchy, inspired by Tangerine for Mac (https://tangerineformac.com). All conversions run locally on your machine and never modify your original files.

## Ways to Use Citrus

1. **Copy & Summon (fastest keyboard flow)**
   - Select one or more files in your file manager and copy them (`Super + C` or `Ctrl + C`).
   - Summon Citrus (`Super + Alt + C`, or open **Citrus** from the launcher).
   - The radial wheel pops up right at your cursor. Click a slice or press `1`–`8` (`Tab` switches between **Convert** and **Tools**).
   - Outputs are saved atomically beside the originals and the overlay auto-dismisses after showing size savings.

2. **Drag & Drop-to-Slice**
   - Summon Citrus with no files copied to open the compact floating drop-orb (clicks outside pass straight through to apps underneath).
   - Drag file(s) from your file manager onto the orb — it expands into the matching radial wheel while you drag.
   - Drop directly onto a format or tool slice to convert in one motion.

3. **Browse or Open With**
   - Click the drop-orb or press `O` to open the native file picker.
   - Right-click any supported file in your file manager and choose **Open With → Citrus**.

## Moving & Dismissing

- **Move the drop-orb:** Left-click and drag anywhere on the orb.
- **Move the radial wheel:** Drag the center hub, or hold `Alt` + drag (or middle-drag) anywhere on the wheel.
- **Keyboard nudge:** `Shift + Arrow keys` moves the overlay in 60px steps.
- **Dismiss / toggle off:** Press `Esc`, right-click, or press `Super + Alt + C` again.

## Keyboard Shortcuts

| Key | Action |
| :--- | :--- |
| `1`–`8` | Run radial wheel slice directly |
| `Space` / `Enter` | Run the highlighted slice |
| `Tab` | Switch between **Convert** and **Tools** |
| `←` / `→` / `H` / `L` | Rotate wheel selection |
| `O` | Open files via desktop portal |
| `Ctrl+V` | Paste file paths from clipboard |
| `D` | Choose a custom output folder |
| `X` / `Backspace` | Clear queued files |
| `Ctrl+Z` / `Ctrl+Shift+Z` | Undo or redo the last export |
| `Shift + Arrows` | Nudge the floating overlay |
| `?` / `F1` | Open or close this help guide |
| `Esc` / Right-click | Cancel conversion or dismiss overlay |

## Supported Categories

- **Images:** PNG, JPEG, WebP, AVIF, HEIC, TIFF, GIF, PDF, ICO — Tools: Compress, Strip EXIF, Resize 50%, Fit 1920px, Grayscale, Square Crop, Read QR, Combine to PDF.
- **Video:** MP4, MOV, MKV, WebM, AVI, GIF, MP3, WAV — Tools: Compress, Make GIF, Extract Audio, Mute, Snapshot, 2x Speed, 720p, Strip Metadata.
- **Audio:** MP3, M4A, WAV, FLAC, OGG, Opus, AIFF — Tools: Compress, Normalize, Mono, 1.5x Speed, Trim Silence, Strip Metadata.
- **PDF:** PNG, JPEG, TIFF, TXT — Tools: Compress, Merge PDFs, Split Pages, Web Linearize, Extract Text, Page PNGs.
- **Documents:** PDF, DOCX, ODT, TXT, HTML, RTF — Tools: Export PDF, Plain Text, Zip Files.
- **Subtitles:** SRT, VTT, ASS, TXT — Tools: Strip Timestamps, Zip Files.
- **Archives:** ZIP, TAR.GZ, TAR.ZST, TAR.XZ, TAR — Tools: Extract to Folder, Repack TAR.ZST, Repack ZIP.
- **Mixed Files:** Bundle any mix of files as ZIP, TAR.GZ, or TAR.ZST.

## Command Line

```sh
citrus guide                              # Print this help guide
citrus formats photo.png --json           # List valid formats and tools
citrus convert webp photo.png --json      # Convert headlessly
citrus tool compress hero.jpg --json      # Run a quick tool headlessly
citrus open photo.png                     # Launch overlay with files
```
