#!/usr/bin/env python3
"""Turn a tested build into a GitHub release, which is where every board looks for updates.

    python3 tools/release.py build/hands_os.bin "What is new, in one short line"
        publishes it (needs the GitHub CLI, gh, signed in)

    python3 tools/release.py build/hands_os.bin "What is new, in one short line" some/folder
        only writes the two files, to add to a release on github.com by hand

    python3 tools/release.py --check "What is new, in one short line"
        only checks that this version isn't out yet and that the note fits

On GitHub, the "Firmware" workflow does all of this. The version comes from main/plat.h and has to match the one inside the file.
"""
import json, os, pathlib, re, subprocess, sys, tempfile, urllib.parse

REPO = "showaibbinnasir/hands-OS"
SLOT = 0x1000000 - 0xA50000                       # the second app slot starts at 0xA50000, and boards can't check an update that goes past 16 MB of flash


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
    notes = sys.argv[2].strip()
    if not notes or len(notes.encode()) > 95 or '"' in notes or "\\" in notes or not notes.isprintable():
        sys.exit("The note must be one line, under 95 characters, without double quotes or backslashes.")
    root = pathlib.Path(__file__).resolve().parent.parent
    want = re.search(r'OS_VERSION "([\d.]+)"', (root / "main/plat.h").read_text())[1]
    if sys.argv[1] == "--check":
        tags = subprocess.run(["gh", "api", f"repos/{REPO}/releases?per_page=100", "--jq", ".[].tag_name"], text=True, capture_output=True)
        if tags.returncode:
            sys.exit("GitHub said no: " + tags.stderr.strip())
        if "v" + want in tags.stdout.split():
            sys.exit(f"Version {want} is already released. Raise OS_VERSION in main/plat.h first.")
        print(f"Version {want} is ready to release.")
        return
    data = pathlib.Path(sys.argv[1]).read_bytes()
    version, project = app_info(data)
    if project != "hands_os" or version != want:
        sys.exit(f"The file is {project} {version}, but main/plat.h says {want}. Build again first.")
    if len(data) > SLOT:
        sys.exit(f"The file is {len(data)} bytes. Boards refuse updates over {SLOT}: they would go past 16 MB of flash in the second slot.")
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
        gh("release", "create", tag, *files, "-R", REPO, "--draft", "--target", os.environ.get("RELEASE_TARGET", "main"),
           "--title", f"hands OS {version}", "--notes", notes)
        print(gh("release", "edit", tag, "-R", REPO, "--draft=false", "--latest"))


main()
