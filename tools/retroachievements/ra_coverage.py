"""RetroAchievements coverage: which PS1 addresses the Soul Reaver set reads,
and where each lives in the port.

  python ra_coverage.py <disc image> [--patch patch.json]

1. Hashes the disc as rcheevos does for the PlayStation (the boot
   executable's name from SYSTEM.CNF, then the executable) and asks RA for
   the game ID (public, no login).
2. Downloads the set's logic (achievements, leaderboards, rich presence).
   That needs an RA login, read from the environment only:
       RA_USER and RA_TOKEN, or RA_USER and RA_PASSWORD (logs in, prints
       nothing of it); the downloaded set is saved as ra_patch.json beside
       this script (ignored by git), and --patch reads it back offline.
3. Lists every address the logic reads, each mapped to a retail global (the
   decomp's symbol_addrs.txt: name + offset), the game heap (the port keeps
   it at PSX addresses) or the scratchpad, and says which need work.

RA's PlayStation memory: $000000-$1FFFFF main RAM (0x80000000 + address),
$200000-$2003FF the scratchpad (0x1F800000).
"""
import argparse, hashlib, json, os, re, struct, sys, urllib.parse, urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "editor", "leveldump"))
import disc  # noqa: E402

SERVER = "https://retroachievements.org/dorequest.php"
USER_AGENT = "Rewraithed/0.99.19 (Windows) ra_coverage/1"
SYMBOLS = os.path.join(ROOT, "soul-re", "config", "retail", "symbol_addrs.txt")
PATCH_CACHE = os.path.join(HERE, "ra_patch.json")
HEAP = (0x80100000, 0x80200000)     # the retail heap's end; see the report


def request(params, post=None):
    url = SERVER + "?" + urllib.parse.urlencode(params) if post is None else SERVER
    data = None if post is None else urllib.parse.urlencode(post).encode()
    req = urllib.request.Request(url, data=data, headers={"User-Agent": USER_AGENT})
    with urllib.request.urlopen(req, timeout=30) as r:
        return json.loads(r.read().decode("utf-8"))


# --- the PlayStation hash ----------------------------------------------------

def psx_hashes(image):
    """The candidate hashes: rcheevos appends the executable's name as given
    after cdrom:\\ (with or without its ;1) before the executable."""
    cd = disc.CdImage(image)
    lba, size = cd.find("SYSTEM.CNF")
    cnf = cd.read(lba, 0, size).decode("ascii", "replace")
    m = re.search(r"BOOT\s*=\s*cdrom:\\*([^\s]+)", cnf, re.I)
    if m is None:
        raise SystemExit("SYSTEM.CNF has no BOOT line")
    boot = m.group(1)
    name = boot.split(";")[0]
    lba, size = cd.find(name)
    head = cd.read(lba, 0, 2048)
    if head[:8] == b"PS-X EXE":
        size = struct.unpack_from("<I", head, 28)[0] + 2048
    exe = cd.read(lba, 0, size)
    out = []
    for label in (name, boot):
        h = hashlib.md5()
        h.update(label.encode("ascii"))
        h.update(exe)
        out.append((label, h.hexdigest()))
    return out


# --- the set's addresses -----------------------------------------------------

SIZES = {"M": 1, "N": 1, "O": 1, "P": 1, "Q": 1, "R": 1, "S": 1, "T": 1, "L": 1, "U": 1, "K": 1,
         "H": 1, "W": 3, "X": 4, "I": 2, "J": 3, "G": 4, " ": 2, "": 2}
OPERAND = re.compile(r"(?:([dpbv~]?)0x([MNOPQRSTLUHWXIJGK ]?)([0-9a-fA-F]+))|(?:([dpbv~]?)f([FBHIM])([0-9a-fA-F]+))", re.I)


def operands(memaddr):
    """(address, bytes, relative): each memory operand, conditions in order;
    an operand after an AddAddress (I:) condition is relative to its pointer."""
    for group in re.split(r"(?<!0x)S", memaddr):
        relative = False
        for cond in group.split("_"):
            flag = ""
            m = re.match(r"([A-Za-z]):", cond)
            if m:
                flag = m.group(1).upper()
                cond = cond[2:]
            for om in OPERAND.finditer(cond):
                if om.group(3) is not None:
                    size = SIZES.get(om.group(2).upper(), 2)
                    addr = int(om.group(3), 16)
                else:
                    size = 4
                    addr = int(om.group(6), 16)
                yield addr, size, relative
            relative = flag == "I"


def memaddrs(patch):
    data = patch.get("PatchData", patch)
    for a in data.get("Achievements", []):
        yield "achievement %s: %s" % (a.get("ID"), a.get("Title")), a.get("MemAddr", "")
    for lb in data.get("Leaderboards", []):
        for part in re.split(r"::", lb.get("Mem", "")):
            yield "leaderboard %s: %s" % (lb.get("ID"), lb.get("Title")), part[4:] if part[3:4] == ":" else part
    rp = data.get("RichPresencePatch") or ""
    for line in rp.splitlines():
        for m in re.finditer(r"@\w+\(([^)]*)\)", line):
            yield "rich presence", m.group(1)
        if line.startswith("?") and line.count("?") >= 2:
            yield "rich presence", line.split("?")[1]


