# Native Raspberry Pi ARM64 CMake development

Rpi5_ssd: Debian13.3 ARM64, Qt6.10.2 gcc_arm64, GCC14.2, native SDL2,
CMake3.30.5 and Ninja1.12.1. Native CMake Debug/Release Qt Creator build/run
and GDB are owner accepted; 14 selected Debug CTest registrations passed.
Focused IDE parity/startup tests passed, including DebugTests persistence repair.
These results are not a full suite, deployment or physical CAN qualification.

Use [the CMake guide](build-cmake.md). Provide native ARM64 Qt modules/tools,
compiler, pkg-config and SDL2 development prerequisites. All selected Qt tools
(moc, uic, rcc and transitive QML tools) and libraries must execute/load on the
host ABI before application compilation. An installed folder is not SDK proof.

```sh
python3 scripts/dependencies.py acquire
python3 scripts/dependencies.py verify
cmake --preset dev-debug -DCMAKE_PREFIX_PATH="$QT_ROOT"
cmake --build --preset dev-debug --target RayNmeaSimulator --parallel 2
python3 scripts/cmake-dev.py test --build-root build/native-tests --qt-root "$QT_ROOT" --suites cmake_parity_tests cmake_startup_smoke --jobs 2
```

QT_ROOT is the matching gcc_arm64 prefix. Keep existing local roots/Qt Creator
configurations and separate Debug, Release and DebugTests directories. Select the
qualified native kit, not an unconfigured generic preset whose Qt prefix is empty.
DebugTests uses BUILD_TESTING=ON and explicit ray_tests_cmake build steps. CTest-only
discovery avoids duplicate QtTest execution. Clear filter/Deselect All/reselect on
reopen; refresh CTest or reopen if switching from application-only configuration
leaves CTest(none). Existing accepted settings need no migration for retirement.

SocketCAN source is selected only on Linux. Existing can0/SPI/HAT/startup services
are external prerequisites and are never configured or exercised by build tests.
Linux DESTDIR install staging follows the Ubuntu guide; runtime packages remain #18.

Rpi5_new is an OpenPlotter/OpenCPN/Signal K monitoring host, excluded from intended
RayNmeaSimulator build qualification. Its Debian12 SDK ABI incompatibility and
possible migration are deferred and are not a CMake/qmake retirement blocker.
Do not change that host, its SDK, monitoring services or CAN setup for this work.
Earlier ARM64 observations/limitations are preserved verbatim under history and
in the original M2.45E engineering report. Historical toolchain failures are not
current Rpi5_ssd failures and do not justify changing system libraries.

## Yacht Devices YDNU-02

1. Use an isolated test backbone with an independent receiver and a way to
   disconnect the gateway. Identify its USB serial port (often /dev/ttyACM0).
   Close other applications using the port. Verify read/write access.
2. Select Viewer. In Setup > NMEA2000 enable **Yacht Devices YDNU-02**,
   select the port and Save. Leave experimental TX off. In AUTO the simulator
   requests N2K at open. A gateway already set to N2K can stay there. RAW and
   0183 are incompatible with this interface. No EEPROM settings are changed.
3. In Diagnostics confirm live source addresses and PGNs. Record the OS,
   simulator and firmware versions, operating mode and a few observed PGNs.
4. For an authorized bench test, allow experimental TX in Setup, Save and
   select Generate. Enable only engine rapid update (127488), instance 0,
   at 1 Hz. Enable Sending and check RPM changes at the receiver. Press F12
   and verify cessation independently. Disconnect if unexpected traffic persists.
5. Test instance 1 separately, then both instances and dynamic data (127489).
   Verify instance, value, rate and absence of stray frames. Check that
   unplugging and reopening through Setup requires a fresh Enable Sending.
   Return to receive-only operation by clearing the TX option and saving.

The gateway supplies its source address. Silent mode or filters can prevent
delivery even when a serial write succeeds. The simulator uses compact 0x94
requests with a six-byte header, following the
[OpenCPN implementation](https://github.com/OpenCPN/OpenCPN/blob/295a3e6b0ae3bc9a1b1411ec2cc4d2ae081ad18c/model/src/comm_drv_n2k_serial.cpp#L1013-L1069).
This interpretation of [Appendix F](https://www.yachtd.com/downloads/ydnu02.pdf#page=58)
requires hardware verification. No automatic alternate-format retries are made.
