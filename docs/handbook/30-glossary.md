# Glossary

| Term | Meaning |
|---|---|
| **Active power (P)** | the real power the load uses, in watts |
| **Backlog** | readings stored on the device that have not yet been sent to the server |
| **BLE** | Bluetooth Low Energy. Used only for pairing |
| **Bearer key / device key** | a secret string the device sends in the `Authorization` header. The server uses it to accept the device |
| **Commit** | the last pairing step: the device tries the Wi-Fi and the server with the staged settings |
| **CT, VT** | current transformer, voltage transformer. Their ratio scales what a meter shows (primary or secondary values) |
| **Energy counter** | the meter's cumulative kWh (sent as Wh). It only goes up, except when reset |
| **ESP Web Tools** | the library behind the "Install firmware" button. It flashes through Web Serial |
| **FC03 / FC04** | Modbus function codes: read holding registers, read input registers |
| **Hello** | the first request to the server: checks the key, returns the time |
| **LVGL** | the graphics library that draws the screens |
| **Modbus RTU** | a simple serial protocol for meters. The device asks, the meter answers |
| **NVS** | the small settings store in the ESP32's flash |
| **Pairing code / pop** | 6 digits shown on the device, needed to open the Bluetooth link ("proof of possession") |
| **Profile (meter)** | one row of the meter table: where each value is, its format and its scale |
| **protocomm** | Espressif's framework for secure provisioning over BLE or Wi-Fi |
| **PZEM-004T v3** | a low-cost AC meter module with a serial output |
| **Quadrant-coded power factor** | a power factor from -2 to 2 where the range says whether the load is leading or lagging (Schneider iEM3x50) |
| **RS-485** | a differential serial bus common in industrial meters. Needs an adapter to connect to the ESP32 |
| **Segment** | one file of up to 256 readings in the offline queue |
| **Security 1** | protocomm's key exchange mode that uses a pairing code |
| **SPIFFS** | the flash file system that holds the offline queue |
| **Thinning** | after the first offline hour, storing one reading every 30 s instead of every interval |
| **Unix time (ts)** | seconds since 1 January 1970 UTC. The timestamp of every reading |
| **Web Bluetooth / Web Serial** | browser features that let a web page talk to Bluetooth or USB-serial devices. Chrome and Edge only |
| **`.q` / `.u` segment** | readings with a known clock / readings waiting for the clock |
