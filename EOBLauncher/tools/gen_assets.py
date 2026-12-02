# Builds the Eye of the Beholder launcher's raw RGBA sprites from art/background.jpg and
# Windows fonts (made from the Ruff 'n' Snooker launcher's generator).
# Sizes are for a 1080-pixel-tall screen; the launcher scales them.
# Raw format: uint32 width, uint32 height (little endian), then RGBA bytes.
import os, struct
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "build", "assets")
FONTS = r"C:\Windows\Fonts"

ITEMS = ["EYE OF THE BEHOLDER", "EYE OF THE BEHOLDER II", "QUIT"]
HINT = "UP / DOWN  choose      ENTER / FIRE / A  play      ESC  quit"
# layout constants, mirrored in src/launcher.c
ITEM_STEP, PAD_TOP, PAD_BOT, HINT_H, PAD_X = 86, 26, 22, 40, 70

WHITE = (240, 230, 210)
GREY = (120, 112, 104)
GOLD_TOP, GOLD_BOT = (255, 226, 110), (200, 130, 30)     # the "Eye" logo colours
RED = (200, 40, 24)                                      # the "Beholder" logo colour


def save(img, name):
    with open(os.path.join(OUT, name + ".raw"), "wb") as f:
        f.write(struct.pack("<II", img.width, img.height))
        f.write(img.convert("RGBA").tobytes())


def text_sprite(text, font, fill, stroke, shadow=True):
    """Text with a thick black outline and a soft drop shadow. fill = colour or (top, bottom) gradient."""
    l, t, r, b = font.getbbox(text, stroke_width=stroke)
    pad = stroke + 12
    w, h = r - l + pad * 2, b - t + pad * 2
    org = (pad - l, pad - t)
    out = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    outline = Image.new("L", (w, h), 0)
    ImageDraw.Draw(outline).text(org, text, font=font, fill=255, stroke_width=stroke, stroke_fill=255)
    if shadow:
        sh = outline.filter(ImageFilter.GaussianBlur(6)).point(lambda v: v * 0.75)
        sh_img = Image.new("RGBA", (w, h), (0, 0, 0, 255))
        sh_img.putalpha(sh)
        out.alpha_composite(sh_img, (3, 5))
    black = Image.new("RGBA", (w, h), (0, 0, 0, 255))
    black.putalpha(outline)
    out.alpha_composite(black)
    mask = Image.new("L", (w, h), 0)
    ImageDraw.Draw(mask).text(org, text, font=font, fill=255)
    if isinstance(fill[0], tuple):
        top, bot = fill
        grad = Image.new("RGBA", (1, h))
        y0, y1 = org[1] + font.getbbox(text)[1], org[1] + font.getbbox(text)[3]
        for y in range(h):
            k = min(1, max(0, (y - y0) / max(1, y1 - y0)))
            grad.putpixel((0, y), tuple(int(top[i] + (bot[i] - top[i]) * k) for i in range(3)) + (255,))
        col = grad.resize((w, h))
    else:
        col = Image.new("RGBA", (w, h), fill + (255,))
    col.putalpha(mask)
    out.alpha_composite(col)
    return out


def main():
    os.makedirs(OUT, exist_ok=True)
    save(Image.open(os.path.join(ROOT, "art", "background.jpg")), "background")

    font = os.path.join(FONTS, "georgiab.ttf")
    if not os.path.exists(font):
        font = os.path.join(FONTS, "impact.ttf")
    big = ImageFont.truetype(font, 56)
    small = ImageFont.truetype(os.path.join(FONTS, "segoeuib.ttf"), 24)
    widest = 0
    for i, t in enumerate(ITEMS):
        n = text_sprite(t, big, WHITE, 5)
        s = text_sprite(t, big, (GOLD_TOP, GOLD_BOT), 5)
        d = text_sprite(t, big, GREY, 5)
        save(n, "item%d_n" % i); save(s, "item%d_s" % i); save(d, "item%d_d" % i)
        widest = max(widest, n.width)
    hint = text_sprite(HINT, small, (225, 215, 200), 3, shadow=False)
    save(hint, "hint")
    save(text_sprite("NOT FOUND - SET THE PATH IN launcher.ini", small, (255, 110, 90), 3, shadow=False), "missing")
    save(text_sprite("GAME FILES MISSING (SLAVE, KICKSTART OR DATA)", small, (255, 110, 90), 3, shadow=False), "nodata")
    save(text_sprite("NOT INCLUDED", small, (255, 110, 90), 3, shadow=False), "notinc")

    # dark panel behind the menu, red-gold border to match the logo
    pw = max(widest, hint.width) + PAD_X * 2
    ph = PAD_TOP + len(ITEMS) * ITEM_STEP + HINT_H + PAD_BOT
    panel = Image.new("RGBA", (pw, ph), (0, 0, 0, 0))
    d = ImageDraw.Draw(panel)
    d.rounded_rectangle((0, 0, pw - 1, ph - 1), radius=20, fill=(14, 8, 6, 205), outline=RED + (255,), width=4)
    d.rounded_rectangle((6, 6, pw - 7, ph - 7), radius=15, outline=(230, 180, 70, 120), width=2)
    save(panel, "panel")
    print("assets written to", OUT, "panel", pw, "x", ph)


if __name__ == "__main__":
    main()
