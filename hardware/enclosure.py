"""
Κουτί για τα ηλεκτρονικά της πόρτας: διάτρητη πλακέτα 50x70 mm (ESP32, buck, A4988, πυκνωτής)
python enclosure.py  -> stl/enclosure_box.stl, stl/enclosure_lid.stl
Όλες οι διαστάσεις σε mm.
"""
import os, numpy as np, trimesh
from trimesh.creation import box as tbox, cylinder as tcyl

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "stl")

# ---------------- ΠΑΡΑΜΕΤΡΟΙ ----------------
PCB_X, PCB_Y   = 70.0, 50.0    # πλακέτα
PCB_HOLE_INSET = 2.5           # κέντρο τρύπας πλακέτας από την άκρη (απόσταση τρυπών ≈ 45 x 65 mm)
PCB_HOLE_D     = 2.9           # βίδα M3 που βιδώνει στο πλαστικό
MARGIN         = 7.0           # κενό πλακέτας - τοιχώματος
WALL, FLOOR    = 2.5, 2.5
STANDOFF_H     = 6.0           # ύψος πλακέτας από τον πάτο
INNER_H        = 38.0          # εσωτερικό ύψος (ESP32 σε θηλυκές κεφαλές ≈ 25 mm πάνω από την πλακέτα)
LID_T          = 2.5
LID_SCREW_D    = 2.9           # βίδες καπακιού M3 που βιδώνουν στο πλαστικό
LID_CLEAR_D    = 3.6

JACK_BODY_D    = 11.0          # θηλυκός 5.5x2.1: διάμετρος στρογγυλού μέρους
JACK_ROUND_L   = 13.0          # μήκος σέλας κάτω από το στρογγυλό μέρος
JACK_SQ        = 14.0          # πλάτος/ύψος του τετράγωνου σώματος με το κλέμα
JACK_SQ_L      = 16.0          # μήκος θήκης για το τετράγωνο σώμα
JACK_HOLE_D    = 11.6          # τρύπα στο τοίχωμα για το στόμιο του αντάπτορα
BAY            = 32.0          # επιπλέον χώρος στο κάτω μέρος του κουτιού για τον αντάπτορα
GLAND_D        = 12.5          # στυπιοθλίπτης PG7 για το καλώδιο του μοτέρ
SMA_D          = 6.5           # βύσμα κεραίας SMA (καλώδιο U.FL -> SMA)
EAR_HOLE_D     = 4.5           # αυτιά για βίδες στον τοίχο
# ---------------------------------------------

IX, IY = PCB_X + 2 * MARGIN + BAY, PCB_Y + 2 * MARGIN
OX, OY = IX + 2 * WALL, IY + 2 * WALL
OZ = FLOOR + INNER_H
B = lambda op, a, b: getattr(trimesh.boolean, op)([a, b], engine="manifold")


def at(m, x, y, z):
    m = m.copy(); m.apply_translation([x, y, z]); return m


def cyl(d, h, axis="z"):
    c = tcyl(radius=d / 2, height=h, sections=48)
    if axis == "x": c.apply_transform(trimesh.transformations.rotation_matrix(np.pi / 2, [0, 1, 0]))
    if axis == "y": c.apply_transform(trimesh.transformations.rotation_matrix(np.pi / 2, [1, 0, 0]))
    return c


