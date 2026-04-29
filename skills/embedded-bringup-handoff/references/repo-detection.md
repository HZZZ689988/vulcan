# Repo Detection

Use this reference to decide whether the current repository is an embedded or board bring-up project and what the active feature scope probably is.

## Strong Embedded Firmware Signals

- `.ioc` files
- `Core/Inc`, `Core/Src`
- `Drivers`, `Middlewares`
- HAL, LL, CMSIS, BSP-style includes
- ISR callbacks and NVIC setup
- pin macros such as `*_Pin` and `*_GPIO_Port`
- RTOS markers such as `FreeRTOS`, `osKernel`, task entry functions

STM32/CubeMX repos often include several of these at once.

## Strong Embedded Linux / Android Signals

- SoC or board names such as RK3562, RK3566, RK3568, i.MX, Allwinner, Qualcomm, MTK
- AOSP files such as `Android.bp`, `Android.mk`, `BoardConfig.mk`, `device/`, `vendor/`, `system/`, `hardware/`
- kernel files such as `arch/arm64/boot/dts`, `defconfig`, `Kconfig`, `Makefile`, `.ko`
- init and policy files such as `init*.rc`, `ueventd*.rc`, `sepolicy`, `file_contexts`
- HAL or vendor services, native daemons, JNI, NDK C/C++ tools
- board commands or logs involving `adb`, `logcat`, `dmesg`, `getprop`, `setprop`, `ip`, `tc`, `iw`, `/proc`, `/sys`
- network or device interfaces such as `wlan0`, `eth0`, `can0`, `ttyS*`, `ttyUSB*`, `spidev*`, `i2c-*`, GPIO sysfs/debugfs

## Peripheral And Feature Signals

### ADC

Look for:

- `MX_ADC*_Init`
- `HAL_ADC_*`
- analog pin names
- channel configuration
- voltage, current, temperature, sensor naming

Likely feature slugs:

- `adc-can`
- `power-rail`
- `sensor-readout`

### CAN

Look for:

- `MX_CAN*_Init`, `HAL_CAN_*`
- `can0`, SocketCAN, `candump`, `cansend`
- CAN loopback, FIFO callback handling
- protocol layers such as DroneCAN or UAVCAN

Likely feature slugs:

- `adc-can`
- `can-bringup`
- `dronecan-node`

### UART / Serial

Look for:

- `MX_USART*_Init`, `HAL_UART_*`
- `/dev/ttyS*`, `/dev/ttyUSB*`, `stty`, serial console
- RX queues, logging, GPS, modem, console text

Likely feature slugs:

- `uart-gps`
- `boot-proof`
- `log-uart`

### RTOS

Look for:

- `FreeRTOS`
- `osKernelInitialize`
- task entry functions
- hooks, queues, semaphores, notifications

Likely feature slugs:

- `freertos-app`
- `can-task`
- `uart-gps`

### Android / Linux Networking

Look for:

- `wlan0`, `eth0`, `rmnet*`, `tun*`, `tap*`
- `tc qdisc`, `iptables`, `ip rule`, `ip route`
- UDP peer learning, fanout, proxy, tunnel, QUIC, RTP, game or telemetry traffic
- native C/C++ network daemons, NDK builds, Android service scripts

Likely feature slugs:

- `wlan-qdisc`
- `udp-proxy`
- `network-bringup`
- `android-native-tool`

## Tests As Evidence

Tests often reveal what the repo already cares about. Use them to infer active scope and evidence.

Examples:

- CAN loopback tests imply partial software verification, not full hardware validation.
- Build-structure tests imply generated config or migration state, not runtime success.
- Boot or UART logging tests imply observability goals that may belong in handoff docs.
- Android native binaries that compile with NDK imply userspace implementation evidence, not device-permission or SELinux validation.

## Hardware Availability Signals

Treat hardware status as uncertain unless the user or docs say otherwise.

Signs hardware is not currently available:

- the user says hardware is missing, delayed, remote, unsupported, or unavailable;
- docs say validation is pending;
- code exists but bring-up results are absent;
- logs only show host builds, emulators, loopback, or dry runs.

Signs hardware validation likely happened:

- bring-up docs record actual board, firmware version, wiring, commands, logs, measurements, or bus captures;
- the user explicitly reports board tests, voltage readings, Wi-Fi behavior, CAN traffic, serial output, or device-node behavior;
- captured logs include real device conditions and the test date.

## Current Scope Priority

Choose the active feature scope in this order:

1. The user's current request
2. Existing project docs
3. Today's work log or latest summary
4. Tests and code evidence
5. Repo-wide peripheral presence

Do not generate docs for every detected subsystem if the user is only working on one.

## Useful Evidence Strings

- `ADC1 init and channels exist in Core/Src/main.c`
- `CAN loopback self-test path exists; no real CAN bus capture recorded yet`
- `RTOS app routes CAN RX through HAL_CAN_RxFifo0MsgPendingCallback`
- `adb shell tc qdisc show dev wlan0 was captured on the RK3562 board`
- `NDK build produced an arm64 Android binary; no device-side execution log yet`
- `No bring-up log with real external traffic is present yet`

Prefer evidence lines like these over generic claims.
