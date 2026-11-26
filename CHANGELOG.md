# Changelog

All notable changes to DwarvenView. Newest first. Dates are YYYY-MM-DD.

## 0.5.69 - 2026-11-22
### Documentation
- README: a Screenshots section (main window, crop and zoom, export, properties, preferences, and two damaged files with the corrupted notice), a "Damaged and recovered files" entry under What it does, and the new source files in the directory layout. The images live in `docs/screenshots/` in the repository and are not part of the source archive.
- No code changes.

## 0.5.68 - 2026-11-19
### Fixed
- Memory and time on huge damaged files. A PNG followed by gigabytes of junk (recovered files of 34 GB and 68 GB were seen) made libav read the junk as further frames: measured 4.2 GB of memory for a 2 GB tail and minutes of probing, twice per load, and a load abandoned by moving on kept going to the end. On a machine short of memory several such loads at once look like a crash. Now:
  - libav loads stop when the load is cancelled (an interrupt hook on both opens), and a cancelled load no longer falls through to the slower decoders.
  - A PNG is checked by walking its chunk headers (a few bytes read per chunk, however big the file). If data follows IEND, only the real image is decoded, from the first bytes of the file, in well under a second, and it is flagged as corrupted.
- An SVG that needed cutting or trimming is now flagged as corrupted, like the images. The flag was being lost when the SVG result was delivered.
- An SVG with a second document or junk containing its own closing tag after the first now steps back through the closing tags until one parses (it only tried the last).
### Added
- Tests `png-extent` (chunk walk: clean, NUL padding, garbage, truncated, 3 GB sparse tail in under a second, absurd chunk length), `cancel-stops-reading` (a load superseded while libav is inside a 6 GB file stops within seconds; fails with the hook removed) and more `damaged-image` and `svg-open` checks.
### Known limit
- A JPEG with a huge junk tail still has libav read it. Only PNG has a cheap structural end check.

## 0.5.67 - 2026-11-18
### Fixed
- SVGs with junk after the closing tag (not NUL padding: a cut-off fragment of the next recovered file, say) failed with "Extra content at the end of the document". If the normal open fails, the file is now cut after its last `</svg>` and retried.
- Firefox-style icons that paint with `fill="context-fill"` or `context-stroke` and supply no colour drew nothing and were refused. They are now retried with a default colour (mid grey, `DV_SVG_CONTEXT_COLOUR`, which shows on both black and white) and displayed. An SVG with no context paint that draws nothing is still refused.
### Added
- `svg-open` test: cut after the closing tag (with a control showing the stock opener refuses it), context paint substitution, repaint of a context-fill SVG including NUL padding, and the no-context failure.

## 0.5.66 - 2026-11-18
### Fixed
- Damaged-image salvage (0.5.65) used gdk-pixbuf's whole-file loader, which discards everything on the first error. A recovered 43 MB JPEG made of glued-together fragments ("two SOF markers") therefore still showed "Not a valid image file". The salvage now feeds the file to the incremental loader and keeps the rows decoded before the damage, matching what Okular shows. Scaled to the display size while decoding.
### Changed
- The pixbuf-to-texture step is now one shared function.

## 0.5.65 - 2026-11-18
### Added
- A damaged image that libav cannot decode, but gdk-pixbuf can partly read, is now shown instead of "Not a valid image file", with the notice "This file appears to be corrupted. Showing what could be read." drawn over it. Typical case: a recovered JPEG cut off near its start (mostly grey, with whatever survived).
- Test `damaged-image`: intact JPEG (no notice), header-only JPEG (shown and flagged, original size reported), lenient truncations (still shown), non-image (still fails, not flagged), flag cleared on the next load.
### Changed
- Images libav recognises but cannot size are now sized from the header by gdk-pixbuf (any format), not by a PNG-only reader that gave up on everything else.
### Known limit
- A truncated JPEG that libav is lenient about (cut after enough data) still displays with no notice: libav sets no corruption flag, so DwarvenView cannot tell it from a good file.
- A damaged SVG or one that fails parsing is still "Not a valid image file".

