"""Builds the two kart skins from the SuperTuxKart textures.

Run from this directory with the source textures available:
  ../../kariprep/sara_the_racer/*.png and ../../kariprep/sara_tex/*.png
The outputs are committed, so the build itself does not need this script.
"""
from PIL import Image
import colorsys

SRC_PEPPER = "/workspace/taha/kariprep/sara_the_racer/"
SRC_SARA = "/workspace/taha/kariprep/sara_tex/"
OUT_KARTS = "karts/"
OUT_TEX = "textures/"


def map_pixels(im, fn):
    im = im.convert("RGBA")
    out = []
    for r, g, b, a in im.getdata():
        out.append(fn(r, g, b, a))
    new = Image.new("RGBA", im.size)
    new.putdata(out)
    return new


def hue_in(hd, lo, hi):
    return (lo <= hd <= hi) if lo <= hi else (hd >= lo or hd <= hi)


def repaint(lo, hi, target_hue, sat=None, val=1.0, sat_min=0.12):
    def fn(r, g, b, a):
        h, s, v = colorsys.rgb_to_hsv(r / 255.0, g / 255.0, b / 255.0)
        if a > 0 and s >= sat_min and hue_in(h * 360.0, lo, hi):
            nr, ng, nb = colorsys.hsv_to_rgb(target_hue / 360.0, s if sat is None else sat,
                                             min(1.0, v * val))
            return (int(nr * 255), int(ng * 255), int(nb * 255), a)
        return (r, g, b, a)
    return fn


def shade(factor):
    def fn(r, g, b, a):
        return (int(r * factor), int(g * factor), int(b * factor), a)
    return fn


def hat_red_white(r, g, b, a):
    """The cap was tan: the lit parts become white, the rest red."""
    h, s, v = colorsys.rgb_to_hsv(r / 255.0, g / 255.0, b / 255.0)
    if a > 0 and s >= 0.12 and hue_in(h * 360.0, 10, 55):
        if v > 0.72:
            nr, ng, nb = colorsys.hsv_to_rgb(0.0, 0.05, min(1.0, v * 1.1))
        else:
            nr, ng, nb = colorsys.hsv_to_rgb(0.0, 0.8, min(1.0, v * 1.1))
        return (int(nr * 255), int(ng * 255), int(nb * 255), a)
    return (r, g, b, a)


def save(im, path):
    im.save(path)
    print("wrote", path)


# ---- طه, from the Pepper kart: black hair, red/white cap, cream clothes, navy trousers
save(map_pixels(Image.open(SRC_PEPPER + "Pepper_hair_col.png"), shade(0.40)), OUT_KARTS + "Pepper_hair_col.png")
save(map_pixels(Image.open(SRC_PEPPER + "Pepper_hat_diff.png"), hat_red_white), OUT_KARTS + "Pepper_hat_diff.png")
save(map_pixels(Image.open(SRC_PEPPER + "Pepper_clothes_diff.png"),
                repaint(340, 20, 40, sat=0.06, val=1.35)), OUT_KARTS + "Pepper_clothes_diff.png")
save(map_pixels(Image.open(SRC_PEPPER + "Pepper_Skirt_dif.png"),
                repaint(15, 55, 40, sat=0.05, val=1.45)), OUT_KARTS + "Pepper_Skirt_dif.png")
save(map_pixels(Image.open(SRC_PEPPER + "Pepper_lower_cloth_diff.png"),
                repaint(340, 25, 220, sat=0.35, val=0.55)), OUT_KARTS + "Pepper_lower_cloth_diff.png")
save(map_pixels(Image.open(SRC_PEPPER + "icon-pepper.png"), hat_red_white), OUT_KARTS + "icon-pepper.png")

# ---- عبدالرحمن, from the Sara kart: grey hair, dark clothes
save(map_pixels(Image.open(SRC_SARA + "Sara_Hair_Dif.png"),
                repaint(0, 360, 40, sat=0.08, val=0.85)), OUT_TEX + "Sara_Hair_Dif.png")
save(map_pixels(Image.open(SRC_SARA + "Sara_Cloth_Dif.png"),
                repaint(120, 200, 215, sat=0.25, val=0.42)), OUT_TEX + "Sara_Cloth_Dif.png")
save(map_pixels(Image.open(SRC_SARA + "Sara_Lower_dif.png"),
                repaint(60, 200, 215, sat=0.20, val=0.35)), OUT_TEX + "Sara_Lower_dif.png")
save(map_pixels(Image.open(SRC_SARA + "Sara_Scarf_Dif.png"),
                repaint(150, 210, 355, sat=0.55, val=0.55)), OUT_TEX + "Sara_Scarf_Dif.png")
save(map_pixels(Image.open(SRC_SARA + "Sara_Accesories_base.png"),
                repaint(60, 220, 215, sat=0.25, val=0.55)), OUT_TEX + "Sara_Accesories_base.png")

# ---- icon for عبدالرحمن: the Sara portrait with grey hair
src_icon = Image.open("/workspace/taha/karts/sara_the_wizard.png").convert("RGBA")
grey = map_pixels(src_icon, repaint(25, 60, 40, sat=0.10, val=1.05))
save(grey, OUT_TEX + "icon-sara.png")