def make_box():
    shell = at(tbox([OX, OY, OZ]), OX / 2, OY / 2, OZ / 2)
    cavity = at(tbox([IX, IY, INNER_H + 1]), OX / 2, OY / 2, FLOOR + (INNER_H + 1) / 2)
    part = B("difference", shell, cavity)

    # κολόνες πλακέτας
    x0, y0 = WALL + BAY + MARGIN, WALL + MARGIN
    for hx in (PCB_HOLE_INSET, PCB_X - PCB_HOLE_INSET):
        for hy in (PCB_HOLE_INSET, PCB_Y - PCB_HOLE_INSET):
            post = at(cyl(7.0, STANDOFF_H), x0 + hx, y0 + hy, FLOOR + STANDOFF_H / 2 - 0.01)
            part = B("union", part, post)
            part = B("difference", part, at(cyl(PCB_HOLE_D, STANDOFF_H + 1), x0 + hx, y0 + hy, FLOOR + STANDOFF_H / 2 + 0.5))

    # κολόνες για τις βίδες του καπακιού, στις 4 γωνίες
    for cx in (WALL + 3.5, OX - WALL - 3.5):
        for cy in (WALL + 3.5, OY - WALL - 3.5):
            boss = at(cyl(7.0, INNER_H), cx, cy, FLOOR + INNER_H / 2)
            corner = at(tbox([3.5, 3.5, INNER_H]), cx + (-1.75 if cx < OX / 2 else 1.75),
                        cy + (-1.75 if cy < OY / 2 else 1.75), FLOOR + INNER_H / 2)
            part = B("union", part, B("union", boss, corner))
            part = B("difference", part, at(cyl(LID_SCREW_D, 14), cx, cy, OZ - 7 + 0.01))

    # κάτω πλευρά (x = 0): στόμιο του αντάπτορα DC + στυπιοθλίπτης PG7 για το καλώδιο του μοτέρ
    # (ανοίγματα από κάτω, δεν μπαίνει νερό). Η πλακέ κεραία κολλάει μέσα στο καπάκι.
    jy, jz = OY * 0.30, FLOOR + 4.5 + JACK_SQ / 2       # άξονας αντάπτορα
    part = B("difference", part, at(cyl(JACK_HOLE_D, WALL * 3, "x"), WALL / 2, jy, jz))
    part = B("difference", part, at(cyl(GLAND_D, WALL * 3, "x"), WALL / 2, OY * 0.72, FLOOR + 14))

    # Βάση αντάπτορα: κοντή σέλα για το στρογγυλό μέρος + θήκη για το τετράγωνο σώμα,
    # με ένα τούνελ για δεματικό (tie-wrap έως 4 mm) κάτω από το καθένα
    PAD = 4.5                                           # ύψος κάτω από το τετράγωνο σώμα
    sq_bottom = jz - JACK_SQ / 2
    # σέλα
    L1 = JACK_ROUND_L
    saddle = at(tbox([L1, 18, jz - FLOOR]), WALL + L1 / 2, jy, FLOOR + (jz - FLOOR) / 2 - 0.01)
    saddle = B("difference", saddle, at(cyl(JACK_BODY_D + 0.6, L1 + 2, "x"), WALL + L1 / 2, jy, jz))
    saddle = B("difference", saddle, at(tbox([4.5, 30, 2.4]), WALL + L1 / 2, jy, FLOOR + 2.0))
    part = B("union", part, saddle)
    # θήκη τετράγωνου σώματος: βάση + δύο πλαϊνά τοιχώματα-οδηγοί
    x2 = WALL + L1 + 4 + JACK_SQ_L / 2                  # 4 mm κενό για το κωνικό κομμάτι
    pad = at(tbox([JACK_SQ_L, JACK_SQ + 4.6, sq_bottom - FLOOR]), x2, jy, FLOOR + (sq_bottom - FLOOR) / 2 - 0.01)
    for sy in (-1, 1):
        rail = at(tbox([JACK_SQ_L, 2.0, jz - FLOOR]), x2, jy + sy * (JACK_SQ / 2 + 0.3 + 1.0), FLOOR + (jz - FLOOR) / 2 - 0.01)
        pad = B("union", pad, rail)
    pad = B("difference", pad, at(tbox([4.5, 30, 2.4]), x2, jy, FLOOR + 2.0))
    part = B("union", part, pad)

    # αυτιά στήριξης στον τοίχο (στον πάτο, πάνω και κάτω)
    for ex in (-8.0, OX + 8.0):
        ear = at(tbox([16, 22, 4]), ex + (4 if ex < 0 else -4), OY / 2, 2)
        part = B("union", part, ear)
        part = B("difference", part, at(cyl(EAR_HOLE_D, 10), ex, OY / 2, 2))
    return part


def make_lid():
    plate = at(tbox([OX, OY, LID_T]), OX / 2, OY / 2, LID_T / 2)
    clr = 0.4
    lip = at(tbox([IX - 2 * clr, IY - 2 * clr, 3]), OX / 2, OY / 2, LID_T + 1.5)
    lip_in = at(tbox([IX - 2 * clr - 3, IY - 2 * clr - 3, 4]), OX / 2, OY / 2, LID_T + 1.5)
    lid = B("union", plate, B("difference", lip, lip_in))
    for cx in (WALL + 3.5, OX - WALL - 3.5):
        for cy in (WALL + 3.5, OY - WALL - 3.5):
            # κόβουμε το χείλος γύρω από τις κολόνες και ανοίγουμε τρύπες με φρεζάρισμα
            lid = B("difference", lid, at(cyl(8.0, 4), cx, cy, LID_T + 2 + 0.01))
            lid = B("difference", lid, at(cyl(LID_CLEAR_D, 10), cx, cy, 0))
            cs = trimesh.creation.cone(radius=3.2, height=3.2, sections=48)
            lid = B("difference", lid, at(cs, cx, cy, -0.6))
    return lid


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    bx, ld = make_box(), make_lid()
    bx.export(os.path.join(OUT, "enclosure_box.stl"))
    ld.export(os.path.join(OUT, "enclosure_lid.stl"))
    print("box", bx.is_watertight, np.round(bx.extents, 1), " lid", ld.is_watertight, np.round(ld.extents, 1))
    print(f"inner {IX:.0f} x {IY:.0f} x {INNER_H:.0f} mm, outer {OX:.0f} x {OY:.0f} x {OZ + LID_T:.0f} mm (με καπάκι)")
