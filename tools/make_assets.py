"""Draws every image in assets/, so the project uses no pictures from elsewhere.

Needs Pillow. Run it from the project folder: python tools/make_assets.py
"""
import random
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageFont

OUT = Path(__file__).resolve().parent.parent / "assets"
random.seed(7)


def shade(color, amount):
    return tuple(max(0, min(255, c + amount)) for c in color)


def noise(image, amount):
    pixels = image.load()
    for y in range(image.height):
        for x in range(image.width):
            pixels[x, y] = shade(pixels[x, y], random.randint(-amount, amount))
    return image


def wall():
    image = Image.new("RGB", (512, 512), (62, 58, 54))
    draw = ImageDraw.Draw(image)
    for row in range(8):
        for col in range(-1, 4):
            x, y = col * 128 + (64 if row % 2 else 0), row * 64
            # Bricks cut by the edge need the same shade on both sides.
            tone = random.Random(row * 10 + col % 4).randint(-18, 18)
            draw.rounded_rectangle((x + 3, y + 3, x + 124, y + 60), 6, shade((150, 128, 108), tone))
            draw.line((x + 8, y + 5, x + 119, y + 5), shade((180, 156, 134), tone), 2)
    return noise(image, 9)


def floor():
    image = Image.new("RGB", (256, 256), (225, 222, 214))
    draw = ImageDraw.Draw(image)
    draw.rectangle((0, 0, 127, 127), (38, 42, 50))
    draw.rectangle((128, 128, 255, 255), (38, 42, 50))
    return noise(image, 4)


def table():
    image = Image.new("RGB", (512, 256), (112, 74, 44))
    draw = ImageDraw.Draw(image)
    for _ in range(260):
        y, x = random.randint(0, 255), random.randint(-100, 500)
        draw.line((x, y, x + random.randint(80, 300), y), shade((112, 74, 44), random.randint(-22, 18)), 1)
    for y in range(0, 256, 64):
        draw.line((0, y, 511, y), (58, 36, 20), 3)
    return image.filter(ImageFilter.GaussianBlur(0.6))


def digit(value):
    lit = ["abcdef", "bc", "abged", "abgcd", "fgbc", "afgcd", "afgedc", "abc", "abcdefg", "abcdfg"][value]
    shapes = {
        "a": (34, 18, 94, 32), "g": (34, 93, 94, 107), "d": (34, 168, 94, 182),
        "f": (18, 34, 32, 91), "b": (96, 34, 110, 91), "e": (18, 109, 32, 166), "c": (96, 109, 110, 166),
    }
    image = Image.new("RGB", (128, 200), (14, 12, 12))
    draw = ImageDraw.Draw(image)
    for name, box in shapes.items():
        draw.rounded_rectangle(box, 6, (255, 112, 32) if name in lit else (40, 24, 18))
    return image


def screen(title, lines, balloons):
    width, height = 1024, 768
    image = Image.new("RGB", (width, height))
    draw = ImageDraw.Draw(image)
    for y in range(height):
        t = y / height
        draw.line((0, y, width, y), (int(24 + 40 * t), int(30 + 60 * t), int(62 + 90 * t)))
    for x, y, r, color in balloons:
        draw.line((x, y + r * 1.5, x + 6, y + r * 3), (200, 205, 220), 2)
        draw.polygon([(x - r * 0.8, y + r * 0.6), (x + r * 0.8, y + r * 0.6), (x, y + r * 1.5)], color)
        draw.ellipse((x - r, y - r, x + r, y + r), color)
        draw.ellipse((x - r * 0.55, y - r * 0.6, x - r * 0.2, y - r * 0.2), shade(color, 70))
    draw.text((width / 2, 210), title, "white", ImageFont.load_default(96), anchor="mm")
    for y, size, text in lines:
        draw.text((width / 2, y), text, (225, 230, 245), ImageFont.load_default(size), anchor="mm")
    return image


def main():
    OUT.mkdir(exist_ok=True)
    red, yellow, green = (226, 54, 54), (240, 180, 50), (70, 180, 120)
    images = {
        "white": Image.new("RGB", (4, 4), "white"),
        "wall": wall(), "floor": floor(), "table": table(),
        "start": screen("Balloon Shooting",
                        [(340, 44, "Pop as many balloons as you can in 10 seconds"),
                         (470, 36, "Aim with the mouse, click to shoot"),
                         (580, 52, "Click to start")],
                        [(120, 560, 50, red), (905, 520, 58, yellow), (820, 80, 32, green), (190, 90, 34, yellow)]),
        "game_over": screen("Time's up!",
                            [(320, 44, "Your score"), (610, 44, "Click to play again")],
                            [(130, 520, 54, red), (900, 560, 48, green), (850, 100, 36, yellow)]),
    }
    images.update({f"digit-{i}": digit(i) for i in range(10)})
    for name, image in images.items():
        image.save(OUT / f"{name}.png", optimize=True)


if __name__ == "__main__":
    main()
