#!/usr/bin/env python3
"""Imagenes de los instaladores: nombre en vertical sobre el color de cada plugin. Necesita Pillow."""
import os
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
LOGO = os.path.join(HERE, "..", "fonts", "logo.ttf")
FALLBACK = "/usr/share/fonts/truetype/dejavu/DejaVuSerif-BoldItalic.ttf"
BEIGE = (243, 232, 208)
PLUGINS = [("vintagechorus", "HB Vintage Chorus", (232, 137, 74)),
           ("niceverb", "Niceverb", (226, 149, 145)),
           ("delay", "HB Delay", (134, 185, 138))]


def name_image(text, width, colour):
    font = ImageFont.truetype(LOGO if os.path.exists(LOGO) else FALLBACK, 120)
    box = font.getbbox(text)
    img = Image.new("RGBA", (box[2] - box[0] + 20, box[3] - box[1] + 20), colour + (0,))
    ImageDraw.Draw(img).text((10 - box[0], 10 - box[1]), text, font=font, fill=BEIGE)
    scale = min(width / img.width, 1.0)
    return img.resize((round(img.width * scale), round(img.height * scale)), Image.LANCZOS)


def card(path, w, h, text, colour):
    img = Image.new("RGBA", (w, h), colour + (255,))
    mark = name_image(text, h * 0.85, colour).rotate(90, expand=True)
    img.alpha_composite(mark, ((w - mark.width) // 2, (h - mark.height) // 2))
    img.convert("RGB").save(path)


os.makedirs(os.path.join(HERE, "art"), exist_ok=True)
for slug, name, colour in PLUGINS:
    card(os.path.join(HERE, "art", slug + ".bmp"), 410, 785, name, colour)   # Windows
    card(os.path.join(HERE, "art", slug + ".png"), 140, 300, name, colour)   # macOS
