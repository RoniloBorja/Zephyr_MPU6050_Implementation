# Zephyr MPU6050 Implementation

An embedded systems laboratory project that demonstrates I²C communication between an ESP32 and an MPU6050 inertial measurement unit (IMU) using Zephyr RTOS.

## Project Description

This custom C application uses Zephyr's built-in MPU6050 sensor driver to acquire three-axis acceleration, three-axis angular velocity, and internal sensor temperature. The application converts Zephyr's SI-unit readings to match the companion ESP-IDF implementation and displays them on the serial monitor approximately every second.

| Measurement | Output unit |
| --- | --- |
| Acceleration (X, Y, Z) | g |
| Angular velocity (X, Y, Z) | degrees per second (deg/s) |
| Internal sensor temperature | °C |

The objective is to demonstrate devicetree-based hardware configuration, the Zephyr sensor API, I²C communication, unit conversion, and periodic data acquisition using an RTOS.

## Materials Used

| Component | Quantity | Purpose |
| --- | ---: | --- |
| ESP32 development board (ESP-32U module) | 1 | Main microcontroller |
| MPU6050 sensor module | 1 | Measures acceleration, angular velocity, and internal temperature |
| Perforated prototype board (perfboard) | 1 | Mounts the components |
| Connecting wires | As needed | Power and I²C connections |
| USB data cable | 1 | Power, firmware upload, and serial communication |
| Computer | 1 | Build, flash, and monitor the application |

### Software Requirements

- Zephyr RTOS workspace and `west` command-line tool
- Zephyr SDK 1.0.1 with the `xtensa-espressif_esp32_zephyr-elf` toolchain (original setup)
- Python virtual environment with Zephyr dependencies installed
- Espressif HAL and required binary blobs
- Windows Command Prompt (CMD), Git, CMake, and Ninja
- USB serial driver, if required

Tested build shown in the documentation: Zephyr `v4.5.0-3564-ge93364226633` (reported version 4.5.99), ESP32-DevKitC board target `esp32_devkitc/esp32/procpu`.

## Pin Mapping

| MPU6050 pin | ESP32 pin | Function |
| --- | --- | --- |
| VCC | 3.3V | Power supply |
| GND | GND | Common ground |
| SDA | GPIO21 | I²C serial data |
| SCL | GPIO22 | I²C serial clock |
| AD0 | Low / default address | Selects `0x68` |
| INT | Not used | Polling mode does not require interrupts |
| XDA, XCL | Not used | Auxiliary I²C interface |

The application uses I²C bus `i2c0` and the configured 7-bit address `0x68`. GPIO assignments come from the board devicetree. Unlike the ESP-IDF implementation, this application does not probe alternate addresses.

## Process Flow

```mermaid
flowchart TD
    A([Start]) --> B[Zephyr initializes devices from devicetree]
    B --> C{Sensor and I2C bus ready?}
    C -- No --> D[Print error and return]
    C -- Yes --> E[Read WHO_AM_I register 0x75]
    E --> F{Register read successful?}
    F -- No --> D
    F -- Yes --> G[Print sensor address and device ID]
    G --> H[Fetch new sensor sample]
    H --> I[Retrieve acceleration, gyro and temperature channels]
    I --> J{All operations successful?}
    J -- Yes --> K[Convert acceleration to g and gyro to deg/s]
    K --> L[Print all measurements]
    J -- No --> M[Print read error]
    L --> N[Sleep for 1 second]
    M --> N
    N --> H
```

## Project Structure

```text
Zephyr_MPU6050_Implementation/
├── .gitignore
├── CMakeLists.txt
├── app.overlay
├── prj.conf
├── README.md
├── src/
│   └── main.c
└── docs/
    └── images/
        ├── hardware-horizontal.webp
        ├── hardware-vertical.webp
        ├── zephyr-build-flash.webp
        └── zephyr-sensor-readings.webp
```

| File | Purpose |
| --- | --- |
| `CMakeLists.txt` | Loads Zephyr's build system and includes `src/main.c`. |
| `app.overlay` | Describes the MPU6050 on I²C bus 0. |
| `prj.conf` | Enables I²C, sensors, polling mode, and floating-point output. |
| `src/main.c` | Checks device readiness, fetches measurements, converts units, and prints readings. |
| `docs/images/` | Hardware photographs and actual build and runtime screenshots. |

## Hardware and Software Configuration

### Devicetree overlay (`app.overlay`)

```dts
&i2c0 {
    mpu6050: mpu6050@68 {
        compatible = "invensense,mpu6050";
        reg = <0x68>;
        status = "okay";
    };
};
```

The `compatible` property selects the MPU6050 driver; `reg` specifies the I²C address. The `mpu6050` node label allows the application to retrieve the device and I²C specification.

### Kconfig (`prj.conf`)

```conf
CONFIG_I2C=y
CONFIG_SENSOR=y
CONFIG_MPU6050_TRIGGER_NONE=y
CONFIG_CBPRINTF_FP_SUPPORT=y
```

These settings enable the I²C and sensor subsystems, select polling rather than sensor interrupts, and support floating-point formatted output.

