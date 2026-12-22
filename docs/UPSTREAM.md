# Upstream baseline

[Capsule Radar v1.10.0](https://github.com/socquique/capsule-radar/tree/4754f86e8a3144b80407a1d1fce68129aedd44ab) supplies the LCD driver, CST820 touch driver, TCA9554 support, headers, partitions and build settings. The preparation script verifies the commit against the upstream build log before staging files. It does not compile upstream application logic or network clients.

The tagged MIT license credits Quique Tortosa (socquique), 2026. Its Git blob is 30a1d7107d1ec9dc02f97061d8ffbcf7894e1710. The preparation script copies LICENSE to the staged project. Retain the full notice with distributions. The board header identifies the panel initialization sequence as vendor demo code. Review that code separately before releasing binaries.

[Reference build](https://github.com/ResonantEcho/Skydar/actions/runs/51006730279) succeeded for esp32-s3-lcd-21. Physical testing is pending. Skydar keeps pioarduino 53.03.13 and LVGL 8.4.0. Its own feed decoder uses ArduinoJson 7.4.2. The dependency and vendor rights review remains open. Aircraft data permissions depend on the source.
