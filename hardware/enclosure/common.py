"""Shared parts of the two wall cases: the display board, the shell (rear box + front lid), checks.

Case coordinates, mm:  X to the right as you face the screen, Y up, Z from the wall (0) toward you.
"""
import cadquery as cq

V = cq.Vector

# ------------------------------------------------------------------ ESP32-3248S035, held upright with the USB socket at the BOTTOM
# Outline, holes and glass length: the maker's drawing (Jingcai/Guition spec sheet "3.5 Inch ESP32-3248S035R/C", pages 4 and 6).
DISP_W, DISP_H, DISP_T = 54.9, 101.5, 1.6
DISP_HOLE_DX, DISP_HOLE_DY = 47.9, 94.5          # M3 holes, 3.5 mm in from each edge
GLASS_W, GLASS_H = 54.9, 85.5
ACTIVE_W, ACTIVE_H = 48.96, 73.44
# NOT in the maker's drawing. Taken from ra3vld/esp32-cases (CC BY 4.0 project notes); MEASURE YOUR UNIT.
GLASS_T = 4.5                                    # glass front to the PCB's front face
ACTIVE_DY = 2.0                                  # picture centre above the board centre
BACK_DEPTH = 7.9                                 # tallest part behind the PCB
LED_X, LED_Y = -15.45, 47.25                     # RGB LED, from the board centre

# ------------------------------------------------------------------ printing and hardware
WALL, FRONT = 2.5, 2.5                           # side/back walls, front face
CORNER = 6.0
FIT = 0.25                                       # gap between mating printed parts
PILOT = 4.0                                      # hole for an M3 x 4 mm brass heat-set insert (outer diameter about 4.6)
M3_CLEAR, M3_HEAD = 3.4, 6.4
BOSS = 8.0                                       # corner boss that the lid screws into
LEAD = 3.0                                       # longest wire lead left under a circuit board after trimming
LID_DEPTH = 12.0
LIP_T, LIP_H = 1.6, 2.5
PG7, PG9 = 12.6, 15.4                            # panel hole for the cable gland


def box(x0, x1, y0, y1, z0, z1):
    return cq.Solid.makeBox(x1 - x0, y1 - y0, z1 - z0, V(x0, y0, z0))


def cyl(x, y, z0, z1, d):
    return cq.Solid.makeCylinder(d / 2, z1 - z0, V(x, y, z0), V(0, 0, 1))


def rrect(w, h, r, z0, z1, cx=0.0, cy=0.0):
    return cq.Workplane("XY").box(w, h, z1 - z0, centered=(True, True, False)).edges("|Z").fillet(r).val().translate(V(cx, cy, z0))


def fuse(*solids):
    out = solids[0]
    for s in solids[1:]:
        out = out.fuse(s)
    return out.clean()


def cut(solid, *tools):
    for t in tools:
        solid = solid.cut(t)
    return solid


def corners(iw, ih):
    return [(sx * (iw / 2 - BOSS / 2), sy * (ih / 2 - BOSS / 2), sx, sy) for sx in (-1, 1) for sy in (-1, 1)]


def corner_post(x, y, sx, sy, iw, ih, z0, z1):
    """round boss joined to both walls of its corner"""
    web = box(min(x, sx * iw / 2), max(x, sx * iw / 2), min(y, sy * ih / 2), max(y, sy * ih / 2), z0, z1)
    return cyl(x, y, z0, z1, BOSS).fuse(web)