### Application Logic

1. `DEVICE_DT_GET()` and `I2C_DT_SPEC_GET()` obtain the sensor and its bus configuration.
2. `device_is_ready()` and `i2c_is_ready_dt()` check device readiness.
3. `i2c_reg_read_byte_dt()` reads the `WHO_AM_I` register (`0x75`). The program prints the ID; the custom application does not independently reject unexpected ID values.
4. `sensor_sample_fetch()` requests fresh data through Zephyr's sensor driver.
5. `sensor_channel_get()` retrieves `SENSOR_CHAN_ACCEL_XYZ`, `SENSOR_CHAN_GYRO_XYZ`, and `SENSOR_CHAN_DIE_TEMP` in sequence, provided previous operations succeeded.
6. `sensor_value_to_double()` converts Zephyr sensor values to floating-point numbers. The application then converts the units and prints the results using `printf()`.
7. `k_sleep(K_SECONDS(1))` suspends the application thread for one second before repeating. This is the polling delay, not the internal sensor sampling frequency.

### Unit Conversion

| Measurement | Zephyr sensor API unit | Conversion to display unit |
| --- | --- | --- |
| Acceleration | m/s² | g = acceleration / 9.80665 |
| Angular velocity | rad/s | deg/s = angular velocity × 57.2957795 |
| Temperature | °C | No additional conversion |

## How to Run

The following Windows commands assume the original Zephyr workspace is already installed and the application is a sibling of the `zephyr` directory. If cloning the repository, place it in `C:\Users\user\zephyrproject\zephyrproject\Zephyr_MPU6050_Implementation`.

Connect the ESP32 using a USB data cable and close other serial monitors before flashing.

### 1. Activate the environment

```cmd
call C:\Users\user\zephyrproject\.venv\Scripts\activate.bat
cd /d C:\Users\user\zephyrproject\zephyrproject\zephyr
```

### 2. Build

```cmd
west build -p always -b esp32_devkitc/esp32/procpu -d build_mpu6050_custom ..\Zephyr_MPU6050_Implementation
```

### 3. Flash

```cmd
west flash -d build_mpu6050_custom
```

The documented flash automatically selected `COM12`. The actual port may differ on another PC.

### 4. Monitor

```cmd
west espressif monitor
```

Press Ctrl + ] to exit the monitor. If the application is stored elsewhere, replace the relative application path in the build command with its actual path.

## Documentation and Results

### Hardware setup

The ESP32 and MPU6050 are mounted on a perfboard and powered through the ESP32 USB connection.

![ESP32 and MPU6050 mounted on perfboard](docs/images/hardware-horizontal.webp)

<img src="docs/images/hardware-vertical.webp" alt="Powered ESP32 and MPU6050 prototype, vertical view" width="260">

### Successful build and flash

![Zephyr build and flash terminal output](docs/images/zephyr-build-flash.webp)

The build completed all 249 steps, successfully created an ESP32 image, and flashed it through COM12. The flash log reports that the written data hash was verified. The build reports 151,216 bytes of flash usage (3.61% of the configured region).

### Serial monitor output

![Zephyr boot and MPU6050 sensor readings](docs/images/zephyr-sensor-readings.webp)

The custom application booted under Zephyr and reported the sensor address and device identification as `0x68`. An example captured from the serial monitor is:

```text
MPU6050: Address: 0x68, WHO_AM_I: 0x68
MPU6050: Accel (g): X=-0.20 Y=-0.10 Z=0.64 | Gyro (deg/s): X=0.35 Y=-3.40 Z=0.32 | Temp=32.3 C
```

The displayed readings vary across successive samples, demonstrating ongoing acquisition of all seven measurements. The observed temperature is approximately 32.2–32.5 °C and represents the chip's internal temperature, not ambient temperature. The acceleration magnitude in many readings is below 1 g and the gyroscope has a nonzero Y-axis reading; these observations warrant calibration or further stationary testing before using the system for quantitative motion measurements. The screenshots demonstrate functional operation, not calibrated accuracy.

## Comparison with ESP-IDF

| Feature | ESP-IDF implementation | Zephyr implementation |
| --- | --- | --- |
| Application entry point | `app_main()` | `main()` |
| Hardware configuration | C-based I²C configuration | Devicetree overlay |
| Sensor access | Direct register reads | Zephyr sensor API (plus ID register read) |
| Timing | `vTaskDelay()` | `k_sleep()` |
| Display units | g, deg/s, °C | g, deg/s, °C |

## Conclusion

The custom Zephyr application successfully builds, flashes, and acquires MPU6050 measurements on the ESP32. By using the Zephyr sensor driver and devicetree configuration, it achieves the same display functionality as the ESP-IDF laboratory application while demonstrating a different embedded software architecture.

## References

- [Zephyr Getting Started Guide](https://docs.zephyrproject.org/latest/develop/getting_started/index.html)
- [Zephyr MPU6050 Sample](https://docs.zephyrproject.org/latest/samples/sensor/mpu6050/README.html)
- [Zephyr Sensor API](https://docs.zephyrproject.org/latest/hardware/peripherals/sensor/index.html)
