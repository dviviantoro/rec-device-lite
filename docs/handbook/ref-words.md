# Word list

| Word | Meaning |
|---|---|
| **Active power (P)** | the real power the load uses, in watts |
| **Backlog** | readings stored on the device that have not been sent yet |
| **Baud rate** | how fast data travels on a serial line, in bits per second |
| **BLE** | Bluetooth Low Energy. Used only for pairing |
| **BOM** | bill of materials: the list of parts for the circuit board |
| **Commit** | the page's last message in pairing, sent by **Save and finish**: save the settings now. The device also does it by itself after 10 seconds online |
| **CPL** | component placement list: where each part goes on the board and which way it points |
| **CT, VT** | current transformer, voltage transformer. Their ratio scales what a meter shows |
| **Dashboard** | the web page of the server that shows the latest readings |
| **DC** | direct current, as from a battery or a 24 V supply |
| **Device key** (bearer key) | a secret text the device sends with every request. The server uses it to accept the device |
| **Endpoint** | a named mailbox for messages, in the pairing protocol or a server |
| **Energy counter** | the meter's total kWh (sent as Wh). It only goes up, unless reset |
| **ESP Web Tools** | the software behind the **Install firmware** button. It loads through Web Serial |
| **FC03 / FC04** | Modbus function codes: read holding registers, read input registers |
| **Firewall** | the part of a computer that blocks or allows network connections |
| **Firmware** | the software inside a device |
| **Flashing** | loading firmware onto a device |
| **Gerber** | the drawing files a factory makes a circuit board from |
| **Hello** | the first request to the server: checks the key and returns the time |
| **Isolated** | with no direct wire between two sides, so voltage differences cannot pass |
| **KiCad** | the free program used to draw the circuit board |
| **Level shifter** | a small module that changes a signal from one voltage to another |
| **LVGL** | the graphics library that draws the screens |
| **Mains** | the electric power from the wall socket or the grid. It can kill |
| **Modbus RTU** | a simple protocol for meters: the device asks, the meter answers |
| **Node.js** | a free program that runs the test server and builds the web page |
| **NVS** | the small settings memory in the ESP32 |
| **Pairing** | giving the device its Wi-Fi, server and meter settings over Bluetooth |
| **Pairing code / pop** | 6 digits shown on the device, needed to open the Bluetooth link ("proof of possession") |
| **PCB** | printed circuit board |
| **PlatformIO** | a free tool that builds and loads firmware |
| **Profile (meter)** | one row of the meter table: where each value is, its format and its scale |
| **protocomm** | Espressif's system for secure setup over Bluetooth or Wi-Fi |
| **PZEM-004T v3** | a cheap AC meter module with a serial output |
| **Quadrant-coded power factor** | a power factor from -2 to 2, where the range says if the load leads or lags (Schneider iEM3x50) |
| **Register** | one numbered box of data inside a meter |
| **RS-485** | a two-wire serial connection common in industrial meters |
| **Security 1** | protocomm's way of agreeing a key, using a pairing code |
| **Segment** | one file of up to 256 readings in the offline queue |
| **Serial log** | the text the device sends over USB to say what it is doing |
| **Server** | a program on a computer that receives the readings and keeps them |
| **SPIFFS** | the file system in flash memory that holds the offline queue |
| **Termination** | a resistor at each end of an RS-485 cable that stops echoes |
| **Test point** | a small metal pad on the board for a multimeter probe |
| **Thinning** | after the first offline hour, storing one reading every 30 seconds |
| **Unix time (ts)** | seconds since 1 January 1970. The time stamp of every reading |
| **Voltage divider** | two resistors that lower a voltage |
| **Web Bluetooth / Web Serial** | browser features that let a web page use Bluetooth or USB serial. Chrome and Edge only |
| **`.q` / `.u` segment** | readings with a known time / readings waiting for the time |
