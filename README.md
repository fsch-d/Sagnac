# Fiber-Optic Sagnac Interferometer

A teaching-laboratory experiment for measuring the Sagnac effect with a polarization-maintaining (PM) optical fiber, a rotating pottery wheel, and an Arduino Nano 33 BLE Rev2. Two photodiodes measure complementary optical signals, while the onboard gyroscope measures the signed rotation frequency. Data are transmitted wirelessly to a smartphone running phyphox or a Bluetooth serial terminal.

## Physical principle

Two coherent light waves propagate in opposite directions around a rotating fiber loop. Rotation introduces a nonreciprocal phase difference

$$\Delta\phi_{\mathrm S}=\frac{8\pi A_{\mathrm{eff}}\Omega}{\lambda c}=\frac{16\pi^2 A_{\mathrm{eff}}f}{\lambda c},$$

where $\Omega=2\pi f$ is the angular velocity, $\lambda$ is the vacuum wavelength, and $A_{\mathrm{eff}}$ is the sum of the projected areas enclosed by the fiber turns. For $N$ identical circular turns of radius $r$, $A_{\mathrm{eff}}=N\pi r^2$ when the coil axis is parallel to the rotation axis.

The two returning waves are recombined with orthogonal polarizations. A second polarizing beam splitter (PBS), oriented at 45° relative to the returning polarization basis, projects them onto two complementary detection channels. In the ideal balanced case, their normalized difference is

$$a=\frac{I_1-I_2}{I_1+I_2}=\mathcal V\cos(\phi_0+\Delta\phi_{\mathrm S}),$$

where $\mathcal V$ is the fringe visibility and $\phi_0$ is a static phase offset. The overall sign depends on the detector labeling. Near quadrature, the response is approximately linear in rotation frequency. The normalization suppresses common-mode intensity fluctuations but does not eliminate detector imbalance or phase drift.

## Experimental setup

The optical components, fiber coil, photodiodes, Arduino and battery are mounted securely on a rotating pottery wheel. The wheel provides a variable rotation frequency; the Arduino measures the actual angular velocity rather than relying on the wheel setting. Align the Arduino's gyroscope z-axis with the rotation axis. The sensor need not be located exactly at the center of rotation.

### Optical arrangement

```mermaid
flowchart LR
    L[650 nm laser] --> P[Input polarization preparation]
    P --> B[Input / recombination PBS]
    B -->|CW launch| E1[PM fiber end 1]
    B -->|CCW launch| E2[PM fiber end 2]
    E1 <-->|Counterpropagating light in PM fiber coil| E2
    E1 -. Returning light .-> B
    E2 -. Returning light .-> B
    B -->|Recombined orthogonal polarizations| A[Analyzer PBS at 45 degrees]
    A --> D1[Photodiode 1]
    A --> D2[Photodiode 2]
```

This is a functional optical schematic, not a scale drawing or a specification of the individual PBS ports. Prepare the input polarization so that both counterpropagating paths are populated. Align the fiber coupling and polarization optics for good interference visibility. Record the actual fiber length, number of turns, coil dimensions and orientation for quantitative comparison with theory.

### Rotating assembly and electronics

```mermaid
flowchart TB
    subgraph W[Rotating pottery wheel platform]
        BAT[9 V battery] -->|VIN and GND| MCU[Arduino Nano 33 BLE Rev2]
        MCU -->|3.3 V and GND| LAS[650 nm laser module]
        LAS --> OPT[PM fiber interferometer and analyzer PBS]
        OPT --> PD1[Photodiode 1 and 1 MΩ resistor]
        OPT --> PD2[Photodiode 2 and 1 MΩ resistor]
        MCU -->|3.3 V reverse bias| PD1
        MCU -->|3.3 V reverse bias| PD2
        PD1 -->|A0| MCU
        PD2 -->|A1| MCU
        GY[Onboard z-axis gyroscope] --> MCU
    end
    MCU -. Bluetooth Low Energy .-> PHONE[Smartphone: phyphox or serial terminal]
```

The battery and all measurement electronics rotate with the optical setup. No signal cables need to cross the rotating interface during wireless operation.

### Components

| Component | Description |
| --- | --- |
| Microcontroller | Arduino Nano 33 BLE Rev2, with BMI270 gyroscope |
| Laser | Adafruit 1054, 650 nm, 5 mW, integrated driver, 2.8–5.2 V supply, 25 mA maximum |
| Optical fiber | Polarization-maintaining fiber arranged in a coil |
| Polarization optics | Input/recombination PBS and analyzer PBS at 45° |
| Detectors | Two photodiodes, each with a 1 MΩ load resistor |
| Rotation stage | Pottery wheel with securely mounted experimental components |
| Power | 9 V battery connected to VIN and GND |
| Acquisition | Smartphone with phyphox or a BLE Nordic UART terminal |

### Electrical connections

```text
9 V battery (+) ───────── VIN
9 V battery (−) ───────── GND

Arduino 3V3 ──┬────────── Laser red wire
              ├────────── PD1 cathode (K)
              └────────── PD2 cathode (K)

PD1 anode (A) ──┬──────── A0
                └─ 1 MΩ ─ GND

PD2 anode (A) ──┬──────── A1
                └─ 1 MΩ ─ GND

Laser black wire ──────── GND
```

