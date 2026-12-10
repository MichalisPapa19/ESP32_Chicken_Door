"""
Τύμπανο (καρούλι) για τη ντίζα ποδηλάτου - μπαίνει στον άξονα του NEMA17.
Λείο τύμπανο με φλάντζες.
python winch_drum.py  ->  stl/winch_drum.stl
Όλες οι διαστάσεις σε mm.
"""
import math, os
import numpy as np
import trimesh
from shapely.geometry import Point, box

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "stl")

# ---------------- ΠΑΡΑΜΕΤΡΟΙ ----------------
CABLE_D    = 1.5     # ντίζα ποδηλάτου: φρένου ≈ 1.5-1.6, ταχυτήτων ≈ 1.2
DRUM_D     = 18.0    # διάμετρος τυμπάνου
DRUM_L     = 16.7    # μήκος τυμπάνου ανάμεσα στις φλάντζες
FLANGE_D   = 32.0    # φλάντζες (να μη φεύγει το σύρμα)
FLANGE_T   = 2.5
BORE_D     = 5.3     # άξονας NEMA17 5 mm (το 5.5 έπαιζε)
BORE_FLAT  = 2.2     # επίπεδη έδρα (D). None για στρογγυλό άξονα
HUB_D      = 16.0
HUB_L      = 7.0     # πλήμνη με βίδα M3 (από την πλευρά του μοτέρ)
GRUB_D     = 2.8
ANCHOR_D   = 2.2     # τρύπα στη φλάντζα: περνά η ντίζα, το κεφαλάκι (μπίλια) μένει από πίσω
NIPPLE_D   = 7.5     # θήκη για το κεφαλάκι της ντίζας (φρένου ≈ 6-7 mm, ταχυτήτων ≈ 4-5 mm)
# ---------------------------------------------

R = DRUM_D / 2
anchor_r = R + CABLE_D / 2           # η τρύπα δεσίματος ακριβώς στην επιφάνεια του τυμπάνου
EFFECTIVE_D = DRUM_D + CABLE_D       # διάμετρος στο κέντρο του σύρματος (1η στρώση)


def B(op, a, b):
    return getattr(trimesh.boolean, op)([a, b], engine="manifold")


def cyl(d, h, z0=0.0, sections=96):
    c = trimesh.creation.cylinder(radius=d / 2, height=h, sections=sections)
    c.apply_translation([0, 0, z0 + h / 2])
    return c


def make_drum():
    # Άξονας κατά Z. Από κάτω: πλήμνη (προς το μοτέρ), φλάντζα, τύμπανο, φλάντζα.
    z_f1 = HUB_L
    z_drum = z_f1 + FLANGE_T
    z_f2 = z_drum + DRUM_L
    total = z_f2 + FLANGE_T

    body = cyl(HUB_D, HUB_L)
    body = B("union", body, cyl(FLANGE_D, FLANGE_T, z_f1 - 0.01))
    body = B("union", body, cyl(DRUM_D, DRUM_L + 0.02, z_drum - 0.01))
    body = B("union", body, cyl(FLANGE_D, FLANGE_T, z_f2))

    # τρύπα δεσίματος στη φλάντζα, πάνω στην επιφάνεια του τυμπάνου
    a0 = 0.0
    hole = cyl(ANCHOR_D, FLANGE_T + 4, z_f1 - 1, sections=24)
    hole.apply_translation([anchor_r * math.cos(a0), anchor_r * math.sin(a0), 0])
    body = B("difference", body, hole)
    # θήκη για το κεφαλάκι της ντίζας, μέσα στην πλήμνη, ακριβώς πίσω από την τρύπα
    pocket = cyl(NIPPLE_D, HUB_L + 0.5, -0.5, sections=32)
    pocket.apply_translation([anchor_r * math.cos(a0), anchor_r * math.sin(a0), 0])
    body = B("difference", body, pocket)

    # οπή άξονα με επίπεδη έδρα (D)
    bore2d = Point(0, 0).buffer(BORE_D / 2, 64)
    if BORE_FLAT is not None:
        bore2d = bore2d.difference(box(-5, BORE_FLAT, 5, 5))
    bore = trimesh.creation.extrude_polygon(bore2d, total + 2)
    bore.apply_translation([0, 0, -1])
    body = B("difference", body, bore)

    # βίδα M3 στην πλήμνη, πάνω στην επίπεδη έδρα
    g = trimesh.creation.cylinder(radius=GRUB_D / 2, height=HUB_D, sections=32)
    g.apply_transform(trimesh.transformations.rotation_matrix(-math.pi / 2, [1, 0, 0]))
    g.apply_translation([0, HUB_D / 4, HUB_L / 2])
    body = B("difference", body, g)
    return body, total


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    drum, total = make_drum()
    drum.export(os.path.join(OUT, "winch_drum.stl"))
    mm_per_rev = math.pi * EFFECTIVE_D
    print(f"watertight={drum.is_watertight} extents={np.round(drum.extents, 1)}")
    print(f"ενεργή διάμετρος {EFFECTIVE_D:.2f} mm -> {mm_per_rev:.2f} mm ανά στροφή")
    print(f"250 mm διαδρομή = {250 / mm_per_rev:.1f} στροφές = {250 / mm_per_rev * CABLE_D:.1f} mm πλάτος τυλίγματος (χωρούν {DRUM_L:.1f})")
