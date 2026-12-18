"""Wall case for the 24 V interface board rev A (hardware/rec-modbus) with the display."""
import importlib.util
from pathlib import Path

from common import board_colors, LEAD, PG7, V, WALL, display_reference, front_lid, rear_box, step_solids, as_boxes, LID_DEPTH

HERE = Path(__file__).resolve().parent
BOARD = HERE.parent / "rec-modbus"
spec = importlib.util.spec_from_file_location("modbus_place", BOARD / "gen" / "board_place.py")
P = importlib.util.module_from_spec(spec); spec.loader.exec_module(P)

NAME = "rec-modbus"
# The 96 x 64 mm board stands upright, turned a quarter turn clockwise: J4 (meter) at the bottom,
# J1 (24 V) at the top, J2 and J3 (display) on the left.
BW, BH = P.H, P.W                                # 64 x 96 as mounted
LEFT, RIGHT = 14.0, 8.0
TOP, BOTTOM = 16.0, 26.0
IW, IH = LEFT + BW + RIGHT, TOP + BH + BOTTOM    # 86 x 138 inside
DEPTH = 42.0
SPLIT = DEPTH - LID_DEPTH
STAND = 5.0
BOARD_X, BOARD_Y = -IW / 2 + LEFT, IH / 2 - TOP  # case position of the mounted board's top-left corner
DISP_X, DISP_Y = 0.0, 0.0
GLANDS = [(-16.0, PG7), (14.0, PG7)]             # 24 V, meter bus
GLAND_Z = WALL + 11.0


def at(x, y):
    """board coordinates of rec-modbus/gen (x right, y down) -> case X, Y after the quarter turn"""
    return BOARD_X + (P.H - y), BOARD_Y - x


HOLES = [at(*P.PLACE[h][:2]) for h in ("H1", "H2", "H3", "H4")]


def parts():
    return {"rear_box": rear_box(IW, IH, SPLIT, HOLES, STAND, GLANDS, GLAND_Z),
            "front_lid": front_lid(IW, IH, SPLIT, DEPTH, DISP_X, DISP_Y)}


def reference():
    def place(s):
        # KiCad export keeps page coordinates: the board spans x 100..196, y -124..-60
        s = s.translate(V(-P.OX, P.OY, 0))                   # board's top-left corner to the origin
        s = s.rotate(V(0, 0, 0), V(0, 0, 1), -90)            # quarter turn clockwise
        return s.translate(V(BOARD_X + P.H, BOARD_Y, WALL + STAND))
    real = step_solids(BOARD / "rec-modbus.step", place)
    shown = {f"board {n}": (s, c) for n, (s, c) in enumerate(zip(real, board_colors(real)))}
    shown.update(display_reference(DEPTH, DISP_X, DISP_Y))
    solids = dict(zip((f"board {n}" for n in range(len(real))), as_boxes(real, WALL + STAND - LEAD)))
    solids.update({k: v[0] for k, v in shown.items() if not k.startswith("board ")})
    return shown, solids
