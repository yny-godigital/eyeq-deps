#!/usr/bin/env python3
# Nrt5.Native.LinuxArm64/scripts/check-shim-symbols.py
"""Fail when a shared library does not export every entry point the managed
binding declares. Extra exports are reported and allowed."""
import re, subprocess, sys

BINDING = 'Nrt5.Native/src/Nrt5Sdk/Generated/nrt.cs'

def declared(path=BINDING):
    source = open(path, encoding='utf-8', errors='replace').read()
    return set(re.findall(r'EntryPoint="([^"]+)"', source))

def exported(so_path):
    output = subprocess.run(['nm', '-D', '--defined-only', so_path],
                            capture_output=True, text=True, check=True).stdout
    return {line.split()[-1] for line in output.splitlines() if line.strip()}

def main(so_path):
    wanted, present = declared(), exported(so_path)
    missing = sorted(wanted - present)
    print('declared: %d exported: %d missing: %d'
          % (len(wanted), len(present), len(missing)))
    for name in missing:
        print('  missing ' + name)
    for name in sorted(present - wanted):
        print('  extra ' + name)
    return 1 if missing else 0

if __name__ == '__main__':
    sys.exit(main(sys.argv[1]))
