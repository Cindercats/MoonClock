"""Makes a release: the files for the installer web page and for wireless updates.

Steps (see DEVELOPMENT.md, "Making a release"):
  1. change the version in firmware/include/Version.h and in web/index.html
  2. pio run                      (builds the program)
  3. python tools/make_release.py

It writes the folder docs/, ready to publish with GitHub Pages:
  docs/index.html                       the installer page (wired install, Windows and Android)
  docs/manifest.json                    tells the installer page what to install
  docs/firmware/bootloader.bin, partitions.bin, boot_app0.bin
                                        with MoonClock-update.bin, the pieces the installer page writes. They
                                        leave out the settings area, so a USB install keeps the settings
  docs/firmware/MoonClock-full.bin      everything in one file, for flashing by hand. It ERASES the settings
  docs/firmware/MoonClock-update.bin    the program only, for the web page's "Firmware Update" card

Options:  --env NAME     the PlatformIO environment (default esp32c3_supermini)
          --build-dir D  use another build folder
          --boot-app0 F  use another boot_app0.bin
"""
import argparse
import glob
import json
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
SLOT_SIZE = 0x1E0000  # the program slot size in partitions_ota.csv
SECTOR = 0x1000       # flash is erased in blocks of this size


def fail(message):
    sys.exit("make_release: " + message)


def check_app_image(data):
    """The same test the clock makes on an uploaded file (UpdateCheck.cpp)."""
    if len(data) < 48:
        return "the file is too small"
    if data[0] != 0xE9:
        return "it is not an ESP image"
    if data[12] | (data[13] << 8) != 5:
        return "it is not for an ESP32-C3"
    if data[0x20:0x24] != bytes([0x32, 0x54, 0xCD, 0xAB]):
        return "it has no application description (is it the full image?)"
    return None


def contains_home_folder(data):
    """True if the program gives away this computer's home folder (see pio_hide_paths.py)."""
    home = os.path.expanduser("~")
    spellings = (home.replace("\\", "/"), home.replace("/", "\\"))
    return any(s.lower().encode() in data.lower() for s in spellings)


def settings_area():
    """Where the settings are kept: the start and end of nvs in partitions_ota.csv."""
    for line in open(os.path.join(ROOT, "partitions_ota.csv"), encoding="utf-8"):
        fields = [f.strip() for f in line.split("#")[0].split(",")]
        if len(fields) >= 5 and fields[2] == "nvs":
            return int(fields[3], 0), int(fields[3], 0) + int(fields[4], 0)
    fail("partitions_ota.csv has no nvs line")


def check_parts(parts, area):
    """parts: (offset, size) of each piece. Says what is wrong if one would erase the
    settings or another piece, counting the whole of every flash sector it touches."""
    end_of_last = 0
    for offset, size in sorted(parts):
        end = (offset + size + SECTOR - 1) // SECTOR * SECTOR
        if offset % SECTOR:
            return "the piece at 0x%x does not start on a sector" % offset
        if offset < area[1] and end > area[0]:
            return "the piece at 0x%x would erase the saved settings" % offset
        if offset < end_of_last:
            return "the piece at 0x%x overlaps the one before it" % offset
        end_of_last = end
    return None


def find_boot_app0(explicit):
    if explicit:
        return explicit
    core = os.environ.get("PLATFORMIO_CORE_DIR") or os.path.join(os.path.expanduser("~"), ".platformio")
    found = glob.glob(os.path.join(core, "packages", "framework-arduinoespressif32*", "tools", "partitions", "boot_app0.bin"))
    if not found:
        fail("cannot find boot_app0.bin under %s. Pass --boot-app0 FILE" % core)
    return found[0]