## 0.5.64 - 2026-11-17
### Fixed
- SVG files with a block of NUL bytes after the closing tag (typical of recovered or padded files) failed with "not a valid image file" on systems with newer libxml2 or librsvg, which refuse trailing NULs. DwarvenView now strips the NUL tail in memory and opens the file. UTF-16 files are left alone, and files over 256 MiB are still opened directly from disk, unsalvaged. Export from such an SVG uses the same opener.
### Added
- Test `svg-open`: the trim rule, padded and plain SVGs, relative image links after salvage, and empty, all-NUL and garbage files.

## 0.5.63 - 2026-11-02
### Fixed
- Next and previous skipped WebP files (still and animated): they could be opened directly but were never browsed to. The file check looked for the WebP marker four bytes too early. Fixed.
### Changed
- AppStream description lists the real export formats and the audio and video cover display; its URLs use the repository's capitalised name.

## 0.5.62 - 2026-11-02
### Fixed
- Opening Preferences could print a GTK warning ("Widget reports min width ... but min height ...") on newer GTK. The three explanatory notes in that window no longer wrap; their lines are broken by hand, so the window no longer contains any width-dependent sizing. The window size is unchanged.
### Changed
- README: the Export line now says what really happens. Any image, SVG included, converts to PNG, JPEG, WebP, GIF, JPEG XL, AVIF, TIFF or BMP; SVG exports as SVG only from an SVG source. It previously read as if SVG could only export to SVG.
- README, meson error message and tests/README.md point to the new DwarvenView-TestSuite repository.

## 0.5.61 - 2026-10-30
### Changed
- Scaled exports use the zscale spline64 filter when your ffmpeg accepts it, and fall back to spline36 when it does not (or ffmpeg is missing). DwarvenView asks ffmpeg itself, once, on a tiny test frame, rather than reading a version number. ffmpeg 6.1 and 7.0 both reject spline64 today, so they keep spline36; output on them is unchanged.
- Help and README text updated to match.

## 0.5.60 - 2026-10-30
### Changed
- dwarven4gtk3restore.h updated from 1.1.0 to 1.2.1. The menu spacing now applies even without a settings.ini, and the header warns instead of misbehaving if called before GTK starts. DwarvenView already calls it after GTK is up, so nothing else changed.

## 0.5.59 - 2026-10-30
### Fixed
- Closing the window (close button, Esc, Ctrl+Q, Alt+F4) while a big image was still loading waited for the load to finish; with a 243 MB PNG that was 17 seconds. It now closes at once (under a second). Switching to another file during a load is unchanged.

## 0.5.58 - 2026-10-15
### Added
- This changelog. It is installed with the README and LICENSE in the SlackBuild package.

## 0.5.57 - 2026-10-14
### Changed
- Help window: one blank line above the text and two below it.

## 0.5.56 - 2026-10-14
### Added
- Escape leaves fullscreen. It first cancels a crop box and steps a zoom back, as before; once there is nothing left to undo it leaves fullscreen.
- Preferences, Viewing, "Fullscreen: Image only": hides the menu, toolbar and status bar while fullscreen. Off by default. Keyboard shortcuts keep working.
### Changed
- The Preferences window is a little taller to fit the new option.

