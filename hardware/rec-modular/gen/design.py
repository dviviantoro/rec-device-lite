"""Single source of truth for the REC modular carrier board: parts, nets and what to buy.

The board holds ready-made modules (HLK-5M05 mains supply, PZEM-004T v3 meter, a TTL to RS-485 module)
and a few through-hole parts, so it can be soldered by hand.

Every component: ref -> (value, KiCad symbol, KiCad footprint, {pin number: net}).
Pins of one net are joined on the schematic and the board.
"""

R_AX = "Resistor_THT:R_Axial_DIN0207_L6.3mm_D2.5mm_P10.16mm_Horizontal"
C_DISC = "Capacitor_THT:C_Disc_D5.0mm_W2.5mm_P5.00mm"
CP5 = "Capacitor_THT:CP_Radial_D5.0mm_P2.00mm"
CP8 = "Capacitor_THT:CP_Radial_D8.0mm_P3.50mm"
TB75 = "TerminalBlock_RND:TerminalBlock_RND_205-00067_1x02_P7.50mm_Horizontal"
TB3 = "TerminalBlock:TerminalBlock_MaiXu_MX126-5.0-03P_1x03_P5.00mm"
TB4 = "TerminalBlock:TerminalBlock_MaiXu_MX126-5.0-04P_1x04_P5.00mm"
HDR2 = "Connector_PinHeader_2.54mm:PinHeader_1x02_P2.54mm_Vertical"
HDR3 = "Connector_PinHeader_2.54mm:PinHeader_1x03_P2.54mm_Vertical"
HDR22 = "Connector_PinHeader_2.54mm:PinHeader_2x02_P2.54mm_Vertical"
SKT3 = "Connector_PinSocket_2.54mm:PinSocket_1x03_P2.54mm_Vertical"
SKT4 = "Connector_PinSocket_2.54mm:PinSocket_1x04_P2.54mm_Vertical"
TPT = "TestPoint:TestPoint_THTPad_D2.0mm_Drill1.0mm"

def two(sym, v, fp, a, b):
    return (v, sym, fp, {"1": a, "2": b})

def R(v, a, b):
    return two("Device:R", v, R_AX, a, b)

PARTS = {
    # ---- mains side (dangerous voltage)
    "J1": two("Connector:Screw_Terminal_01x02", "220V AC IN", TB75, "AC_L", "AC_N"),
    "F1": two("Device:Fuse", "1A 250V slow", "Fuse:Fuseholder_Cylinder-5x20mm_Stelvio-Kontek_PTF78_Horizontal_Open", "AC_L_FUSED", "AC_L"),
    "RV1": two("Device:Varistor", "10D561K", "Varistor:RV_Disc_D12mm_W5.1mm_P7.5mm", "AC_L_FUSED", "AC_N"),
    "PS1": ("HLK-5M05", "Converter_ACDC:HLK-5M05", "Converter_ACDC:Converter_ACDC_Hi-Link_HLK-5Mxx",
            {"1": "AC_L_FUSED", "2": "AC_N", "3": "GND", "4": "+5V"}),
    "J2": two("Connector:Screw_Terminal_01x02", "220V TO PZEM", TB75, "AC_L_FUSED", "AC_N"),
    # ---- 5 V and 3.3 V
    "C1": two("Device:C_Polarized", "470uF 16V", CP8, "+5V", "GND"),
    "C2": two("Device:C", "100nF", C_DISC, "+5V", "GND"),
    "U1": ("LD1117V33", "Regulator_Linear:LD1117V33", "Package_TO_SOT_THT:TO-220-3_Vertical", {"1": "GND", "2": "+3V3", "3": "+5V"}),
    "C3": two("Device:C", "100nF", C_DISC, "+5V", "GND"),
    "C4": two("Device:C_Polarized", "10uF 16V", CP5, "+3V3", "GND"),
    "C5": two("Device:C", "100nF", C_DISC, "+3V3", "GND"),
    "D1": two("Device:LED", "green PWR", "LED_THT:LED_D3.0mm", "GND", "LED_PWR"),
    "R5": R("1k", "+5V", "LED_PWR"),
    # ---- display board
    "JP1": two("Connector_Generic:Conn_01x02", "DISPLAY 5V", HDR2, "+5V", "+5V_DISP"),
    "J3": ("TO DISPLAY", "Connector:Screw_Terminal_01x04", TB4, {"1": "+5V_DISP", "2": "GND", "3": "ESP_TX", "4": "ESP_RX"}),
    # ---- RS-485 module slot
    "M1": ("RS485 module TTL", "Connector_Generic:Conn_01x04", SKT4, {"1": "+3V3", "2": "MOD_2", "3": "MOD_3", "4": "GND"}),
    "JP3": ("TXD/RXD SWAP", "Connector_Generic:Conn_02x02_Odd_Even", HDR22, {"1": "MOD_TX", "2": "MOD_2", "3": "MOD_3", "4": "MOD_RXD"}),
    "R3": R("10k", "+3V3", "MOD_RXD"),
    "R6": R("470R", "MOD_TX", "ESP_TX"),                  # limits the current if the JP3 caps are set the wrong way
    "JP2": ("METER SELECT", "Connector_Generic:Conn_01x03", HDR3, {"1": "MOD_RXD", "2": "ESP_RX", "3": "PZEM_DIV"}),
    "M2": ("RS485 module bus", "Connector_Generic:Conn_01x03", SKT3, {"1": "BUS_A", "2": "BUS_B", "3": "BUS_SG"}),
    "J5": ("RS-485 A B SG", "Connector:Screw_Terminal_01x03", TB3, {"1": "BUS_A", "2": "BUS_B", "3": "BUS_SG"}),
    "JP4": two("Connector_Generic:Conn_01x02", "120R TERM", HDR2, "BUS_A", "TERM"),
    "R4": R("120R", "TERM", "BUS_B"),
    # ---- PZEM-004T v3, TTL side (its own header reads 5V RX TX GND)
    "J4": ("PZEM TTL", "Connector_Generic:Conn_01x04", "Connector_JST:JST_XH_B4B-XH-A_1x04_P2.50mm_Vertical",
           {"1": "+5V", "2": "ESP_TX", "3": "PZEM_TXD", "4": "GND"}),
    "R1": R("22k", "PZEM_TXD", "PZEM_DIV"),
    "R2": R("39k", "PZEM_DIV", "GND"),
}

