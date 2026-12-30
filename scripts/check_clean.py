#!/usr/bin/env python3
"""Blocks ROMs, extracted game data, builds, saves, ripped images and secrets from this repo.
  python3 scripts/check_clean.py            check the files in the index (pre-commit) or the tree (CI)
  python3 scripts/check_clean.py --history  also check every blob on every branch and tag
Exit code 1 and a list of problems if anything is found. Allowed exceptions are in ALLOW (keep it tiny)."""
import hashlib, re, subprocess, sys

BAD_EXT = re.compile(r"\.(nds|srl|gba|sav|dsv|bin|pak|narc|sdat|sseq|sbnk|swar|nclr|ncgr|nscr|ncer|nanr|nsbmd|nsbtx|nsbca|"
                     r"3dsx|cia|3ds|cxi|elf|smdh|bnr|icn|bcwav|bcstm|wav|mp3|ogg|bmp|png|jpe?g|gif|raw|zip|7z|rar|tar|gz)$", re.I)
ALLOW = {"tools/banner3d/art/logo.png", "tools/banner3d/art/portal.png", "platinum3ds/full/cia/chime.wav"}  # GPL art from GabeSud0/pokeplatinum-3ds, see THIRD_PARTY.md
# README screenshots (Nathan allowed these six, 2026-12-29): only these exact files, by SHA-256. Every other image stays blocked.
ALLOW_SHA = {
    "assets/screens/bag-wide.png": "a273afe7d16d518b1620fe2b0346e30113260c22283553e57705950d98a00985",
    "assets/screens/battle-wide.png": "78c24b23c3dc3851dd41586ef02dca216112b889efca595fa866c2e0f2240031",
    "assets/screens/route210-rain.png": "3fd3b45f4f12ef2eafd5b2b6fe2b12ddd9ce465cd4bdf8052a1ded0d94a4a4b7",
    "assets/screens/settings.png": "d7acb569b938a18f49b888e37477b9fd84c2ecbde98fa1e6480ccb9d226bf3c6",
    "assets/screens/spear-pillar.png": "56edb1f85cbd63ec2947f4cc40633db4d68aaa6e1e8aece50df922774cffdc9b",
    "assets/screens/sunyshore-wide.png": "05f3b48a2320a85fba9c8f98d8e9e8cfd68f041208a56948862ba7520f0ffb09",
}
# Older drafts of the same README screenshots, still on the docs/readme-screenshots branch: passed in --history only, by git blob id.
OLD_BLOBS = {
    "5f17f490b6de757dd6f1db28076511751c2bdedc",
    "61ae9140d481b6f4cd31ed997d74bd65e1acad27",
    "0925edfeeabf7229bf65fc4b0a36074bb3a5a125",
    "651faa59d7c4959090615916cfead0a6cfe4d5df",
    "76a151c2b350598034bee4ad01fc966605487fac",
    "00b8a7c28934fcdb2a51c73eda8f7b4043aecf6c",
    "37538500852d5bb554b12a9583daca0481d60d93",
    "a8d65c15da76f84236cdc47cd320aae35b7f3db2",
}
MAX = 1_000_000
MAGIC = [b"NARC", b"SDAT", b"RLCN", b"RGCN", b"RECN", b"RCSN", b"BMD0", b"BTX0", b"3DSX", b"NCSD", b"NCCH"]
SECRET = re.compile(rb"gh[pousr]_[A-Za-z0-9]{30,}|github_pat_[A-Za-z0-9_]{40,}|AKIA[0-9A-Z]{16}|-----BEGIN [A-Z ]*PRIVATE KEY|"
                    rb"xox[baprs]-[A-Za-z0-9-]{10,}|sk-[A-Za-z0-9]{32,}")

def git(*a):
    return subprocess.run(["git", *a], capture_output=True, check=True).stdout

def problems(path, data):
    out = []
    if path in ALLOW or (path in ALLOW_SHA and hashlib.sha256(data).hexdigest() == ALLOW_SHA[path]):
        return out
    if BAD_EXT.search(path):
        out.append("blocked file type")
    if len(data) > MAX:
        out.append("bigger than 1 MB (%d bytes)" % len(data))
    if data[:4] in MAGIC:
        out.append("looks like DS/3DS game data (%r header)" % data[:4])
    if len(data) > 0x160 and re.match(rb"[A-Z0-9]{4}$", data[12:16]) and data[0x15C:0x15E] == b"\x56\xcf":
        out.append("looks like a DS ROM")
    if SECRET.search(data):
        out.append("contains something that looks like a token or private key")
    return out

def main():
    history = "--history" in sys.argv
    staged = not history and git("diff", "--cached", "--name-only")
    bad = []
    if history:
        seen = set()
        for line in git("rev-list", "--all", "--objects").decode().splitlines():
            sha, _, path = line.partition(" ")
            if not path or sha in seen or sha in OLD_BLOBS or git("cat-file", "-t", sha).strip() != b"blob":
                continue
            seen.add(sha)
            for p in problems(path, git("cat-file", "blob", sha)):
                bad.append("%s (blob %s): %s" % (path, sha[:10], p))
    else:
        files = (git("diff", "--cached", "--name-only", "--diff-filter=AM") if staged else git("ls-files")).decode().splitlines()
        for f in files:
            data = git("show", (":" if staged else "HEAD:") + f)   # the committed bytes (a symlink is checked as its link text)
            for p in problems(f, data):
                bad.append("%s: %s" % (f, p))
    if bad:
        print("NOT CLEAN - remove these before committing (never commit ROMs, game data, builds, saves or secrets):")
        print("\n".join("  " + b for b in bad))
        return 1
    print("clean")
    return 0

if __name__ == "__main__":
    sys.exit(main())
