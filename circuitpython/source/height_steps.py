# The steps of a measurement for the height program

import board
import time

READ_SECONDS = 5   # code.py sets this
i2c = board.I2C()


def take_reading():
    display.screen("HOLD STILL", "", "")
    time.sleep(1.5)                         # let the air and your hand settle
    if not sums.levels:
        sums.ref = sensor.read_sensor()[0]
    total = taken = 0
    warmth = 0
    began = time.monotonic()
    while time.monotonic() - began < READ_SECONDS:
        pressure, celsius = sensor.read_sensor()
        total += pressure - sums.ref
        warmth += celsius
        taken += 1
    sums.levels.append(total / taken)
    sums.times.append(began + (time.monotonic() - began) / 2)
    sums.temps.append(warmth / taken)


def show_progress():
    # What to do next, or the answer.
    count = len(sums.levels)
    if count == 0:
        display.screen("AT FLOOR", "PRESS", "")
    elif count == 1:
        display.show_height("GO TO TOP", 0, "PRESS")
    elif count % 2 == 0:
        height = sums.climb(sums.levels[-2], sums.levels[-1])
        display.show_height("ABOUT", height, "TO FLOOR")
    else:
        height, spread = sums.answer()
        display.show_height("HEIGHT", height, spread)


def wait_for_press(live):
    # True for a short press, False if the button was held for 3 seconds.
    # Shows the rough height while you move, if live is True.
    sensor.clear_button()
    down_since = None
    level = None
    shown = 0
    while True:
        bits = sensor.button_bits()
        now = time.monotonic()
        if bits & 4:                        # held down now
            if down_since is None:
                down_since = now
            if now - down_since >= 3:
                display.screen("START OVER", "LET GO", "")
                while sensor.button_bits() & 4:
                    time.sleep(0.05)
                return False
        elif bits & 2:                      # pressed and let go
            return True
        else:
            down_since = None
        # Reading all the time also keeps the sensor warmed up.
        new = sensor.read_sensor()[0] - sums.ref
        level = new if level is None else level + (new - level) * 0.3
        if live and now - shown > 0.4:
            shown = now
            height = sums.climb(sums.levels[0], level)
            display.show_height("GO TO TOP", height, "PRESS")


def step():
    display.start(i2c)
    sensor.start(i2c)
    while True:
        show_progress()
        if wait_for_press(len(sums.levels) == 1):
            if len(sums.levels) < 41:
                take_reading()
        else:
            sums.levels.clear()
            sums.times.clear()
            sums.temps.clear()


def run(screen_module, sensor_module, math_module):
    global display, sensor, sums
    display = screen_module
    sensor = sensor_module
    sums = math_module
    while not i2c.try_lock():
        pass
    while True:
        try:
            step()
        except OSError as error:            # readings so far are kept
            print("Check the Qwiic cables:", error)
            try:
                display.screen("NO BMP581", "CHECK", "CABLES")
            except OSError:
                pass
            time.sleep(2)