def rear_box(iw, ih, split, board_holes, stand, glands, gland_z, rests=()):
    """the half that is screwed to the wall and holds the circuit board"""
    ow, oh = iw + 2 * WALL, ih + 2 * WALL
    body = rrect(ow, oh, CORNER, 0, split).cut(rrect(iw, ih, CORNER - WALL, WALL, split + 1))
    add = [corner_post(x, y, sx, sy, iw, ih, WALL - 0.01, split) for x, y, sx, sy in corners(iw, ih)]
    add += [cyl(x, y, WALL - 0.01, WALL + stand, 7.5) for x, y in board_holes]
    add += [cyl(x, y, WALL - 0.01, WALL + stand, 6.0) for x, y in rests]
    for ex in (-1, 1):                                                   # four mounting ears, outside the box
        for ey in (-1, 1):
            cy = ey * (oh / 2 - 22)
            x_in, x_out = ex * (ow / 2 - 0.5), ex * (ow / 2 + 12)
            ear = box(min(x_in, x_out), max(x_in, x_out), cy - 7, cy + 7, 0, 4)
            slot_x = ex * (ow / 2 + 6)
            ear = cut(ear, box(slot_x - 2.3, slot_x + 2.3, cy - 2, cy + 2, -1, 6), cyl(slot_x, cy - 2, -1, 6, 4.6), cyl(slot_x, cy + 2, -1, 6, 4.6))
            add.append(ear)
    body = fuse(body, *add)
    holes = [cyl(x, y, split - 6.0, split + 1, PILOT) for x, y, _, _ in corners(iw, ih)]
    holes += [cyl(x, y, WALL + stand - 4.5, WALL + stand + 1, PILOT) for x, y in board_holes]
    holes += [cq.Solid.makeCylinder(d / 2, WALL + 4, V(x, -oh / 2 - 2, gland_z), V(0, 1, 0)) for x, d in glands]
    return cut(body, *holes).clean()


def front_lid(iw, ih, split, depth, disp_x, disp_y):
    """the half that carries the display; four screws from the front hold it on"""
    ow, oh = iw + 2 * WALL, ih + 2 * WALL
    body = rrect(ow, oh, CORNER, split, depth).cut(rrect(iw, ih, CORNER - WALL, split - 1, depth - FRONT))
    posts = [corner_post(x, y, sx, sy, iw, ih, split, depth - FRONT + 0.01) for x, y, sx, sy in corners(iw, ih)]

    # lip that slides inside the rear box, notched where the rear box has its corner bosses
    o, i = iw - 2 * FIT, iw - 2 * (FIT + LIP_T)
    oh_, ih_ = ih - 2 * FIT, ih - 2 * (FIT + LIP_T)
    lip = rrect(o, oh_, CORNER - WALL, split - LIP_H, split).cut(rrect(i, ih_, 1.0, split - LIP_H - 1, split + 1))
    ledge = rrect(iw + 0.02, ih + 0.02, CORNER - WALL, split, split + 1.5).cut(rrect(i, ih_, 1.0, split - 1, split + 2))
    notch = BOSS + 2 * FIT + 0.5
    for _, _, sx, sy in corners(iw, ih):
        lip = lip.cut(box(min(sx * (iw / 2 - notch), sx * iw / 2), max(sx * (iw / 2 - notch), sx * iw / 2),
                          min(sy * (ih / 2 - notch), sy * ih / 2), max(sy * (ih / 2 - notch), sy * ih / 2), split - LIP_H - 1, split))

    zf = depth - FRONT                                                   # inner face of the front wall
    bosses = [cyl(disp_x + sx * DISP_HOLE_DX / 2, disp_y + sy * DISP_HOLE_DY / 2, zf - GLASS_T, zf + 0.01, 6.5) for sx in (-1, 1) for sy in (-1, 1)]
    tube = cyl(disp_x + LED_X, disp_y + LED_Y, zf - 2.5, zf + 0.01, 5.2)
    body = fuse(body, ledge, lip, tube, *posts, *bosses)

    # screen window with a bevelled edge, a little larger than the picture
    wx, wy, ww, wh = disp_x, disp_y + ACTIVE_DY, ACTIVE_W + 1.2, ACTIVE_H + 1.6
    window = (cq.Workplane("XY").workplane(offset=zf - 0.01).center(wx, wy).rect(ww, wh)
              .workplane(offset=FRONT + 0.02).rect(ww + 3.0, wh + 3.0).loft(ruled=True).val())
    holes = [window, cyl(disp_x + LED_X, disp_y + LED_Y, zf - 3, depth + 1, 3.0)]
    for sx in (-1, 1):
        for sy in (-1, 1):                                               # inserts for the display screws
            holes.append(cyl(disp_x + sx * DISP_HOLE_DX / 2, disp_y + sy * DISP_HOLE_DY / 2, zf - GLASS_T - 1, zf + 0.5, PILOT))
    for x, y, _, _ in corners(iw, ih):                                   # lid screws: M3 x 8 in a deep counterbore
        holes += [cyl(x, y, split - 1, depth + 1, M3_CLEAR), cyl(x, y, split + 4.0, depth + 1, M3_HEAD)]
    return cut(body, *holes).clean()


