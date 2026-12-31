from PIL import Image, ImageDraw, ImageFont

FONT = "/usr/share/fonts/truetype/noto/NotoKufiArabic-Bold.ttf"
CREAM = (245, 232, 205, 255)
GOLD  = (212, 168, 83, 255)
ARABIC = "\u0647\u0637"   # طه, in visual order for a left-to-right renderer

S = 1024
img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
d = ImageDraw.Draw(img)

font = ImageFont.truetype(FONT, int(S * 0.52))
box = d.textbbox((0, 0), ARABIC, font=font)
w, h = box[2] - box[0], box[3] - box[1]
d.text(((S - w) / 2 - box[0], (S - h) / 2 - box[1] - S * 0.06), ARABIC, font=font, fill=CREAM)

# gold starting line under the name, same mark as the launcher icon
stripe_w = S * 0.56
x0 = (S - stripe_w) / 2
y = S * 0.70
th = S * 0.026
d.rounded_rectangle([x0, y, x0 + stripe_w, y + th], radius=th / 2, fill=GOLD)
d.rounded_rectangle([x0 + stripe_w * 0.2, y + th * 2.1, x0 + stripe_w * 0.52, y + th * 3.0],
                    radius=th / 2, fill=(212, 168, 83, 140))

img.resize((512, 512), Image.LANCZOS).save("logo.png")
print("written")
