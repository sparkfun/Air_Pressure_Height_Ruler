# The height arithmetic for the height program

import math

SCALE = 1.0        # code.py sets these three
AIR_F = None
HUMIDITY = 40

# One entry for each reading, in order: floor, top, floor, top, ... floor.
levels = []        # pressure, as the difference from ref
times = []         # when it was taken, in seconds
temps = []         # temperature, in Celsius
ref = 0            # the first pressure seen, in 1/64 pascals


def climb(low, high):
    # Meters from pressure "low" up to pressure "high". Uses the full formula,
    # because air thins out as you climb.
    if AIR_F is None:
        celsius = sum(temps) / len(temps)
    else:
        celsius = (AIR_F - 32) / 1.8
    steam = HUMIDITY * 6.112 * math.exp(17.62 * celsius / (243.12 + celsius))
    kelvin = (celsius + 273.15) * (1 + 24.2 * steam / ref)
    x = (low - high) / (ref + high)
    # x - x*x/2 + x*x*x/3 is log(1 + x), without losing the small digits.
    return 29.27 * kelvin * SCALE * x * (1 - x / 2 + x * x / 3)


def height_at(i):
    # Compares reading i with the ones before and after it, which were taken at
    # the other end. Judging the drift from those two gives the height.
    part = (times[i] - times[i - 1]) / (times[i + 1] - times[i - 1])
    other = levels[i - 1] + (levels[i + 1] - levels[i - 1]) * part
    if i % 2:                               # odd readings are at the top
        return climb(other, levels[i])
    return climb(levels[i], other)


def answer():
    # The average height, and how far apart the trips were.
    heights = [height_at(i) for i in range(1, len(levels) - 1)]
    spread = "1 LAP"
    if len(heights) > 1:
        spread = (max(heights) - min(heights)) / 2 / 0.0254
        spread = "+/-" + str(max(1, round(spread))) + " IN"
    return sum(heights) / len(heights), spread
