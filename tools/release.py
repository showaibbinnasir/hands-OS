#!/usr/bin/env python3
"""Publish a tested build as a GitHub release, which is where every board looks for updates.

    python3 tools/release.py build/hands_os.bin "What is new, in one short line"

Needs the GitHub CLI (gh), signed in. The version comes from main/plat.h and has to match the one inside the file.
"""
import json, pathlib, re, subprocess, sys, tempfile

REPO = "showaibbinnasir/hands-OS"
SLOT = 0xA00000                                   # size of one app slot in partitions.csv


def app_info(data):
    """Version and project name from the ESP-IDF app description."""
    if len(data) < 288 or data[0] != 0xE9 or data[32:36] != b"\x32\x54\xCD\xAB":
        sys.exit("That isn't an ESP-IDF app file.")
    text = lambda a, n: data[a:a + n].split(b"\0")[0].decode()
    return text(48, 32), text(80, 32)


def gh(*args):
    return subprocess.run(["gh", *args], check=True, text=True, capture_output=True).stdout.strip()


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    data, notes = pathlib.Path(sys.argv[1]).read_bytes(), sys.argv[2]
    root = pathlib.Path(__file__).resolve().parent.parent
    want = re.search(r'OS_VERSION "([\d.]+)"', (root / "main/plat.h").read_text())[1]
    version, project = app_info(data)
    if project != "hands_os" or version != want:
        sys.exit(f"The file is {project} {version}, but main/plat.h says {want}. Build again first.")
    if len(data) > SLOT:
        sys.exit("The file is too big for an app slot.")
    if len(notes.encode()) > 95 or '"' in notes or "\\" in notes:
        sys.exit("Keep the note under 95 characters, without double quotes or backslashes.")
    tag = "v" + version
    with tempfile.TemporaryDirectory() as d:
        d = pathlib.Path(d)
        (d / "hands-os.bin").write_bytes(data)
        (d / "update.json").write_text(json.dumps({
            "version": version,
            "url": f"https://github.com/{REPO}/releases/download/{tag}/hands-os.bin",
            "notes": notes}, indent=2, ensure_ascii=False) + "\n")
        head = subprocess.run(["git", "rev-parse", "HEAD"], cwd=root, check=True, text=True, capture_output=True).stdout.strip()
        # a draft first, so no board can see the release before both files are there
        gh("release", "create", tag, str(d / "hands-os.bin"), str(d / "update.json"), "-R", REPO, "--draft",
           "--target", head, "--title", f"hands OS {version}", "--notes", notes)
        print(gh("release", "edit", tag, "-R", REPO, "--draft=false", "--latest"))


main()
