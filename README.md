# Air_Pressure_Height_Ruler

Measure the height of a room, a building or a hike with air pressure. This project uses a SparkFun Qwiic Micro (SAMD21) and a BMP581 pressure sensor. The boards connect with Qwiic cables, and you load the program by dragging one file onto the board. The room and building program also comes in a CircuitPython version.

![The screens you see while measuring a room](images/room-screens.png)

*Screens drawn from the program's own font and layout. The heights are examples.*

## Programs

| Program | Use it for | How it works |
| --- | --- | --- |
| `room_height` | Rooms and buildings | You read the floor, the top, and the floor again. The second floor reading cancels steady changes in air pressure. |
| `circuitpython` | Rooms and buildings | Measures the same way as `room_height`, but runs in CircuitPython. |
| `hike_height` | Hikes | You save a reading at the bottom and another at the top. The board sleeps in between and keeps the readings when the power is off. |

## Hardware

- [SparkFun Qwiic Micro - SAMD21](https://www.sparkfun.com/sparkfun-qwiic-micro-samd21-development-board.html) (DEV-15423)
- [SparkFun Micro Pressure Sensor - BMP581 (Qwiic)](https://www.sparkfun.com/sparkfun-micro-pressure-sensor-bmp581-qwiic.html) (SEN-20171)
- [SparkFun Micro OLED Breakout (Qwiic)](https://www.sparkfun.com/sparkfun-micro-oled-breakout-qwiic-lcd-22495.html) (LCD-22495)
- [SparkFun Qwiic Button - Red LED](https://www.sparkfun.com/sparkfun-qwiic-button-red-led.html) (BOB-15932)
- Three Qwiic cables and a micro-USB data cable
- 3D-printed case (see [3D model](#3d-model))

Connect them in this order: Qwiic Micro, OLED, button, BMP581. Keep the default addresses: 0x3D for the OLED, 0x6F for the button and 0x47 for the BMP581.

To run from a single-cell LiPo battery, solder a 2-pin JST connector to the pads on the underside of the Qwiic Micro. Check the polarity before you plug in the battery.

## 3D model

The CAD files for the case are in [`measuring-tape-cad`](measuring-tape-cad). Print the parts, then fit the boards inside before you load a program.

## Load a program

This is the quickest way, and it works for both the room program and the hike program. You don't need the Arduino IDE. To use CircuitPython instead, see [CircuitPython version](#circuitpython-version).

1. Download a `.uf2` file from [`firmware`](firmware).
2. Connect the Qwiic Micro by USB and press its reset button twice, quickly.
3. Drag the file onto the **Qwiic Micro** drive that appears.

The screen shows **AT FLOOR** for the room program or **AT BOTTOM** for the hike program. Don't use the CIRCUITPY drive if you see one. Loading either program replaces CircuitPython on the board.

## Measure a room or building

1. Leave the ruler on for 10 minutes where you'll use it.
2. Put the sensor on the floor, press the button, and hold still for about 7 seconds.
3. Take it to the top, press, and hold still.
4. Return to the floor, press, and hold still. The screen shows the height.
5. Repeat steps 3 and 4 twice more for an average. The +/- number shows how closely the readings agree.

Hold the button for 3 seconds to start over. For the best answer, close doors and windows, turn off fans, and keep warm hands off the sensor.

## Measure a hike

1. If the screen doesn't say AT BOTTOM, clear the old readings. Hold the button for 10 seconds, let go, then hold it for 3 seconds.
2. At the bottom, hold the button for 3 seconds. The screen says AT TOP when the reading is saved.
3. At the top, press for about a second to wake the board, and let go. Then hold for 3 seconds to see your climb.

## CircuitPython version

This is a second way to run the room and building ruler. Choose it if you'd rather work in Python. There is no CircuitPython version of the hike program.

> **Not yet tested on a real board.** This version has only been run in simulation. Do the quick test below before you rely on it.

### Load it

You need CircuitPython 11, because the `.mpy` files are compiled for it. The board holds one program at a time, so this replaces the `.uf2` program.

1. Download [CircuitPython for the Qwiic Micro](https://circuitpython.org/board/sparkfun_qwiic_micro_no_flash/). Choose version 11. If you added a flash chip to the back of your board, use the [with-flash download](https://circuitpython.org/board/sparkfun_qwiic_micro_with_flash/) instead.
2. Connect the board by USB and press its reset button twice, quickly.
3. Drag the CircuitPython `.uf2` file onto the **Qwiic Micro** drive. The board restarts and a drive named **CIRCUITPY** appears.
4. If CIRCUITPY has older code on it, copy anything you want to keep to your computer, then delete the old `.py` files.
5. Open [`circuitpython/copy-to-CIRCUITPY`](circuitpython/copy-to-CIRCUITPY). Copy the four `height_` files onto CIRCUITPY, then copy `code.py` last. Put them directly on the drive, not in a folder.

The program starts by itself and the screen shows **AT FLOOR**. [Measure a room or building](#measure-a-room-or-building) the same way as with the `.uf2` version.

Don't copy the files in `circuitpython/source` onto the board. They are readable copies of the four `.mpy` files, and the board can run out of memory compiling them.

### Test it

1. Leave the ruler on a table and take three readings without moving it. The height should be within about 3 inches of 0.
2. Measure a height you can check with a tape measure.

### Change the settings

Open `code.py` on the CIRCUITPY drive in any text editor. The program restarts when you save.

| Setting | What it does |
| --- | --- |
| `height_math.SCALE` | Corrects answers that are always off by the same percentage |
| `height_steps.READ_SECONDS` | Sets how long each reading takes |
| `height_math.AIR_F` | `None` uses the sensor's temperature. A number sets the air temperature in Fahrenheit. |
| `height_math.HUMIDITY` | Sets the humidity in percent, which matters very little |

### If it doesn't start

If the screen stays blank, check that all five files are directly on CIRCUITPY. A serial monitor shows the error:

- `ImportError: no module named ...` means a file is missing.
- `incompatible .mpy file` means the board has a different CircuitPython version. Install version 11.

To go back, press reset twice and drag `room_height.uf2` onto the Qwiic Micro drive.

## Accuracy

These programs have not yet been checked against a tape measure or a surveyed elevation. The main sources of error are:

- **Air temperature:** an error of 5°F changes the answer by about 1%.
- **Changing air pressure:** 1 hPa looks like about 28 feet near sea level. The room program cancels steady changes, but the hike program can't.
- **Wind, fans, sunlight and warm hands** on the sensor.

## Optional: change the Arduino code

You only need the Arduino IDE to change the Arduino programs or their settings. The sketches need no extra libraries.

1. In the Arduino IDE, open **File > Preferences** and add this to **Additional boards manager URLs**:

   ```
   https://raw.githubusercontent.com/sparkfun/Arduino_Boards/main/IDE_Board_Manager/package_sparkfun_index.json
   ```

2. In **Boards Manager**, install **Arduino SAMD Boards (32-bits ARM Cortex-M0+)**, then **SparkFun SAMD Boards**.
3. Open a sketch and choose **SparkFun Qwiic Micro** as the board.
4. Press reset twice, choose the port, and upload.

The settings are near the top of each sketch:

| Setting | Sketch | What it does |
| --- | --- | --- |
| `SCALE` | `room_height` | Corrects answers that are always off by the same percentage |
| `READ_SECONDS` | `room_height` | Sets how long each reading takes |
| `USE_SENSOR_TEMP`, `AIR_F` | both | Uses the sensor's temperature, or one you enter |
| `AWAKE_MS` | `hike_height` | Sets how long the screen stays on before the board sleeps |

## How it works

Each height comes from the ratio of two pressures and the air temperature:

`height in meters = 29.27 × temperature in kelvin × ln(lower pressure / upper pressure)`

![A second floor reading shows how far the pressure drifted](images/drift-cancel.png)

The room program takes a floor reading before and after each reading at the top. It uses the two to estimate the floor pressure at the moment you were at the top.

## License
This project is _**open source**_! 

Various bits of the code have different licenses applied. Anything SparkFun wrote is beerware; if you see me (or any other SparkFun employee) at the local, and you've found our code helpful, please buy us a round!

Please use, reuse, and modify these files as you see fit. Please maintain attribution to SparkFun Electronics and release anything derivative under the same license.

Distributed as-is; no warranty is given.

\- Your friends at SparkFun.