## 0.5.55 - 2026-10-14
### Changed
- One keyboard rule for every dialog: Enter accepts (like OK), Escape cancels (like the window's X). About, Help and Properties close on either key; Preferences saves on Enter and discards on Escape.
### Fixed
- Enter in Preferences with the Cancel button focused saved instead of cancelling.

## 0.5.54 - 2026-10-14
### Added
- Help window: a Troubleshooting note pointing at Help, About, "Log image decode calls".

## 0.5.53 - 2026-10-12
### Fixed
- About window: Escape did not close it, Enter selected the text, and Space did not toggle the debug-log checkbox. Focus now starts on the checkbox.

## 0.5.52 - 2026-10-07
### Fixed
- An SVG that is valid XML but draws nothing, or a corrupt SVG, showed a blank screen or text on black. Both now show the placeholder graphic and "Not a valid image file".

## 0.5.51 - 2026-10-07
### Fixed
- After viewing any SVG, the placeholder graphic (both "Loading..." and "Not a valid image file") never appeared again until restart.

## 0.5.50 - 2026-10-07
### Fixed
- With the loading splash turned off, or delayed, a file that is not an image showed only the text on black. A failed load now always shows the placeholder graphic.

## 0.5.49 - 2026-10-07
### Fixed
- With "Also browse audio and video files" on, an archive holding a film (zip, cbz, tar) was opened as if it were a video. Archives and documents are never shown as pictures.

## 0.5.48 - 2026-10-07
### Added
- Ctrl+Left and Ctrl+Right browse to the previous and next file, like Page Up and Page Down.
### Changed
- Preferences are split into tabs (Viewing, Browsing, Controls, Saving) so the window fits a 720p screen.
### Fixed
- With "Also browse audio and video files" on, PDFs and cbz files were treated as media. They are not.

## 0.5.47 - 2026-10-06
### Added
- Animated WebP plays. It needs libwebpdemux (part of libwebp); ffmpeg itself cannot decode animated WebP.
### Fixed
- Animations ran at a fixed speed. GIF, APNG and WebP now use the delay each frame asks for.

## 0.5.46 - 2026-10-06
### Added
- Preferences, Browsing, "Also browse audio and video files" (off by default). Off: Open and next/previous take images only. On: they take audio and video too.
- Audio with no cover art opens showing your icon theme's music icon instead of failing. A file named directly is always shown.
### Changed
- Open File's file filter respects the new option.

## 0.5.45 - 2026-10-06
### Fixed
- An mp3 with cover art opened but next/previous skipped it.
- A large video file (160 MB mkv) hung DwarvenView: every frame was decoded into memory like a GIF. A video now shows one frame, taken from about 10% in, and opens at once whatever its size.

## 0.5.44 - 2026-10-05
### Added
- README: build.sh described as a convenience alternative to configure and make, and how to run the single self-contained executable without installing.

## 0.5.43 - 2026-10-05
### Changed
- The tests ship as a separate archive (dwarvenview-tests-VERSION.zip), not in the source archive.
- README licence wording now says GPL-2.0-or-later, matching the About window and the metainfo file.

## 0.5.42 - 2026-10-05
### Added
- Properties: exiv2 as a metadata source (order: exiftool, exiv2, mediainfo, ffprobe, built-in).
- AppStream metainfo file (data/dwarvenview.metainfo.xml.in).
- A test suite (meson test with -Dtests=true) and a README Troubleshooting section.
### Security
- The last use of popen (wallpaper encoder check) is gone; ffmpeg is run with an argument list, never through a shell.

## 0.5.41 - 2026-10-04
### Changed
- The minimum versions are now measured and enforced: GTK 4.10 and GLib 2.74.
- README directory layout rewritten from the real tree.

## 0.5.40 - 2026-10-04
### Fixed
- Engine thread lifecycle: a load in progress no longer shares or resets a cancel flag with a newer load, and loading threads can no longer touch the engine after it is freed (a use-after-free).

## 0.5.39 - 2026-10-04
### Fixed
- Valid SVG files showed "Not a valid image file".
- The HDR flag carried over from one image to the next.

## 0.5.38 - 2026-10-03
### Fixed
- Crash when moving between certain images (a JPEG after a PNG, or the reverse): the colour conversion wrote 16 to 24 bytes past the end of its buffer.
- Size arithmetic in the image engine now uses size_t.

## 0.5.31 to 0.5.37 - before 2026-10-03
### Added
- Properties window (Ctrl+I, File menu, right-click menu); it follows the image as you browse.
- Crash-durable debug log (Help, About, "Log image decode calls").
- Keys: R, Shift+R, L, Shift+L (rotate), H, V (flip), Ctrl+Shift+O (open folder).
### Changed
- The About window is a plain window so it can hold the debug-log checkbox.
- Open File filter defaults to image files, with "All files" one click away.
### Fixed
- A file that failed every decoder left the window stuck on "Loading..." forever; it now says "Not a valid image file".
- GIF to GIF export.
- The About window's logo.
### Security
- Export no longer builds shell command lines: filenames with shell characters could run commands. All ffmpeg calls use argument lists.
- Predictable temporary file names are gone (a symlink could make an export overwrite or delete other files).
