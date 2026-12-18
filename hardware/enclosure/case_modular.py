"""Wall case for the modular carrier (hardware/rec-modular): display, carrier, PZEM, mains supply."""
import importlib.util
from pathlib import Path

import cadquery as cq

from common import (board_colors, LEAD, PG7, PG9, PILOT, M3_CLEAR, V, WALL, box, cyl, cut, display_reference, front_lid, fuse, rear_box,
                    step_solids, as_boxes, LID_DEPTH)

HERE = Path(__file__).resolve().parent
BOARD = HERE.parent / "rec-modular"
spec = importlib.util.spec_from_file_location("modular_place", BOARD / "gen" / "board_place.py")
P = importlib.util.module_from_spec(spec); spec.loader.exec_module(P)

NAME = "rec-modular"
LEFT, RIGHT = 10.0, 4.0                          # room beside the board (the cover's posts are on the left)
TOP, BOTTOM = 10.0, 24.0                         # room above and below (cable glands and wire bends are at the bottom)
IW, IH = LEFT + P.W + RIGHT, TOP + P.H + BOTTOM  # 114 x 184 inside
DEPTH = 57.0
SPLIT = DEPTH - LID_DEPTH
STAND = 5.0                                      # board above the back wall
BOARD_X, BOARD_Y = -IW / 2 + LEFT, IH / 2 - TOP  # case position of the board's top-left corner
BOARD_TOP = WALL + STAND + 1.6                   # component face
DISP_X, DISP_Y = 0.0, 22.0

PZEM_SPACER, PZEM_HEIGHT = 6.0, 19.0             # PZEM_HEIGHT is its overall height: MEASURE YOURS
COVER_H = 27.0                                   # inside height of the mains cover above the board
COVER_T = 1.6
COVER_X = (-1.0, 42.6)                           # board coordinates: outer faces of the left and right walls
COVER_Y = (42.6, 149.0)                          # open toward the bottom, where the cables come in
POSTS_Y = (90.0, 130.0)                          # board y of the two posts the cover screws to
POST_X = -IW / 2 + 5.0


def at(x, y):
    """board coordinates (x right, y down) -> case X, Y"""
    return BOARD_X + x, BOARD_Y - y


HOLES = [at(*P.PLACE[h][:2]) for h in ("H1", "H2", "H3", "H4", "H5")]
RESTS = [at(4.0, 146.0)]                         # bottom-left corner: a support with no screw next to the mains terminal
GLANDS = [(-38.0, PG7), (-16.0, PG9), (36.0, PG7)]   # CT wires, 220 V cable, RS-485
GLAND_Z = WALL + 13.0


def parts():
    body = rear_box(IW, IH, SPLIT, HOLES, STAND, GLANDS, GLAND_Z, RESTS)
    z_plate = BOARD_TOP + COVER_H
    posts = []
    for py in POSTS_Y:
        _, y = at(0, py)
        post = fuse(cyl(POST_X, y, WALL - 0.01, z_plate, 8.0), box(-IW / 2 - 0.01, POST_X, y - 4, y + 4, WALL - 0.01, z_plate))
        posts.append(post.cut(cyl(POST_X, y, z_plate - 6, z_plate + 1, PILOT)))
    body = fuse(body, *posts)

    return {"rear_box": body, "front_lid": front_lid(IW, IH, SPLIT, DEPTH, DISP_X, DISP_Y), "mains_cover": mains_cover()}


def mains_cover():
    """shroud over everything at 220 V: stays on when the lid is off"""
    (x0, y1), (x1, y0) = at(COVER_X[0], COVER_Y[0]), at(COVER_X[1], COVER_Y[1])
    zin, ztop = BOARD_TOP + COVER_H, BOARD_TOP + COVER_H + COVER_T
    low = BOARD_TOP + 1.0
    body = fuse(box(x0, x1, y0, y1, zin, ztop),                          # roof
                box(x0, x0 + COVER_T, y0, y1, low, ztop),                # left wall
                box(x1 - COVER_T, x1, y0, y1, low, ztop),                # right wall
                box(x0, x1, y1 - COVER_T, y1, low, ztop))                # top wall
    # openings in the right wall: the PZEM board and the supply module pass through it
    _, pz_top = at(0, P.PZEM_BAY[1] - 1.0)
    _, pz_bot = at(0, P.PZEM_BAY[3] + 1.0)
    pzem = box(x1 - COVER_T - 1, x1 + 1, pz_bot, pz_top, BOARD_TOP + PZEM_SPACER - 1.0, zin)
    _, ps_top = at(0, P.PLACE["PS1"][1] - 11.0)
    _, ps_bot = at(0, P.PLACE["PS1"][1] + 17.0)
    supply = box(x1 - COVER_T - 1, x1 + 1, ps_bot, ps_top, low - 1, BOARD_TOP + 19.5)
    tabs, screw_holes = [], []
    for py in POSTS_Y:
        _, y = at(0, py)
        tabs.append(fuse(box(POST_X, x0 + COVER_T, y - 4.5, y + 4.5, zin, ztop), cyl(POST_X, y, zin, ztop, 9.0)))
        screw_holes.append(cyl(POST_X, y, zin - 1, ztop + 1, M3_CLEAR))
    body = fuse(body, *tabs)
    body = cut(body, pzem, supply, *screw_holes)
    # warning engraved in the roof (cut into the face that prints on the bed)
    cx = (x0 + x1) / 2
    _, cy = at(0, 118.0)
    for n, word in enumerate(("BAHAYA", "220V")):
        txt = cq.Workplane("XY").workplane(offset=ztop - 0.6).center(cx, cy - n * 11).text(word, 8.5, 1.0, font="Arial", kind="bold").val()
        body = body.cut(txt)
    return body.clean()


def reference():
    """the electronics: (solid, colour) by name, plus the solids used by the fit check"""
    def place(s):                                    # KiCad export: x right, y up (negative downward), board z 0..1.6
        return s.translate(V(BOARD_X, BOARD_Y, WALL + STAND))
    real = step_solids(BOARD / "rec-modular.step", place)
    px0, py0, px1, py1 = P.PZEM_BAY
    cx, cy = at((px0 + px1) / 2, (py0 + py1) / 2)
    pz = box(cx - 37, cx + 37, cy - 15.5, cy + 15.5, BOARD_TOP + PZEM_SPACER, BOARD_TOP + PZEM_SPACER + PZEM_HEIGHT)
    spacers = [cyl(*at(x, y), BOARD_TOP, BOARD_TOP + PZEM_SPACER, 6.0) for x, y, _, _ in P.SLOTS[:4]]
    rx0, ry0, _, ry1 = P.RS485_BAY
    mx, my = at(rx0 + 3.0, (ry0 + ry1) / 2)
    mod = box(mx, mx + 52, my - 11.5, my + 11.5, BOARD_TOP + 8.5, BOARD_TOP + 15.0)    # plugged into the socket
    shown = {f"carrier {n}": (s, c) for n, (s, c) in enumerate(zip(real, board_colors(real)))}
    shown["PZEM-004T"] = (pz, (0.15, 0.3, 0.7))
    shown["RS-485 module"] = (mod, (0.55, 0.1, 0.1))
    shown.update({f"spacer {n}": (s, (0.9, 0.9, 0.9)) for n, s in enumerate(spacers)})
    shown.update(display_reference(DEPTH, DISP_X, DISP_Y))
    solids = dict(zip((f"carrier {n}" for n in range(len(real))), as_boxes(real, WALL + STAND - LEAD)))
    solids.update({k: v[0] for k, v in shown.items() if not k.startswith("carrier ")})
    return shown, solids
