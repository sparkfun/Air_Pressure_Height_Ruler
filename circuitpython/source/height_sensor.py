# Qwiic Button and BMP581 pressure sensor for the height program

import time

SENSOR = 0x47
BUTTON = 0x6F

i2c = None
one = bytearray(1)
six = bytearray(6)


def start(bus):
    global i2c
    i2c = bus
    i2c.writeto(SENSOR, b"\x7e\xb6")        # reset
    time.sleep(0.005)
    i2c.writeto_then_readfrom(SENSOR, b"\x01", one)
    if one[0] != 0x50:
        raise OSError("not a BMP581")
    i2c.writeto_then_readfrom(SENSOR, b"\x28", one)
    if one[0] & 6 != 2:
        raise OSError("BMP581 did not start")
    i2c.writeto(SENSOR, b"\x15\x01")        # flag each new reading
    i2c.writeto(SENSOR, b"\x36\x72")        # average 64 pressure, 4 temperature


def read_sensor():
    # Pressure in 1/64 pascals, and temperature in Celsius.
    i2c.writeto(SENSOR, b"\x37\xf2")        # measure once
    time.sleep(0.06)
    for _ in range(30):
        time.sleep(0.002)
        i2c.writeto_then_readfrom(SENSOR, b"\x27", one)
        if one[0] & 1:
            i2c.writeto_then_readfrom(SENSOR, b"\x1d", six)
            pressure = six[5] << 16 | six[4] << 8 | six[3]
            if not 1920000 < pressure < 8000000:
                break
            whole = six[2] - 256 if six[2] > 127 else six[2]
            return pressure, whole + six[1] / 256
    raise OSError("no reading from the BMP581")


def button_bits():
    # Bit 2 is "held down now", bit 1 is "pressed since we last cleared it".
    i2c.writeto(BUTTON, b"\x03")
    i2c.readfrom_into(BUTTON, one)
    return one[0]


def clear_button():
    i2c.writeto(BUTTON, b"\x03\x00")
