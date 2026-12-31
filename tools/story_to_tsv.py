#!/usr/bin/env python3
"""Turn data/story/story.xml into data/story/dialog.tsv, the file the game reads.

The XML is the client's text, with the speaker and the voice file of every line.
The game reads the tab-separated version because it needs no XML parser and the
two can never drift: run this after every change to story.xml.
"""
import os
import sys
import xml.etree.ElementTree as ET

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(HERE, "data", "story", "story.xml")
DST = os.path.join(HERE, "data", "story", "dialog.tsv")


def main():
    root = ET.parse(SRC).getroot()
    out = ["# Taha Kart story: scene, speaker, voice file, text - one line per spoken line.",
           "# Generated from story.xml by tools/story_to_tsv.py; edit story.xml, not this file."]
    for scene in root.findall("scene"):
        for line in scene.findall("line"):
            speaker = line.get("speaker")
            audio = line.get("audio")
            text = (line.text or "").strip()
            if not (speaker and audio and text):
                sys.exit("incomplete line in scene %s" % scene.get("id"))
            out.append("\t".join([scene.get("id"), speaker, audio, text]))
    with open(DST, "w", encoding="utf-8") as f:
        f.write("\n".join(out) + "\n")
    print("wrote %s (%d lines)" % (DST, len(out) - 2))


if __name__ == "__main__":
    main()