TESTPOINTS = {"TP1": "+5V", "TP2": "+3V3", "TP3": "GND"}
for ref, net in TESTPOINTS.items():
    PARTS[ref] = (net, "Connector:TestPoint", TPT, {"1": net})
HOLES = ["H1", "H2", "H3", "H4", "H5"]
for ref in HOLES:
    PARTS[ref] = ("M3", "Mechanical:MountingHole", "MountingHole:MountingHole_3.2mm_M3", {})

MAINS_NETS = {"AC_L", "AC_L_FUSED", "AC_N"}
BUS_NETS = {"BUS_A", "BUS_B", "BUS_SG", "TERM"}

# ------------------------------------------------------------------ shopping list (Tokopedia / Shopee search words)
# (group, refs or "", qty, what to buy, search words)
BUY = [
    ("Module", "-", 1, "ESP32-3248S035C display board (capacitive touch)", "ESP32-3248S035C"),
    ("Module", "PS1", 1, "Hi-Link HLK-5M05 AC-DC 220V to 5V 1A. Buy from a seller with real Hi-Link stock", "HLK-5M05"),
    ("Module", "M1 M2", 1, "TTL to RS-485 module with AUTOMATIC flow control, 3.3 V capable; isolated type preferred", "modul TTL to RS485 auto flow control isolated"),
    ("Module", "-", 1, "PZEM-004T v3.0 with 100 A split-core CT (skip for RS-485 meters only)", "PZEM-004T V3 100A split CT"),
    ("IC", "U1", 1, "LD1117V33 / LD33V 3.3 V regulator, TO-220", "LD33V TO-220"),
    ("Protection", "F1", 1, "PCB fuse holder 5x20 mm with cover, 22.5 mm pin spacing", "fuse holder PCB 5x20 tutup"),
    ("Protection", "F1", 2, "Glass fuse 5x20 mm 1 A 250 V SLOW BLOW (one spare)", "sekring 5x20 1A 250V slow blow"),
    ("Protection", "RV1", 1, "Varistor 10D561K", "varistor 10D561K"),
    ("Connector", "J1 J2", 2, "Screw terminal 2 pole, 7.5 mm pitch, 300 V", "terminal block KF128 7.5mm 2P"),
    ("Connector", "J3", 1, "Screw terminal 4 pole, 5.0 mm pitch", "terminal block KF301 5mm 4P"),
    ("Connector", "J5", 1, "Screw terminal 3 pole, 5.0 mm pitch", "terminal block KF301 5mm 3P"),
    ("Connector", "J4", 1, "JST XH 2.54 4 pin header and a matching 4 wire cable", "konektor XH2.54 4P kabel"),
    ("Connector", "M1 M2", 1, "Female header 2.54 mm, single row (cut to 4 and 3)", "female header 2.54 1x40"),
    ("Connector", "JP1 JP2 JP3 JP4", 1, "Male header 2.54 mm and 5 jumper caps", "pin header 2.54 jumper cap"),
    ("Passive", "R1", 1, "Resistor 22k 1/4 W 1%", "resistor 22K 1/4W metal film"),
    ("Passive", "R2", 1, "Resistor 39k 1/4 W 1%", "resistor 39K 1/4W metal film"),
    ("Passive", "R3", 1, "Resistor 10k 1/4 W", "resistor 10K 1/4W"),
    ("Passive", "R4", 1, "Resistor 120 ohm 1/4 W", "resistor 120R 1/4W"),
    ("Passive", "R5", 1, "Resistor 1k 1/4 W", "resistor 1K 1/4W"),
    ("Passive", "R6", 1, "Resistor 470 ohm 1/4 W", "resistor 470R 1/4W"),
    ("Passive", "C1", 1, "Electrolytic 470 uF 16 V, 8 mm can", "elco 470uF 16V"),
    ("Passive", "C4", 1, "Electrolytic 10 uF 16 V, 5 mm can", "elco 10uF 16V"),
    ("Passive", "C2 C3 C5", 3, "Ceramic disc 100 nF, 5 mm pitch", "kapasitor keramik 100nF 104"),
    ("Passive", "D1", 1, "LED 3 mm green", "LED 3mm hijau"),
]

def nets():
    out = {}
    for ref, (_v, _s, _f, pins) in PARTS.items():
        for num, net in pins.items():
            if net:
                out.setdefault(net, []).append((ref, num))
    return out