The photodiodes are reverse-biased, with the Arduino measuring the voltage across each load resistor. In the linear operating region, $V\approx I_{\mathrm{photo}}R$. The 1 MΩ resistor gives a nominal conversion gain of 1 V/µA. Keep detector voltages below 3.3 V and avoid saturation. All grounds are common. The laser has an integrated driver and can be powered from the 3.3 V supply; do not connect it directly to the 9 V battery. The Nano's USB-derived 5 V pin is not needed.

The high source impedance can affect ADC settling. If needed, test a capacitor across each load resistor (e.g., 100 nF, giving a nominal 0.1 s time constant), or use a suitable buffer. These are optional improvements, not part of the baseline circuit.

## Software files

| File | Purpose |
| --- | --- |
| `Sagnac.ino` | Arduino firmware for acquisition, averaging and BLE transmission |
| `Sagnac.phyphox` | Standalone XML experiment defining the smartphone interface and data export |

Use the **native ArduinoBLE version** of the firmware, which defines the binary `sagnacData` characteristic and `sendPhyphox()` function. Earlier sketches using `phyphoxBle.h` are not the matching firmware for this XML file.

### Arduino installation

1. Install the [Arduino IDE](https://www.arduino.cc/en/software/).
2. Install the Arduino Mbed OS Nano Boards package in Boards Manager.
3. Install `ArduinoBLE` and `Arduino_BMI270_BMM150` using Library Manager. The phyphox Arduino library is not required.
4. Open `Sagnac.ino` (in a sketch directory named `Sagnac`), select **Arduino Nano 33 BLE Rev2** or the corresponding Nano 33 BLE board entry, and select the serial port.
5. Compile and upload. Keep the platform stationary during the five-second startup gyroscope calibration. The onboard LED is on during calibration and toggles approximately once per second during acquisition.
6. Optionally open the USB Serial Monitor at 115200 baud to check the output.

### Smartphone installation and use

1. Install [phyphox](https://phyphox.org/) on the smartphone.
2. Download the raw `Sagnac.phyphox` file from this repository and open/import it in phyphox.
3. Power the Arduino and allow startup calibration to finish with the wheel stationary.
4. Open the **Sagnac Interferometer** experiment, select the BLE device named `Sagnac` if prompted, and start recording.
5. Use the **Photodiodes**, **Rotation** and **Sagnac signal** tabs to inspect the data. The last tab includes asymmetry versus rotation frequency.
6. Stop the measurement and export the data using the phyphox menu.

Alternatively, connect using a BLE terminal supporting the Nordic UART Service (e.g., Serial Bluetooth Terminal on Android). Enable logging and disable additional terminal timestamps for clean CSV output. Disconnect other BLE clients before switching applications.

## Data acquisition and format

The firmware samples the photodiodes approximately every 10 ms using 12-bit ADC conversion. Gyroscope readings are collected as they become available. Both signals are averaged over approximately one second. The gyroscope offset is determined during startup, and the signed frequency is calculated by dividing the corrected angular velocity in degrees per second by 360.

| CSV column | Quantity | Unit |
| --- | --- | --- |
| `time_s` | Midpoint of averaging interval relative to Arduino acquisition startup | s |
| `PD1_V` | Mean raw photodiode 1 voltage | V |
| `PD2_V` | Mean raw photodiode 2 voltage | V |
| `frequency_Hz` | Signed rotation frequency | Hz |
| `asymmetry` | Normalized difference of corrected detector signals | dimensionless |

The firmware calculates corrected signals as $I_i=g_i(V_i-V_{i,0})$, where the gain and offset constants can be adjusted in the sketch. By default, both gains are unity and both offsets are zero. Invalid frequency or asymmetry values are reported as NaN (e.g., missing/saturated gyro data or insufficient total detector signal).

### BLE interface

The Arduino advertises as `Sagnac`. It provides two interfaces: Nordic UART for ASCII CSV records and a separate binary notification characteristic for phyphox. USB serial also provides CSV output.

- Sagnac service: `7b9e0001-8c21-4b65-a9e0-53d0a6c10001`
- Sagnac data characteristic: `7b9e0002-8c21-4b65-a9e0-53d0a6c10001`
- Binary payload: five little-endian IEEE 754 float32 values, 20 bytes total, in the same order as the CSV columns (offsets 0, 4, 8, 12 and 16 bytes).

The XML configuration is installed on the phone; it is not transferred by the Arduino. This allows the visualization to be modified independently of the firmware.

## Suggested measurement procedure

1. Measure detector dark offsets and ambient-light backgrounds with the wheel stationary.
2. Align the interferometer and verify that neither photodiode saturates. Determine relative detector gains if necessary.
3. Set the static phase near quadrature if the optical setup permits it, and record the stationary asymmetry.
4. Record data at several stable rotation frequencies in both directions where the wheel permits. Allow the signals to settle after each speed change.
5. Export the data and plot asymmetry versus signed rotation frequency. Compare the measured response with the expected Sagnac phase, accounting for fringe visibility and static phase. Use the measured effective coil area, not an assumed geometry.
6. Examine the raw detector voltages and their sum to identify intensity drift, clipping or other systematic effects.

## Safety

The 5 mW visible laser is labeled Class IIIa. Avoid direct and specular eye exposure, terminate beams appropriately, and follow institutional laser-safety procedures. Secure the battery, fiber and optical components against centrifugal forces, keep the rotating platform balanced, and stop the wheel before making adjustments. Do not exceed the safe mechanical speed of the assembly.
