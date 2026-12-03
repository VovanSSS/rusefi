import re
import sys

txt = open('/tmp/m749_decompiled.txt').read()

def extract(addr):
    """addr: int flash address. Returns decompiled body text or None."""
    # build header pattern case-insensitively
    name = "FUN_%08x" % addr
    # search header line
    for m in re.finditer(r'// FUN @ 0x([0-9A-Fa-f]+)  size (\d+)  name (FUN_[0-9a-f]+).*?\n(={10,})\n(.*?)(?=\n// FUN @ 0x|\Z)', txt, re.S):
        if m.group(1).lower() == "%08x" % addr:
            return m.group(5).strip()
    # fallback: line-based
    lines = txt.split('\n')
    for i, l in enumerate(lines):
        if l.lower().startswith('// fun @ 0x%08x' % addr):
            out = []
            j = i + 1
            while j < len(lines) and not lines[j].startswith('=' * 20):
                out.append(lines[j])
                j += 1
            return '\n'.join(out).strip()
    return None

def find_name(addr):
    for m in re.finditer(r'// FUN @ 0x([0-9A-Fa-f]+)  size (\d+)  name (FUN_[0-9a-f]+) callers=([0-9a-fx,]*)\n', txt):
        if m.group(1).lower() == "%08x" % addr:
            return {"addr": addr, "size": int(m.group(2)), "name": m.group(3), "callers": m.group(4)}
    return None

if __name__ == "__main__":
    for a in sys.argv[1:]:
        addr = int(a, 16)
        info = find_name(addr)
        print("=" * 100)
        if info:
            print("### %s  (0x%08X) size %d  callers=%s" % (info["name"], addr, info["size"], info["callers"]))
        else:
            print("### 0x%08X" % addr)
        body = extract(addr)
        print(body if body else "(no decompilation)")
        print()
