"""Single source of truth for the REC RS-485 interface board: parts and nets.

Every component: ref -> (value, KiCad symbol, KiCad footprint, LCSC part number, {pin number: net}).
A net of None means "deliberately not connected". Pins of one net are joined on the schematic and the board.
"""

R06 = "Resistor_SMD:R_0603_1608Metric"
C06 = "Capacitor_SMD:C_0603_1608Metric"
C08 = "Capacitor_SMD:C_0805_2012Metric"
C12 = "Capacitor_SMD:C_1206_3216Metric"
C1210 = "Capacitor_SMD:C_1210_3225Metric"
LED06 = "LED_SMD:LED_0603_1608Metric"
FB04 = "Inductor_SMD:L_0402_1005Metric"
TB2 = "TerminalBlock:TerminalBlock_MaiXu_MX126-5.0-02P_1x02_P5.00mm"
TB3 = "TerminalBlock:TerminalBlock_MaiXu_MX126-5.0-03P_1x03_P5.00mm"

def R(v, a, b, lcsc, fp=R06):
    return (v, "Device:R", fp, lcsc, {"1": a, "2": b})

def C(v, a, b, lcsc, fp=C06):
    return (v, "Device:C", fp, lcsc, {"1": a, "2": b})

PARTS = {
    # ---- 24 V input and protection
    "J1": ("24V DC", "Connector:Screw_Terminal_01x02", TB2, "C5188434", {"1": "VIN_RAW", "2": "GND"}),
    "F1": ("1.1A 60V PTC", "Device:Polyfuse", "Fuse:Fuse_2920_7451Metric", "C18198350", {"1": "VIN_RAW", "2": "VIN_FUSED"}),
    "D1": ("SMBJ36CA", "Device:D_TVS", "Diode_SMD:D_SMB", "C83326", {"1": "VIN_FUSED", "2": "GND"}),
    "D2": ("SS36", "Device:D_Schottky", "Diode_SMD:D_SMB", "C35490", {"1": "VIN", "2": "VIN_FUSED"}),
    # ---- 5 V buck regulator
    "C1": ("47uF 63V", "Device:C_Polarized", "Capacitor_SMD:CP_Elec_8x10", "C176690", {"1": "VIN", "2": "GND"}),
    "C2": C("4.7uF 100V", "VIN", "GND", "C49451356", C1210),
    "C3": C("4.7uF 100V", "VIN", "GND", "C49451356", C1210),
    "C4": C("100nF 100V", "VIN", "GND", "C113803"),
    "U1": ("LMR16030SDDA", "rec-modbus:LMR16030SDDA", "Package_SO:HSOP-8-1EP_3.9x4.9mm_P1.27mm_EP2.41x3.1mm", "C136648",
           {"1": "BOOT", "2": "VIN", "3": "VIN", "4": "RT", "5": "FB", "6": "SS", "7": "GND", "8": "SW", "9": "GND"}),
    "C5": C("100nF", "BOOT", "SW", "C14663"),
    "R1": R("49.9k", "RT", "GND", "C23184"),
    "C6": C("10nF", "SS", "GND", "C1589"),
    "D3": ("SS36", "Device:D_Schottky", "Diode_SMD:D_SMB", "C35490", {"1": "SW", "2": "GND"}),
    "L1": ("10uH 4.5A", "Device:L", "Inductor_SMD:L_Sunlord_MWSA0603S", "C132141", {"1": "SW", "2": "+5V"}),
    "R2": R("100k", "+5V", "FB", "C25803"),
    "R3": R("17.8k", "FB", "GND", "C22821"),
    "C7": C("22uF 25V", "+5V", "GND", "C12891", C12),
    "C8": C("22uF 25V", "+5V", "GND", "C12891", C12),
    "C9": C("22uF 25V", "+5V", "GND", "C12891", C12),
    "R4": R("2.2k", "+5V", "LED_PWR", "C4190"),
    "D4": ("green PWR", "Device:LED", LED06, "C12624", {"1": "GND", "2": "LED_PWR"}),
    # ---- 3.3 V
    "U2": ("AMS1117-3.3", "Regulator_Linear:AMS1117-3.3", "Package_TO_SOT_SMD:SOT-223-3_TabPin2", "C6186", {"1": "GND", "2": "+3V3", "3": "+5V"}),
    "C10": C("10uF 25V", "+5V", "GND", "C15850", C08),
    "C11": C("22uF 25V", "+3V3", "GND", "C12891", C12),
    # ---- cable to the ESP32 display board
    "J2": ("DISPLAY 5V", "Connector:Screw_Terminal_01x02", TB2, "C5188434", {"1": "+5V", "2": "GND"}),
    "J3": ("DISPLAY UART", "Connector:Screw_Terminal_01x02", TB2, "C5188434", {"1": "ESP_TX", "2": "ESP_RX"}),
    "R5": R("100R", "ESP_TX", "TXD", "C22775"),
    "R6": R("10k", "+3V3", "TXD", "C25804"),
    "R7": R("100R", "RXD", "ESP_RX", "C22775"),
    "R8": R("10k", "+3V3", "RXD", "C25804"),
    # ---- automatic transmit direction
    "U3": ("74LVC1G14", "74xGxx:74LVC1G14", "Package_TO_SOT_SMD:SOT-23-5", "C7835", {"1": None, "2": "TXD", "3": "GND", "4": "DE", "5": "+3V3"}),
    "C12": C("100nF", "+3V3", "GND", "C14663"),
    "R9": R("1k", "DE", "LED_TX", "C21190"),
    "D5": ("red TX", "Device:LED", LED06, "C2286", {"1": "GND", "2": "LED_TX"}),
    "D6": ("yel-grn RX", "Device:LED", LED06, "C2289", {"1": "LED_RX", "2": "+3V3"}),
    "R10": R("1k", "LED_RX", "RXD", "C21190"),
    # ---- isolated RS-485 transceiver with its own isolated supply
    "U4": ("ADM2587EBRWZ", "Interface_UART:ADM2587E", "Package_SO:SOIC-20W_7.5x12.8mm_P1.27mm", "C12081",
           {"1": "GND", "2": "+3V3", "3": "GND", "4": "RXD", "5": "DE", "6": "DE", "7": "GND", "8": "+3V3", "9": "GND", "10": "GND",
            "11": "GND_VISO", "12": "VISO_OUT", "13": "LINE_A", "14": "GND_VISO", "15": "LINE_B", "16": "GND_ISO",
            "17": "LINE_B", "18": "LINE_A", "19": "VISO", "20": "GND_ISO"}),
    "C13": C("100nF", "+3V3", "GND", "C14663"),
    "C14": C("10nF", "+3V3", "GND", "C1589"),
    "C15": C("100nF", "+3V3", "GND", "C14663"),
    "C16": C("10uF 25V", "+3V3", "GND", "C15850", C08),
    "C17": C("10uF 25V", "VISO_OUT", "GND_VISO", "C15850", C08),
    "C18": C("100nF", "VISO_OUT", "GND_VISO", "C14663"),
    "FB1": ("BLM15HD182", "Device:FerriteBead", FB04, "C76888", {"1": "VISO_OUT", "2": "VISO"}),
    "FB2": ("BLM15HD182", "Device:FerriteBead", FB04, "C76888", {"1": "GND_VISO", "2": "GND_ISO"}),
    "C19": C("100nF", "VISO", "GND_ISO", "C14663"),
    "C20": C("10nF", "VISO", "GND_ISO", "C1589"),
    # ---- bus side: protection, bias, termination, connector
    "R11": R("10R", "LINE_A", "RS485_A", "C17415", "Resistor_SMD:R_0805_2012Metric"),
    "R12": R("10R", "LINE_B", "RS485_B", "C17415", "Resistor_SMD:R_0805_2012Metric"),
    "D7": ("SM712", "Diode:SM712_SOT23", "Package_TO_SOT_SMD:SOT-23", "C32677", {"1": "RS485_A", "2": "RS485_B", "3": "GND_ISO"}),
    "R13": R("390R", "VISO", "RS485_A", "C23151"),
    "R14": R("390R", "RS485_B", "GND_ISO", "C23151"),
    "SW1": ("120R TERM", "Switch:SW_DIP_x01", "Button_Switch_SMD:SW_DIP_SPSTx01_Slide_6.7x4.1mm_W8.61mm_P2.54mm_LowProfile", "C5370250",
            {"1": "RS485_A", "2": "TERM"}),
    "R15": R("120R", "TERM", "RS485_B", "C17909", "Resistor_SMD:R_1206_3216Metric"),
    "J4": ("RS-485 A B SG", "Connector:Screw_Terminal_01x03", TB3, "C5188435", {"1": "RS485_A", "2": "RS485_B", "3": "GND_ISO"}),
}

TESTPOINTS = {"TP1": "VIN", "TP2": "+5V", "TP3": "+3V3", "TP4": "GND", "TP5": "DE", "TP6": "VISO", "TP7": "GND_ISO", "TP8": "RS485_A", "TP9": "RS485_B"}
for ref, net in TESTPOINTS.items():
    PARTS[ref] = (net, "Connector:TestPoint", "TestPoint:TestPoint_Pad_D1.5mm", "", {"1": net})
HOLES = ["H1", "H2", "H3", "H4"]
for ref in HOLES:
    PARTS[ref] = ("M3", "Mechanical:MountingHole", "MountingHole:MountingHole_3.2mm_M3", "", {})

ISOLATED_NETS = {"VISO_OUT", "VISO", "GND_VISO", "GND_ISO", "LINE_A", "LINE_B", "RS485_A", "RS485_B", "TERM"}

def nets():
    out = {}
    for ref, (_v, _s, _f, _l, pins) in PARTS.items():
        for num, net in pins.items():
            if net:
                out.setdefault(net, []).append((ref, num))
    return out
