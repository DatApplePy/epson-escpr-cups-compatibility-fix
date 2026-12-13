# Epson ESC/P-R compatibility fix for CUPS 2.4.21

Unofficial source-level workaround for blank pages with Epson ESC/P-R 1.8.10 after updating CUPS to 2.4.21. Verified on CachyOS with an Epson XP-245 over AppSocket.

## Symptoms

- PDF and text jobs complete but produce blank sheets; the print head does not move.
- PNG jobs can fail with `cfFilterImageToRaster: Unable to send raster data`.
- Standalone copying and nozzle checks work normally.

## Cause

The Epson wrapper requests up to 128 complete raster lines per `cupsRasterReadPixels()` call. CUPS 2.4.21 requires the requested length to equal `cupsBytesPerLine` and returns zero otherwise. The wrapper treats zero as end of page and exits without forwarding pixel data.

Relevant source: [CUPS v2.4.21 raster-stream.c](https://github.com/OpenPrinting/cups/blob/v2.4.21/cups/raster-stream.c#L733-L738). This is a downstream compatibility fix, not a claim that CUPS has a bug.

The fix changes `CUPS_READ_LINE` from 128 to 1 in `src/wrapper.c`.

## Verified results

Tested with CUPS/libcups 2:2.4.21-1, cups-filters 2.0.1-3.1, Ghostscript 10.08.1-1.1 and ESC/P-R 1.8.10 on x86_64 CachyOS. Both the old and new header APIs successfully read all 4126 lines individually from the same raster file (2892 × 4126 RGB pixels, 360 dpi, 8676 bytes per line).

| Wrapper | ESC/P-R output from same raster input |
| --- | ---: |
| Original | 260 bytes |
| Patched | approximately 899 KiB |

Actual printing was also restored. No CUPS or Ghostscript downgrade was needed. Other models and architectures have not been tested.

## Arch Linux / CachyOS

Review the included historical AUR-based PKGBUILD before building. It preserves the original source checksum and applies a whitespace-tolerant substitution with a verification step. Prefer an official updated package once available. Install `base-devel` and any required build tools first.

```sh
cd archlinux
makepkg -Csi
sudo systemctl restart cups.service
```

This replaces the installed ESC/P-R package with a local build (1.8.10-1.2). Do not use sudo with makepkg. A future package update may replace this workaround. The repository does not distribute Epson binaries or full sources.

For other distributions, from the extracted Epson 1.8.10 source directory, apply the patch with whitespace matching (the original macro contains a tab):

```sh
patch -l -p1 < /path/to/patches/cups-2.4.21-compatibility.patch
```

Then rebuild using the distribution's normal packaging process.

## Reproduce the API behavior

On a configured CUPS system, generate a raster file without sending a print job (adjust the PPD path for your printer):

```sh
sudo cupsfilter -p /etc/cups/ppd/Epson-XP-245.ppd \
  -m application/vnd.cups-raster /usr/share/cups/data/testprint > /tmp/epson-test.raster
gcc -Wall -Wextra reproducer/raster-reproducer.c -o /tmp/raster-reproducer -lcupsimage -lcups
/tmp/raster-reproducer /tmp/epson-test.raster
```

Expected output for the tested raster and CUPS 2.4.21:

```text
Lines: 1, requested: 8676, received: 8676
Lines: 128, requested: 1110528, received: 0
```

The standalone reproducer included here is a shortened version of the diagnostic test; its exact output has not yet been independently verified. Each test opens a fresh raster stream.

## Status and licensing

The AUR maintainer has been contacted. Upstream inclusion has not been confirmed. This is an unofficial project, not affiliated with Epson or OpenPrinting.

The source patch and reproducer are provided under GPL-2.0-or-later; see LICENSE. Epson's original source and the AUR packaging retain their respective attribution and licensing. Original package: https://aur.archlinux.org/packages/epson-inkjet-printer-escpr
