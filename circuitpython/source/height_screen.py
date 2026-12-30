# Text on the SparkFun Micro OLED (64x48) for the height program

OLED = 0x3D

# 5x7 letters, five columns each, only the characters used
CHARS = " +-./0123456789ABCDEFGHIKLMNOPRSTUV"
FONT = (
    b"\x00\x00\x00\x00\x00\x08\x08\x3e\x08\x08\x08\x08\x08\x08\x08\x00\x60\x60\x00\x00\x40\x30\x08\x06\x01\x3e\x51\x49\x45\x3e"
    b"\x00\x42\x7f\x40\x00\x42\x61\x51\x49\x46\x21\x41\x45\x4b\x31\x18\x14\x12\x7f\x10\x27\x45\x45\x45\x39\x3c\x4a\x49\x49\x30"
    b"\x01\x71\x09\x05\x03\x36\x49\x49\x49\x36\x06\x49\x49\x29\x1e\x7e\x09\x09\x09\x7e\x7f\x49\x49\x49\x36\x3e\x41\x41\x41\x22"
    b"\x7f\x41\x41\x41\x3e\x7f\x49\x49\x49\x41\x7f\x09\x09\x09\x01\x3e\x41\x49\x49\x7a\x7f\x08\x08\x08\x7f\x00\x41\x7f\x41\x00"
    b"\x7f\x08\x14\x22\x41\x7f\x40\x40\x40\x40\x7f\x02\x0c\x02\x7f\x7f\x02\x04\x08\x7f\x3e\x41\x41\x41\x3e\x7f\x09\x09\x09\x06"
    b"\x7f\x09\x19\x29\x46\x46\x49\x49\x49\x31\x01\x01\x7f\x01\x01\x3f\x40\x40\x40\x3f\x1f\x20\x40\x20\x1f"
)

i2c = None
line = bytearray(65)
line[0] = 0x40       # tells the screen that pixels follow


def start(bus):
    global i2c
    i2c = bus
    for c in (b"\xae\xd5\x80\xa8\x2f\xd3\x00\x40\x8d\x14\x20\x02\xa6\xa4"
              b"\xa1\xc8\xda\x12\x81\x8f\xd9\xf1\xdb\x40\x2e\xaf"):
        i2c.writeto(OLED, bytes((0, c)))


def draw(row, text, size=1, unit=""):
    # Centers text on the screen. One row is 8 pixels; size 2 fills 2 rows.
    step = 5 * size + size
    left = max(0, (65 - len(text) * step - len(unit) * 6) // 2)
    for part in range(size):
        for x in range(1, 65):
            line[x] = 0
        x = left + 1
        for ch in text:
            at = CHARS.find(ch) * 5
            for col in range(5 * size):
                bits = FONT[at + col // size]
                out = 0
                for y in range(8):
                    if bits >> ((part * 8 + y) // size) & 1:
                        out |= 1 << y
                if x + col < 65:
                    line[x + col] = out
            x += step
        if part == size - 1:      # small unit letters sit at the bottom
            for ch in unit:
                at = CHARS.find(ch) * 5
                for col in range(5):
                    if x + col < 65:
                        line[x + col] = FONT[at + col]
                x += 6
        # the Micro OLED's first column is 32 in the display chip's memory
        i2c.writeto(OLED, bytes((0, 0xB0 | (row + part), 0x00, 0x12)))
        i2c.writeto(OLED, line)


def screen(top, middle, bottom):
    draw(0, top)
    draw(1, "")
    draw(2, middle)
    draw(3, "")
    draw(4, "")
    draw(5, bottom)


def number(value, decimals):
    # Text with 1 or 2 decimals. This board can't format decimals itself.
    scale = 10 ** decimals
    whole = round(abs(value) * scale)
    text = str(whole // scale) + "." + ("0" + str(whole % scale))[-decimals:]
    return "-" + text if value < 0 and whole else text


def show_height(title, meters, bottom):
    feet = meters * 3.28084
    feet = number(feet, 1) if abs(feet) < 99.9 else str(round(feet))
    draw(0, title)
    draw(1, "")
    if len(feet) < 5:
        draw(2, feet, 2, "FT")
    else:
        draw(2, feet, 1, "FT")
        draw(3, "")
    meters = number(meters, 2)
    draw(4, meters + " M")
    draw(5, bottom)
    print(title, feet, "ft", meters, "m", bottom)
