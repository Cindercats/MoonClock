"""Makes a release: the files for the installer web page and for wireless updates.

Steps (see DEVELOPMENT.md, "Making a release"):
  1. change the version in firmware/include/Version.h and in web/index.html
  2. pio run                      (builds the program)
  3. python tools/make_release.py

It writes the folder docs/, ready to publish with GitHub Pages:
  docs/index.html                       the installer page (wired install, Windows and Android)
  docs/manifest.json                    tells the installer page what to install
  docs/firmware/MoonClock-full.bin      everything: bootloader, partitions and program (first install, rescue)
  docs/firmware/MoonClock-update.bin    the program only, for the web page's "Firmware Update" card

Options:  --env NAME     the PlatformIO environment (default esp32c3_supermini)
          --build-dir D  use another build folder
          --boot-app0 F  use another boot_app0.bin
"""
import argparse
import glob
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
SLOT_SIZE = 0x1E0000  # the program slot size in partitions_ota.csv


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
    shutil.copyfile(parts["firmware.bin"], update)

    merged = open(full, "rb").read()
    if merged[0x10000:0x10000 + len(app)] != app or len(merged) < 0x10000 + len(app):
        fail("the full image does not contain the program where expected")

    # the installer page and its manifest
    page = open(os.path.join(ROOT, "tools", "installer", "index.html"), encoding="utf-8").read()
    page = page.replace("{{VERSION}}", version).replace("{{UPDATE_KB}}", str(round(len(app) / 1024)))
    open(os.path.join(docs, "index.html"), "w", encoding="utf-8", newline="\n").write(page)
    manifest = ('{\n  "name": "Moon Clock",\n  "version": "%s",\n  "new_install_prompt_erase": false,\n'
                '  "builds": [\n    {\n      "chipFamily": "ESP32-C3",\n      "parts": [ { "path": "firmware/MoonClock-full.bin", "offset": 0 } ]\n    }\n  ]\n}\n') % version
    open(os.path.join(docs, "manifest.json"), "w", encoding="utf-8", newline="\n").write(manifest)
    open(os.path.join(docs, ".nojekyll"), "w").close()

    print("Version %s" % version)
    print("  program   %7d bytes  (%d%% of a program slot)" % (len(app), round(100 * len(app) / SLOT_SIZE)))
    print("  full      %7d bytes  %s" % (len(merged), full))
    print("  update    %7d bytes  %s" % (len(app), update))
    print("Now publish the docs folder (see DEVELOPMENT.md).")


if __name__ == "__main__":
    main()
