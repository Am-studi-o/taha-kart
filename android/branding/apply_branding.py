#!/usr/bin/env python3
"""Puts the project's own branding over the generated android assets.

Usage: python3 apply_branding.py <assets dir>     (the build runs it from android/)

Two racers ship: طه (the game's own Tux kart, unchanged) and عبدالرحمن (the Sara
kart with the recoloured textures in textures/, made by make_kart_textures.py).
Renaming them is a change to the kart.xml name attribute only: the directory name is
the kart's identity in configs and saves, so it stays as it is, and a real 3D model
can replace the files in that same directory later without touching any code.
"""
import os
import re
import shutil
import sys

assets = sys.argv[1] if len(sys.argv) > 1 else "assets"
here = os.path.dirname(os.path.abspath(__file__))

KARTS = [
    # directory, source of the textures (None keeps the game's own), name in the game
    ("tux", None, "طه"),
    ("sara_the_wizard", os.path.join(here, "textures"), "عبدالرحمن"),
]

for directory, texture_dir, name in KARTS:
    kart_dir = os.path.join(assets, "data", "karts", directory)
    if not os.path.isdir(kart_dir):
        raise SystemExit("missing kart directory: " + kart_dir)
    if texture_dir is not None:
        for f in sorted(os.listdir(texture_dir)):
            if not f.endswith(".png"):
                continue
            src = os.path.join(texture_dir, f)
            dst = os.path.join(assets, "data", "textures", f)
            if f.startswith("icon-"):
                dst = os.path.join(kart_dir, f)
            shutil.copy2(src, dst)
            print("brand texture:", f, "->", os.path.relpath(dst, assets))
    kart_xml = os.path.join(kart_dir, "kart.xml")
    text = open(kart_xml, encoding="utf-8").read()
    renamed = re.sub(r'(<kart\s+name\s*=\s*")[^"]*(")',
                     lambda m: m.group(1) + name + m.group(2), text, count=1)
    if renamed == text:
        raise SystemExit("could not rename kart in " + kart_xml)
    open(kart_xml, "w", encoding="utf-8").write(renamed)
    print("named:", directory, "->", name)

shutil.copy2(os.path.join(here, "am_logo.png"),
             os.path.join(assets, "data", "gui", "icons", "am_logo.png"))
print("studio logo copied")

# This one is a new file, not a replacement: the android asset extractor only unpacks
# what assets/files.txt lists, and generate_assets.sh wrote that list before this file
# existed. Without the entry the credits screen would ask for a file the device never got.
files_txt = os.path.join(assets, "files.txt")
entry = "data/gui/icons/am_logo.png"
lines = open(files_txt, encoding="utf-8").read().splitlines()
if entry not in lines:
    lines.append(entry)
    lines.sort()
    open(files_txt, "w", encoding="utf-8").write("\n".join(lines) + "\n")
    print("registered in files.txt:", entry)

for target in ("logo.png", "logo_slim.png"):
    shutil.copy2(os.path.join(here, "logo.png"),
                 os.path.join(assets, "data", "gui", "icons", target))
print("logo replaced")