def display_reference(depth, disp_x, disp_y):
    """simple solids standing in for the display board, for the fit check and the pictures"""
    zf = depth - FRONT
    z_front, z_back = zf - GLASS_T, zf - GLASS_T - DISP_T                # PCB front and back faces
    glass = box(disp_x - GLASS_W / 2, disp_x + GLASS_W / 2, disp_y - GLASS_H / 2, disp_y + GLASS_H / 2, z_front, zf)
    screen = box(disp_x - ACTIVE_W / 2, disp_x + ACTIVE_W / 2, disp_y + ACTIVE_DY - ACTIVE_H / 2, disp_y + ACTIVE_DY + ACTIVE_H / 2, zf, zf + 0.05)
    pcb = rrect(DISP_W, DISP_H, 3.5, z_back, z_front, disp_x, disp_y)
    for sx in (-1, 1):
        for sy in (-1, 1):
            pcb = pcb.cut(cyl(disp_x + sx * DISP_HOLE_DX / 2, disp_y + sy * DISP_HOLE_DY / 2, z_back - 1, z_front + 1, 3.2))
    back = box(disp_x - 21, disp_x + 21, disp_y - 43, disp_y + 49, z_back - BACK_DEPTH, z_back)
    usb = box(disp_x - 14.5, disp_x - 6.0, disp_y - DISP_H / 2 - 0.8, disp_y - DISP_H / 2 + 5, z_back - 3.2, z_back)
    screws = [cyl(disp_x + sx * DISP_HOLE_DX / 2, disp_y + sy * DISP_HOLE_DY / 2, z_back - 2, z_back, 5.5) for sx in (-1, 1) for sy in (-1, 1)]
    return {"display glass": (glass, (0.08, 0.08, 0.1)), "display picture": (screen, (0.1, 0.45, 0.8)),
            "display pcb": (pcb, (0.85, 0.65, 0.1)), "display parts": (back, (0.3, 0.3, 0.32)),
            "display usb": (usb, (0.75, 0.75, 0.78)), **{f"display screw {n}": (s, (0.7, 0.7, 0.72)) for n, s in enumerate(screws)}}


def step_solids(path, place):
    """the solids of a KiCad STEP export, each moved by place()"""
    solids = cq.importers.importStep(str(path)).solids().vals()
    if not solids:
        raise SystemExit(f"no solids in {path}")
    return [place(s) for s in solids]


def as_boxes(solids, floor):
    """bounding boxes: a quick and slightly pessimistic stand-in for the fit check.

    Nothing is counted below `floor`: some KiCad models have full-length leads, and leads are trimmed after soldering.
    """
    out = []
    for s in solids:
        b = s.BoundingBox()
        z0 = max(b.zmin, floor)
        out.append(box(b.xmin, b.xmax, b.ymin, b.ymax, z0, b.zmax) if min(b.xlen, b.ylen, b.zmax - z0) > 1e-3 else s)
    return out


def board_colors(solids):
    """the circuit board (widest solid) green, a supply module dark, other parts light"""
    board = max(range(len(solids)), key=lambda n: solids[n].BoundingBox().xlen * solids[n].BoundingBox().ylen)
    out = []
    for n, s in enumerate(solids):
        b = s.BoundingBox()
        module = min(b.xlen, b.ylen) > 18 and b.zlen > 12
        out.append((0.05, 0.35, 0.18) if n == board else (0.16, 0.16, 0.18) if module else (0.75, 0.72, 0.6))
    return out


def overlap(a, b):
    """volume shared by two solids, mm3"""
    ba, bb = a.BoundingBox(), b.BoundingBox()
    if ba.xmax <= bb.xmin or bb.xmax <= ba.xmin or ba.ymax <= bb.ymin or bb.ymax <= ba.ymin or ba.zmax <= bb.zmin or bb.zmax <= ba.zmin:
        return 0.0
    return sum(s.Volume() for s in a.intersect(b).Solids())
