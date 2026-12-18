"""Placement for the 100 x 150 mm carrier. mm from the board's top-left corner, seen from the parts side. (x, y, rotation).

Zones:  mains = x < 44 and y > 42 (lower left).  Everything else is low voltage.
"""
W, H = 100.0, 150.0
OX, OY = 100.0, 40.0                     # board origin on the KiCad page
MAINS_X, MAINS_Y = 44.0, 42.0            # low-voltage copper stays out of x < MAINS_X, y > MAINS_Y
CORNER_R = 3.0

# areas reserved for modules that sit above the board: (x1, y1, x2, y2)
PZEM_BAY = (5.0, 44.5, 81.0, 77.5)       # PZEM-004T v3, about 74 x 31 mm; mains end to the left
RS485_BAY = (6.0, 8.0, 64.0, 36.0)       # TTL to RS-485 module, up to 56 x 26 mm

# unplated slots: (x, y, length, width). PZEM: M3 nylon screws or zip ties. RS-485: zip ties.
SLOTS = [(10.5, 49.5, 5.2, 3.2), (75.5, 49.5, 5.2, 3.2), (10.5, 72.5, 5.2, 3.2), (75.5, 72.5, 5.2, 3.2),
         (24.0, 6.5, 3.6, 1.8), (48.0, 6.5, 3.6, 1.8), (24.0, 38.5, 3.6, 1.8), (48.0, 38.5, 3.6, 1.8)]

PLACE = {
    # mains
    "J1": (14.0, 141.0, 0), "F1": (8.0, 96.0, 270), "RV1": (17.0, 127.0, 0), "PS1": (20.0, 106.0, 0), "J2": (21.5, 86.0, 180),
    # supply rails
    "C1": (64.0, 111.0, 0), "C2": (63.0, 121.0, 0),
    "U1": (72.0, 33.0, 0), "C3": (83.0, 28.0, 270), "C4": (72.0, 39.0, 0), "C5": (79.0, 39.0, 0),
    "D1": (91.0, 39.0, 0), "R5": (94.0, 19.0, 270),
    # display
    "JP1": (56.0, 130.0, 90), "J3": (56.0, 142.0, 0),
    # RS-485
    "M1": (10.0, 17.0, 0), "M2": (68.0, 17.0, 0),
    "JP3": (74.0, 10.0, 0), "R3": (80.0, 10.0, 0), "R6": (80, 15, 0), "JP2": (73.0, 21.0, 90),
    "J5": (79.0, 142.0, 0), "JP4": (84.0, 126.0, 90), "R4": (80.0, 132.0, 0),
    # PZEM TTL
    "J4": (89.0, 54.0, 270), "R1": (88.0, 68.0, 270), "R2": (94.0, 68.0, 270),
    # test points
    "TP1": (60.0, 100.0, 0), "TP2": (90.0, 46.0, 0), "TP3": (75.0, 100.0, 0),
    # mounting holes
    "H1": (4.0, 4.0, 0), "H2": (W - 4.0, 4.0, 0), "H3": (4.0, 40.0, 0), "H4": (W - 4.0, H - 4.0, 0), "H5": (46.0, H - 4.0, 0),
}
