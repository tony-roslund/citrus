---
name: citrus
description: >
  Convert media, images, PDFs, documents, subtitles, and archives locally via
  the Citrus CLI without modifying original files.
---

# Citrus CLI

Citrus converts files and runs quick media/document tools locally without
overwriting source files. Every headless command supports `--json` and exits
`0` on success or `1` with errors on `stderr`.

## Commands

- Inspect available formats and tools for one or more files:
  `citrus formats photo.png --json`
- Convert files (outputs saved beside originals unless `--out <dir>` is given):
  `citrus convert webp photo.png --json`
  `citrus convert mp3 interview.wav --out ./exports --json`
- Run a quick tool:
  `citrus tool compress hero.jpg --json`
  `citrus tool strip-metadata photo.jpg --json`
  `citrus tool merge-pdf part1.pdf part2.pdf --json`
  `citrus tool read-qr ticket.png --json`
- Launch the desktop radial wheel UI with preloaded files:
  `citrus open photo.png`
