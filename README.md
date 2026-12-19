# PurrPal 🐾

An interactive Arduino virtual pet with an animated OLED interface, evolving needs, and reactions to its physical environment.

Inspired by Tamagotchi, PurrPal combines embedded programming, sensor input, and character animation to create a small digital companion that needs care and attention.

Developed as an individual Microprocessor Design course project at the Technical University of Cluj-Napoca.

## Meet PurrPal

PurrPal has five needs that change over time:

- **Happiness**
- **Energy**
- **Satiety**
- **Hygiene**
- **Health**

Feed, pet, clean, and play with your companion, or let it sleep to recover energy. Its needs influence its behaviour, expressions, and reactions.

PurrPal also responds to darkness, temperature changes, and tilting the device.

## Features

- Animated cat with blinking, tail movements, and expressive reactions.
- Joystick-controlled menus and care actions.
- Five evolving needs with values between 0 and 100.
- Automatic sleep and energy recovery.
- Environmental monitoring using light, temperature, and tilt sensors.
- Action-specific buzzer melodies and sound control.
- Away mode that slows the decline of happiness, satiety, and hygiene.
- Non-blocking timing using `millis()`.
- Display updates triggered only when the interface changes.

## Hardware

| Component | Purpose |
| --- | --- |
| Arduino Uno R3 | Main controller |
| SSD1306 OLED, 128 × 64 | Interface and animations |
| Analog joystick with push button | Navigation and interaction |
| Passive buzzer | Audio feedback |
| LDR photoresistor | Ambient-light sensing |
| 10 kΩ NTC thermistor | Temperature sensing |
| Tilt switch | Tilt-event detection |
| Resistors, breadboard, and jumper wires | Circuit assembly |

## Connections

| Component signal | Arduino Uno pin |
| --- | --- |
| OLED SDA | A4 |
| OLED SCL | A5 |
| Joystick X | A0 |
| Joystick Y | A1 |
| Joystick button | D2 |
| LDR voltage-divider output | A2 |
| NTC voltage-divider output | A3 |
| Tilt switch | D4 |
| Passive buzzer | D8 |

The joystick button and tilt switch use the Arduino's internal pull-up resistors.

The analog sensor circuits use these voltage-divider arrangements:

- **Light:** 5V → LDR → A2 → 10 kΩ resistor → GND
- **Temperature:** 5V → 10 kΩ resistor → A3 → NTC → GND

The OLED I²C address is configured as `0x3C`.

The temperature calculation assumes a 10 kΩ NTC at 25°C with a beta value of 3950 K. Adjust these constants if your thermistor has different specifications.

## Controls

### Home Screen

| Joystick input | Action |
| --- | --- |
| Up | Play |
| Down | Sleep |
| Left | Open the main menu |
| Right | Feed |
| Press | Pet the cat when awake, or request waking when asleep |

Waking is restricted when energy is critically low.

### Menus

Move the joystick up or down to select an option, then press to confirm.

The main menu provides access to:

- **Stats** — current needs and health.
- **Environment** — light, temperature, and tilt readings.
- **Care** — feeding, playing, petting, cleaning, and sleeping.
- **Sound** — enable or disable melodies.
- **Away** — slow selected needs while the user is absent.
- **Back** — return to the home screen.

Press the joystick button to exit Away mode.

## Software Design

The sketch uses a state-based architecture to manage interface screens, sleep, actions, and reactions.

The main loop updates sensors, needs, input, sound, and animation using elapsed-time checks rather than blocking delays.

Technical details include:

- **Temperature hysteresis** to avoid repeated state changes near thresholds.
- **Software debouncing** for the tilt switch.
- **Reaction priorities:** user actions take precedence over environmental reactions, which take precedence over spontaneous reactions.
- **A redraw flag** to avoid unnecessary OLED refreshes.
- **Graphics drawn with Adafruit GFX primitives**, including the cat and its expressions.

## Getting Started

1. Clone or download this repository.
2. Open `Purr_Pal/Purr_Pal.ino` in Arduino IDE.
3. Keep `Pitches.h` in the same folder as the sketch.
4. Install these libraries through Library Manager:
   - **Adafruit GFX Library**
   - **Adafruit SSD1306**
   - Any dependencies requested by the installer
5. Select **Arduino Uno** as the board.
6. Assemble the circuit using the wiring diagram.
7. Connect the board and select its serial port.
8. Click **Verify**, then **Upload**.

`Wire` and `math.h` are provided by the Arduino toolchain.

## Documentation and Circuit

- [Project documentation](docs/Purr_Pal_Documentation.pdf)
- [Circuit diagram — SVG](docs/Purr_Pal_Circuit.svg)

### Breadboard Wiring

![PurrPal breadboard wiring diagram](docs/Purr_Pal_bb.png)

## Current Limitations

- Pet statistics are stored in RAM and reset when the device restarts.
- Temperature readings depend on the thermistor specifications and resistor values.
- Light reactions use a raw analog threshold that may need adjustment for the surrounding environment.

## Author and References

Developed by **Alexandra-Georgiana Teslovan**.

Built using the Arduino framework, Adafruit GFX, and Adafruit SSD1306.

References and supporting resources are listed in the project documentation.
