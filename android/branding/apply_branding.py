#!/usr/bin/env python3
"""Puts the project's own branding over the generated android assets.

Usage: python3 apply_branding.py <assets dir>     (the build runs it from android/)

One racer ships: طه, the game's own Tux kart, unchanged. عبدالرحمن, his father, is
not a kart at all - he only speaks in the story, so his face is a picture in
data/gui/icons and never appears on the track or in the kart list.
Renaming them is a change to the kart.xml name attribute only: the directory name is
the kart's identity in configs and saves, so it stays as it is, and a real 3D model
can replace the files in that same directory later without touching any code.
"""
import os
import re
import shutil
import subprocess
import sys

assets = sys.argv[1] if len(sys.argv) > 1 else "assets"
here = os.path.dirname(os.path.abspath(__file__))

KARTS = [
    # directory, source of the textures (None keeps the game's own), name in the game
    ("tux", None, "طه"),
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

# A card for every character in the field. The card is a picture of that character
# drawn in the same frame as the boy's own, made from the game's own icon, and it
# replaces the file kart.xml names as the race icon - so the kart picker and the
# race list both show it. One file per character, named after its kart directory.
# Nothing here is recoloured: a card is a picture, not a texture of the kart.
cards_dir = os.path.join(here, "cards")
if os.path.isdir(cards_dir):
    for card_name in sorted(os.listdir(cards_dir)):
        if not card_name.lower().endswith(".png"):
            continue
        directory = card_name[:-4]
        kart_dir = os.path.join(assets, "data", "karts", directory)
        if not os.path.isdir(kart_dir):
            print("no kart directory for card, skipped:", directory)
            continue
        kart_xml = os.path.join(kart_dir, "kart.xml")
        text = open(kart_xml, encoding="utf-8").read()
        icon = (re.search(r'icon-file\s+value\s*=\s*"([^"]+)"', text) or
                re.search(r'icon-file\s*=\s*"([^"]+)"', text))
        if not icon:
            print("no icon file named for", directory, "- card skipped")
            continue
        icon_path = os.path.join(kart_dir, icon.group(1))
        if not os.path.exists(icon_path):
            print("icon file missing for", directory, icon.group(1))
            continue
        shutil.copy2(os.path.join(cards_dir, card_name), icon_path)
        print("card on the race icon:", directory, "->", icon.group(1))

shutil.copy2(os.path.join(here, "am_logo.png"),
             os.path.join(assets, "data", "gui", "icons", "am_logo.png"))
print("studio logo copied")

# These are new files, not replacements: the android asset extractor only unpacks
# what assets/files.txt lists, and generate_assets.sh wrote that list before they
# existed. Without the entry the device never gets the file.
files_txt = os.path.join(assets, "files.txt")
entries = ["data/gui/icons/am_logo.png", "data/gui/icons/crown.png"]

# The father's face in the story. He is not a kart, so nothing else brings it in.
baba = os.path.join(here, "baba_card.png")
if os.path.exists(baba):
    shutil.copy2(baba, os.path.join(assets, "data", "gui", "icons", "baba.png"))
    entries.append("data/gui/icons/baba.png")
    print("father's card copied")

# The boy's card in the story, as his father's.
taha = os.path.join(here, "taha_card.png")
if os.path.exists(taha):
    shutil.copy2(taha, os.path.join(assets, "data", "gui", "icons", "taha.png"))
    entries.append("data/gui/icons/taha.png")
    print("boy's card copied")

# Malik, Taha's friend, speaks in the story as well: same treatment, his own face.
malek = os.path.join(here, "malek_card.png")
if os.path.exists(malek):
    shutil.copy2(malek, os.path.join(assets, "data", "gui", "icons", "malek.png"))
    entries.append("data/gui/icons/malek.png")
    print("friend's card copied")

# Malik, Taha's friend, races in every cup beside him: a kart of his own, built
# from the same model, with his own name and (once his picture arrives) his own
# face on the icon. The directory name is his identity in the race, so the code
# can find him by it.
tux_dir = os.path.join(assets, "data", "karts", "tux")
malek_dir = os.path.join(assets, "data", "karts", "malek")
if os.path.isdir(tux_dir):
    if os.path.isdir(malek_dir):
        shutil.rmtree(malek_dir)
    shutil.copytree(tux_dir, malek_dir)
    malek_xml = os.path.join(malek_dir, "kart.xml")
    text = open(malek_xml, encoding="utf-8").read()
    renamed = re.sub(r'(<kart\s+name\s*=\s*")[^"]*(")',
                     lambda m: m.group(1) + "مالك" + m.group(2), text, count=1)
    if renamed == text:
        raise SystemExit("could not rename the friend's kart in " + malek_xml)
    open(malek_xml, "w", encoding="utf-8").write(renamed)
    # The same penguin in another colour, so the two of them are told apart on the
    # track: the kart's own pictures are turned towards green. The icon is left out:
    # it is his card, and a card is not recoloured.
    if shutil.which("convert"):
        for root, _dirs, names in os.walk(malek_dir):
            for f in sorted(names):
                if f.lower().endswith(".png") and "icon" not in f.lower():
                    subprocess.call(["convert", os.path.join(root, f),
                                     "-modulate", "100,100,167",
                                     os.path.join(root, f)])
        print("friend's kart recoloured")
    # His card on the icon the race list shows: the kart keeps the model it was
    # built from, the icon file it names is replaced.
    if os.path.exists(malek):
        # STK writes <icon-file value="tux-icon.png"/>; the attribute form is
        # accepted too, in case a kart is written the other way.
        icon = (re.search(r'icon-file\s+value\s*=\s*"([^"]+)"', renamed) or
                re.search(r'icon-file\s*=\s*"([^"]+)"', renamed))
        if icon:
            icon_path = os.path.join(malek_dir, icon.group(1))
            if os.path.exists(icon_path):
                shutil.copy2(malek, icon_path)
                print("friend's face on his race icon:", icon.group(1))
            else:
                print("no icon file named in the kart:", icon.group(1))
        else:
            print("the kart names no icon file")
    print("friend's kart added: malek")
    # Every directory has to be in files.txt as well, not only the files: the
    # android extractor creates the folders it is told about and nothing deeper,
    # so a kart folder missing from the list stops the game at startup with
    # "Couldn't create a file: .../data/karts/malek/engine.png".
    # A directory line in files.txt ends with a slash: that is how the extractor
    # tells a directory to create from a file to unpack (generate_assets.sh adds
    # the same slash to every directory it lists).
    entries.append(os.path.relpath(malek_dir, assets) + "/")
    for root, dirs, names in os.walk(malek_dir):
        for d in sorted(dirs):
            entries.append(os.path.relpath(os.path.join(root, d), assets) + "/")
        for f in sorted(names):
            path = os.path.join(root, f)
            entries.append(os.path.relpath(path, assets))
else:
    print("no tux kart to build the friend's kart from")

# The boy's card on his own kart's icon.
if os.path.exists(taha) and os.path.isdir(tux_dir):
    tux_kart_xml = os.path.join(tux_dir, "kart.xml")
    if os.path.exists(tux_kart_xml):
        text = open(tux_kart_xml, encoding="utf-8").read()
        icon = (re.search(r'icon-file\s+value\s*=\s*"([^"]+)"', text) or
                re.search(r'icon-file\s*=\s*"([^"]+)"', text))
        if icon:
            icon_path = os.path.join(tux_dir, icon.group(1))
            shutil.copy2(taha, icon_path)
            print("boy's card on his kart icon:", icon.group(1))

# A kart of our own, made in Blender and exported with the official STK add-on.
# It is the proof that the pipeline works end to end: a human driver in the kart,
# built here, loaded by the game. The folder comes out of the exporter as it is.
own_kart = os.path.join(here, "driver", "driver_test")
if os.path.isdir(own_kart):
    dest = os.path.join(assets, "data", "karts", "driver_test")
    if os.path.isdir(dest):
        shutil.rmtree(dest)
    shutil.copytree(own_kart, dest)
    entries.append("data/karts/driver_test/")
    for f in sorted(os.listdir(own_kart)):
        entries.append("data/karts/driver_test/" + f)
    # the kart's body, wheels and exhaust are Tux's own meshes, so they name
    # Tux's textures: bring them along instead of hoping the game finds them
    tux_assets = os.path.join(assets, "data", "karts", "tux")
    for f in ("engine.png", "tuxkart.png", "wheel.png"):
        src_png = os.path.join(tux_assets, f)
        if os.path.exists(src_png):
            shutil.copy2(src_png, os.path.join(dest, f))
            if "data/karts/driver_test/" + f not in entries:
                entries.append("data/karts/driver_test/" + f)
    print("own kart added: driver_test")

lines = open(files_txt, encoding="utf-8").read().splitlines()
added = False
for entry in entries:
    if entry not in lines:
        lines.append(entry)
        added = True
        print("registered in files.txt:", entry)
if added:
    lines.sort()
    open(files_txt, "w", encoding="utf-8").write("\n".join(lines) + "\n")

for target in ("logo.png", "logo_slim.png"):
    shutil.copy2(os.path.join(here, "logo.png"),
                 os.path.join(assets, "data", "gui", "icons", target))
print("logo replaced")