def load_symbols():
    syms = []
    for line in open(SYMBOLS, encoding="utf-8"):
        m = re.match(r"\s*(\w+)\s*=\s*0x([0-9A-Fa-f]+);(.*)", line)
        if not m:
            continue
        size = re.search(r"size:0x([0-9A-Fa-f]+)|size:(\d+)", m.group(3))
        n = int(size.group(1), 16) if size and size.group(1) else int(size.group(2)) if size else 0
        if n == 0:
            t = re.search(r"type:([us])(8|16|32)\b", m.group(3))
            n = int(t.group(2)) // 8 if t else 0
        kind = "func" if "type:func" in m.group(3) else "data"
        syms.append((int(m.group(2), 16), n, m.group(1), kind))
    syms.sort()
    return syms


def place(addr, syms):
    psx = 0x80000000 + addr if addr < 0x200000 else None
    if 0x200000 <= addr < 0x200400:
        return "scratchpad +0x%X" % (addr - 0x200000), "scratchpad"
    if psx is None:
        return "outside RAM", "none"
    best = None
    for a, n, name, kind in syms:
        if a > psx:
            break
        if kind == "data":
            best = (a, n, name)
    if best and psx < best[0] + max(best[1], 1):
        return "%s+0x%X" % (best[2], psx - best[0]), "global"
    if HEAP[0] <= psx < HEAP[1] or psx >= 0x800E0000:
        return "heap 0x%08X" % psx, "heap"
    if best:
        return "near %s+0x%X (size %d)" % (best[2], psx - best[0], best[1]), "unknown"
    return "0x%08X" % psx, "unknown"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("image")
    ap.add_argument("--patch", help="a saved set (skips the download)")
    args = ap.parse_args()

    game = 0
    for label, h in psx_hashes(args.image):
        try:
            gid = request({"r": "gameid", "m": h}).get("GameID", 0)
        except Exception as e:  # noqa: BLE001
            raise SystemExit("RA's game ID lookup failed: %s" % e)
        print("hash %s (%s): game %s" % (h, label, gid or "none"))
        game = game or gid
    if not game:
        raise SystemExit("RA knows neither hash: the disc isn't linked to a set")

    if args.patch:
        patch = json.load(open(args.patch, encoding="utf-8"))
    else:
        user = os.environ.get("RA_USER")
        token = os.environ.get("RA_TOKEN")
        if user and not token and os.environ.get("RA_PASSWORD"):
            r = request(None, post={"r": "login2", "u": user, "p": os.environ["RA_PASSWORD"]})
            if not r.get("Success"):
                raise SystemExit("RA login failed: %s" % r.get("Error"))
            token = r["Token"]
            print("logged in; set RA_TOKEN instead of RA_PASSWORD next time (the token is in RA's response, not printed)")
        if not (user and token):
            raise SystemExit("set RA_USER and RA_TOKEN (or RA_PASSWORD) to download the set, or pass --patch")
        patch = request(None, post={"r": "patch", "u": user, "t": token, "g": game})
        if not patch.get("Success", True):
            raise SystemExit("RA refused the set: %s" % patch.get("Error"))
        json.dump(patch, open(PATCH_CACHE, "w", encoding="utf-8"), indent=1)
        print("saved the set to", PATCH_CACHE)

    data = patch.get("PatchData", patch)
    print("set: %s, %d achievements, %d leaderboards, rich presence %s" % (
        data.get("Title"), len(data.get("Achievements", [])), len(data.get("Leaderboards", [])),
        "yes" if data.get("RichPresencePatch") else "no"))

    syms = load_symbols()
    seen = {}
    pointers = {}
    for who, mem in memaddrs(patch):
        for addr, size, relative in operands(mem):
            if relative:
                pointers.setdefault(addr, set()).add(who)
                continue
            seen.setdefault((addr, size), set()).add(who)

    kinds = {}
    for (addr, size), who in sorted(seen.items()):
        where, kind = place(addr, syms)
        kinds.setdefault(kind, []).append((addr, size, where, who))

    for kind in ("global", "heap", "scratchpad", "unknown", "none"):
        rows = kinds.get(kind, [])
        print("\n== %s: %d addresses" % (kind, len(rows)))
        for addr, size, where, who in rows:
            print("  $%06X %db  %-40s used by %d (%s)" % (addr, size, where, len(who), sorted(who)[0]))
    print("\n== offsets read through pointers (AddAddress): %d" % len(pointers))
    for off, who in sorted(pointers.items()):
        print("  +0x%X used by %d (%s)" % (off, len(who), sorted(who)[0]))


if __name__ == "__main__":
    main()
