#!/usr/bin/env python3
# Nrt5.Native.LinuxArm64/scripts/check-shim-signatures.py
"""Compare every entry point the shipped binding declares against a directory of
generated C# files. A missing name, or a declaration that differs by one
character, fails."""
import glob, os, re, sys

SHIPPED = 'Nrt5.Native/src/Nrt5Sdk/Generated/nrt.cs'
PATTERN = (r'\[global::System\.Runtime\.InteropServices\.DllImport\("nrt", '
           r'EntryPoint="([^"]+)"\)\]\s*public static extern ([^;]+);')

def declarations(path):
    source = open(path, encoding='utf-8', errors='replace').read()
    return {m.group(1): ' '.join(m.group(2).split())
            for m in re.finditer(PATTERN, source)}

def main(generated_dir):
    shipped = declarations(SHIPPED)
    fresh = {}
    for path in sorted(glob.glob(os.path.join(generated_dir, '*.cs'))):
        fresh.update(declarations(path))
    missing = sorted(set(shipped) - set(fresh))
    differing = sorted(n for n in shipped if n in fresh and shipped[n] != fresh[n])
    print('shipped: %d generated: %d missing: %d differing: %d'
          % (len(shipped), len(fresh), len(missing), len(differing)))
    for name in missing:
        print('  missing ' + name)
    for name in differing:
        print('  shipped   ' + name + ' -> ' + shipped[name])
        print('  generated ' + name + ' -> ' + fresh[name])
    return 1 if (missing or differing) else 0

if __name__ == '__main__':
    sys.exit(main(sys.argv[1]))
