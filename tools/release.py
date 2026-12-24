#!/usr/bin/env python3
"""Turn a tested build into a GitHub release, which is where every board looks for updates.

    python3 tools/release.py build/hands_os.bin "What is new, in one short line"
        publishes it (needs the GitHub CLI, gh, signed in)

    python3 tools/release.py build/hands_os.bin "What is new, in one short line" some/folder
        only writes the two files, to add to a release on github.com by hand

The version comes from main/plat.h and has to match the one inside the file.
"""
import json, pathlib, re, subprocess, sys, tempfile, urllib.parse

REPO = "showaibbinnasir/hands-OS"
SLOT = 0xA00000                                   # size of one app slot in partitions.csv


def app_info(data):
    """Version and project name from the ESP-IDF app description."""
    if len(data) < 288 or data[0] != 0xE9 or data[32:36] != b"\x32\x54\xCD\xAB":
        sys.exit("That isn't an ESP-IDF app file.")
    text = lambda a, n: data[a:a + n].split(b"\0")[0].decode()
    return text(48, 32), text(80, 32)


def gh(*args):
    r = subprocess.run(["gh", *args], text=True, capture_output=True)
    if r.returncode:
        sys.exit("GitHub said no: " + (r.stderr.strip() or r.stdout.strip()))
    return r.stdout.strip()


def write_files(folder, data, version, tag, notes):
    (folder / "hands-os.bin").write_bytes(data)
    (folder / "update.json").write_text(json.dumps({
        "version": version,
        "url": f"https://github.com/{REPO}/releases/download/{tag}/hands-os.bin",
        "notes": notes}, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    return [str(folder / "hands-os.bin"), str(folder / "update.json")]


def main():
    if len(sys.argv) not in (3, 4):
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
    if len(sys.argv) == 4:
        folder = pathlib.Path(sys.argv[3])
        folder.mkdir(parents=True, exist_ok=True)
        write_files(folder, data, version, tag, notes)
        q = urllib.parse.urlencode({"tag": tag, "target": "main", "title": f"hands OS {version}", "body": notes})
        print(f"Add both files from {folder} here, then publish:\nhttps://github.com/{REPO}/releases/new?{q}")
        return
    with tempfile.TemporaryDirectory() as d:
        files = write_files(pathlib.Path(d), data, version, tag, notes)
        # a draft first, so no board can see the release before both files are there
        gh("release", "create", tag, *files, "-R", REPO, "--draft", "--target", "main",
           "--title", f"hands OS {version}", "--notes", notes)
        print(gh("release", "edit", tag, "-R", REPO, "--draft=false", "--latest"))


main()
