# Room and building height, CircuitPython version
# SparkFun Qwiic Micro SAMD21 + BMP581 + Micro OLED + Qwiic Button
# Needs the four height_ files beside it. No other libraries.
#
# 1. At the floor, press the button and hold still.
# 2. Go to the top, press, and hold still.
# 3. Go back to the floor, press, and hold still. The height appears.
# Repeat steps 2 and 3 to make it more accurate. Hold 3 seconds to start over.
#
# The room's own air pressure drifts all the time. Coming back to the floor
# shows how far it drifted, so the drift can be taken out.

import gc
import height_screen        # biggest first, while the memory is emptiest
gc.collect()
import height_steps
gc.collect()
import height_sensor
gc.collect()
import height_math
gc.collect()

height_steps.READ_SECONDS = 5   # how long each reading takes

# If your answers are always off by the same percentage, fix that here: divide
# the height from a tape measure by the height on the screen.
height_math.SCALE = 1.0

height_math.AIR_F = None    # None uses the sensor's own temperature. To use
                            # yours instead, put it here in Fahrenheit, like 70.
height_math.HUMIDITY = 40   # percent; matters very little

height_steps.run(height_screen, height_sensor, height_math)