def esptool_command():
    core = os.environ.get("PLATFORMIO_CORE_DIR") or os.path.join(os.path.expanduser("~"), ".platformio")
    local = glob.glob(os.path.join(core, "packages", "tool-esptoolpy*", "esptool.py"))
    if local:
        return [sys.executable, local[0]]
    return [sys.executable, "-m", "esptool"]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--env", default="esp32c3_supermini")
    parser.add_argument("--build-dir")
    parser.add_argument("--boot-app0")
    args = parser.parse_args()

    version_h = open(os.path.join(ROOT, "firmware", "include", "Version.h"), encoding="utf-8").read()
    version = re.search(r'MOONCLOCK_VERSION "([^"]+)"', version_h).group(1)
    if re.search(r"TEST_UPDATE_BUILD\s+1", version_h):
        fail("firmware/include/Version.h has TEST_UPDATE_BUILD set to 1. Set it to 0 before making a release")
    build = args.build_dir or os.path.join(ROOT, ".pio", "build", args.env)
    parts = {name: os.path.join(build, name) for name in ("bootloader.bin", "partitions.bin", "firmware.bin")}
    for name, path in parts.items():
        if not os.path.isfile(path):
            fail("%s not found. Run 'pio run' first (looked in %s)" % (name, build))
    boot_app0 = find_boot_app0(args.boot_app0)

    app = open(parts["firmware.bin"], "rb").read()
    problem = check_app_image(app)
    if problem:
        fail("firmware.bin was refused: " + problem)
    for name, path in parts.items():
        if contains_home_folder(open(path, "rb").read()):
            fail("%s contains the path of your home folder. Check tools/pio_hide_paths.py is in platformio.ini, then rebuild" % name)
    if len(app) > SLOT_SIZE:
        fail("the program is %d bytes but a program slot holds %d. Remove something or change partitions_ota.csv" % (len(app), SLOT_SIZE))

    docs = os.path.join(ROOT, "docs")
    out = os.path.join(docs, "firmware")
    os.makedirs(out, exist_ok=True)
    full = os.path.join(out, "MoonClock-full.bin")
    update = os.path.join(out, "MoonClock-update.bin")

    command = esptool_command() + ["--chip", "esp32c3", "merge_bin", "-o", full,
                                   "0x0", parts["bootloader.bin"], "0x8000", parts["partitions.bin"],
                                   "0xe000", boot_app0, "0x10000", parts["firmware.bin"]]
    result = subprocess.run(command, capture_output=True, text=True)
    if result.returncode != 0:
        fail("esptool could not make the full image:\n" + result.stdout + result.stderr)

    merged = open(full, "rb").read()
    if merged[0x10000:0x10000 + len(app)] != app or len(merged) < 0x10000 + len(app):
        fail("the full image does not contain the program where expected")

    # the pieces for the installer page: everything except the settings area
    pieces = [(0x0, parts["bootloader.bin"], "bootloader.bin"), (0x8000, parts["partitions.bin"], "partitions.bin"),
              (0xe000, boot_app0, "boot_app0.bin"), (0x10000, parts["firmware.bin"], "MoonClock-update.bin")]
    problem = check_parts([(offset, os.path.getsize(path)) for offset, path, _ in pieces], settings_area())
    if problem:
        fail(problem)
    for _, path, name in pieces:
        shutil.copyfile(path, os.path.join(out, name))

    # the installer page and its manifest. Without new_install_prompt_erase the installer
    # erases the whole clock first; with it, there is a tick box that starts unticked
    page = open(os.path.join(ROOT, "tools", "installer", "index.html"), encoding="utf-8").read()
    page = page.replace("{{VERSION}}", version).replace("{{UPDATE_KB}}", str(round(len(app) / 1024)))
    open(os.path.join(docs, "index.html"), "w", encoding="utf-8", newline="\n").write(page)
    manifest = json.dumps({
        "name": "Moon Clock", "version": version, "new_install_prompt_erase": True,
        "builds": [{"chipFamily": "ESP32-C3",
                    "parts": [{"path": "firmware/" + name, "offset": offset} for offset, _, name in pieces]}],
    }, indent=2) + "\n"
    open(os.path.join(docs, "manifest.json"), "w", encoding="utf-8", newline="\n").write(manifest)
    open(os.path.join(docs, ".nojekyll"), "w").close()

    print("Version %s" % version)
    print("  program   %7d bytes  (%d%% of a program slot)" % (len(app), round(100 * len(app) / SLOT_SIZE)))
    print("  full      %7d bytes  %s" % (len(merged), full))
    print("  update    %7d bytes  %s" % (len(app), update))
    print("Now publish the docs folder (see DEVELOPMENT.md).")


if __name__ == "__main__":
    main()
