from PIL import Image, ImageDraw, ImageFont

FONT = "/usr/share/fonts/truetype/noto/NotoKufiArabic-Bold.ttf"
CREAM = (245, 232, 205, 255)
GOLD  = (212, 168, 83, 255)
EDGE  = (25, 22, 20, 235)
# «سباق طاطا ومالك» in logical order: the font stack shapes and orders Arabic itself.
NAME = "\u0633\u0628\u0627\u0642 \u0637\u0627\u0637\u0627 \u0648\u0645\u0627\u0644\u0643"

# A wide banner, not a square: the menu gives this image the width of the screen and
# scales it to fit, so a square mark stayed small in the middle. A banner fills the
# width and the name reads across the top the way the client asked for.
W, H = 2000, 400
img = Image.new("RGBA", (W, H), (0, 0, 0, 0))
d = ImageDraw.Draw(img)

size = 40
while True:
    font = ImageFont.truetype(FONT, size)
    box = d.textbbox((0, 0), NAME, font=font)
    if box[2] - box[0] > W * 0.92 or box[3] - box[1] > H * 0.66:
        break
    size += 4
font = ImageFont.truetype(FONT, size - 4)
box = d.textbbox((0, 0), NAME, font=font)
w, h = box[2] - box[0], box[3] - box[1]
x = (W - w) / 2 - box[0]
y = (H - h) / 2 - box[1]

# a dark edge under the letters, so the name holds up on the pale squares of the
# chequered background as well as the dark ones
for dx, dy in ((-4, 0), (4, 0), (0, -4), (0, 4), (-3, -3), (3, -3), (-3, 3), (3, 3)):
    d.text((x + dx, y + dy), NAME, font=font, fill=EDGE)
d.text((x, y), NAME, font=font, fill=CREAM)

# the gold starting line under the name, the same mark as the launcher icon
stripe_w = w * 0.92
x0 = (W - stripe_w) / 2
sy = H * 0.78
th = H * 0.055
d.rounded_rectangle([x0, sy, x0 + stripe_w, sy + th], radius=th / 2, fill=GOLD)
d.rounded_rectangle([x0 + stripe_w * 0.24, sy + th * 1.9, x0 + stripe_w * 0.50, sy + th * 2.8],
                    radius=th / 2, fill=(212, 168, 83, 140))

img.save("logo.png")
print("written", img.size, "font", size - 4, "text", w, "x", h)
