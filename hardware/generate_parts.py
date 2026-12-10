"""
Πόρτα κοτέτσι - παραμετρική γεννήτρια STL (γρανάζι, κρεμαγιέρα, βάση μοτέρ)
Απαιτεί:  pip install trimesh shapely manifold3d mapbox_earcut
Τρέξιμο:  python generate_parts.py      -> γράφει τα STL στον φάκελο stl/

Όλες οι διαστάσεις σε mm. Άλλαξε τις παραμέτρους παρακάτω και ξανατρέξε.
"""
import math, os
import numpy as np
import trimesh
from shapely.geometry import Polygon, Point, box
from shapely.ops import unary_union
from shapely import affinity

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "stl")
os.makedirs(OUT, exist_ok=True)

# ---------------- ΠΑΡΑΜΕΤΡΟΙ ----------------
M        = 1.0     # module οδόντωσης
ALPHA    = 20.0    # γωνία πίεσης (μοίρες)
Z        = 12      # δόντια γραναζιού (μικρό = λιγότερη ροπή στο μοτέρ)
XSHIFT   = 0.30    # μετατόπιση προφίλ (αποφεύγει το υπόσκαμμα στα 12 δόντια)
BACKLASH = 0.15    # τζόγος (αφαιρείται από το πάχος δοντιού της κρεμαγιέρας)

GEAR_FACE   = 12.0   # πλάτος δοντιών γραναζιού
HUB_D       = 16.0   # διάμετρος πλήμνης
HUB_L       = 8.0    # μήκος πλήμνης
BORE_D      = 5.5    # άξονας NEMA17 = 5 mm (+0.5 ανοχή, σφίγγει η βίδα M3)
BORE_FLAT   = 2.35   # απόσταση επίπεδης έδρας (D) από κέντρο. Βάλε None για στρογγυλό άξονα
GRUB_D      = 2.9    # οπή για βίδα M3 (βιδώνει στο πλαστικό) πάνω στην έδρα D

RACK_TEETH   = 48    # δόντια ανά κομμάτι (48 x 3.1416 = 150.8 mm -> χωράει σε κάθε πλατφόρμα)
RACK_FACE    = 10.0  # πλάτος δοντιών κρεμαγιέρας
RACK_BELOW   = 2.0   # υλικό κάτω από τη ρίζα των δοντιών (πάνω από το φλάντζι)
FLANGE_W     = 26.0  # συνολικό πλάτος βάσης (φλάντζι με τρύπες)
FLANGE_T     = 4.0   # πάχος φλαντζιού
RACK_HOLE_D  = 3.6   # τρύπες για βίδες M3 / ξυλόβιδες 3.5
RACK_HOLE_STEP = 30.0

NEMA_HOLE_SPACING = 31.0
NEMA_BOSS_D       = 23.0
YC        = 32.0   # απόσταση άξονα μοτέρ από την επιφάνεια στήριξης (τοίχο)
SLOT      = 4.0    # ρύθμιση ± για το σωστό πάτημα γραναζιού-κρεμαγιέρας
PLATE_T   = 5.0
PLATE_W   = 50.0
FLANGE_H  = 30.0   # ύψος φλάντζας στήριξης στον τοίχο
WALL_HOLE_D = 4.5
# ---------------------------------------------

P     = math.pi * M
R     = M * Z / 2.0
RA    = R + M * (1 + XSHIFT)
CENTER_TO_RACK_PITCH = R + XSHIFT * M


def extrude(poly, h, z0=0.0):
    polys = poly.geoms if poly.geom_type == "MultiPolygon" else [poly]
    meshes = []
    for p in polys:
        m = trimesh.creation.extrude_polygon(p, h)
        m.apply_translation([0, 0, z0])
        meshes.append(m)
    return trimesh.util.concatenate(meshes) if len(meshes) > 1 else meshes[0]


def boolean(op, a, b):
    return getattr(trimesh.boolean, op)([a, b], engine="manifold")


def rack_profile_2d(n_teeth, tooth_thk, ha, hf, base_below, x0=0.0):
    """Οδόντωση κρεμαγιέρας: γραμμή βήματος y=0, δόντια προς +y."""
    t = math.tan(math.radians(ALPHA))
    pts = [(x0, -hf - base_below)]
    for i in range(n_teeth):
        c = x0 + (i + 0.5) * P
        sp = tooth_thk / 2.0
        pts += [(c - sp - hf * t, -hf), (c - sp + ha * t, ha),
                (c + sp - ha * t, ha), (c + sp + hf * t, -hf)]
    pts.append((x0 + n_teeth * P, -hf - base_below))
    return Polygon(pts).buffer(0)


def make_pinion():
    # Δημιουργία με "κόφτη κρεμαγιέρας" (generating method): σωστό involute + υπόσκαμμα
    t = math.tan(math.radians(ALPHA))
    ncut = int(6 * RA / P) + 4
    cutter_teeth = []
    for i in range(-ncut, ncut):
        c = i * P
        s = P / 4.0
        ha_c = 1.25 * M  # το δόντι του κόφτη σκάβει τη ρίζα του γραναζιού
        # το δόντι του κόφτη δείχνει προς το κέντρο (-y): στενό στην κορυφή, φαρδύ στη βάση
        tooth = Polygon([(c - s + ha_c * t, -ha_c), (c + s - ha_c * t, -ha_c),
                         (c + s + 2 * M * t, 2 * M), (c - s - 2 * M * t, 2 * M)])
        cutter_teeth.append(tooth)
    cutter = unary_union(cutter_teeth + [box(-ncut * P, M, ncut * P, 4 * M)])
    cutter = affinity.translate(cutter, 0, CENTER_TO_RACK_PITCH)

    cuts = []
    steps = 900
    for k in range(steps):
        phi = 2 * math.pi * k / steps
        dx = -(R * phi) % P
        c = affinity.translate(cutter, dx, 0)
        c = affinity.rotate(c, -phi, origin=(0, 0), use_radians=True)
        cuts.append(c)
    blank = Point(0, 0).buffer(RA, 256)
    gear2d = blank.difference(unary_union(cuts)).buffer(0.02).buffer(-0.02)

    bore = Point(0, 0).buffer(BORE_D / 2, 64)
    if BORE_FLAT is not None:
        bore = bore.difference(box(-5, BORE_FLAT, 5, 5))
    gear = extrude(gear2d.difference(bore), GEAR_FACE)
    hub = extrude(Point(0, 0).buffer(HUB_D / 2, 128).difference(bore), HUB_L, GEAR_FACE)
    part = boolean("union", gear, hub)
    # οπή βίδας M3 στην πλήμνη, πάνω από την επίπεδη έδρα
    grub = trimesh.creation.cylinder(radius=GRUB_D / 2, height=HUB_D + 2, sections=32)
    grub.apply_transform(trimesh.transformations.rotation_matrix(-math.pi / 2, [1, 0, 0]))
    grub.apply_translation([0, HUB_D / 4, GEAR_FACE + HUB_L / 2])
    return boolean("difference", part, grub), gear2d


def make_rack():
    ha = M
    hf = 1.25 * M
    teeth2d = rack_profile_2d(RACK_TEETH, P / 2 - BACKLASH, ha, hf, RACK_BELOW)
    L = RACK_TEETH * P
    # Εκτύπωση: προφίλ στο επίπεδο XZ, μήκος κατά X, πλάτος κατά Y.
    # Χτίζουμε σε XY και περιστρέφουμε.
    tooth_body = extrude(teeth2d, RACK_FACE)           # πάχος κατά Z = πλάτος δοντιού
    tooth_body.apply_transform(trimesh.transformations.rotation_matrix(math.pi / 2, [1, 0, 0]))
    # τώρα: X=μήκος, Z=ύψος δοντιών, Y από -RACK_FACE..0
    tooth_body.apply_translation([0, RACK_FACE / 2, 0])
    z_base_top = -hf - RACK_BELOW
    flange = trimesh.creation.box(extents=[L, FLANGE_W, FLANGE_T])
    flange.apply_translation([L / 2, 0, z_base_top - FLANGE_T / 2 + 0.01])
    rack = boolean("union", tooth_body, flange)
    # τρύπες στο φλάντζι, εκτός της ζώνης των δοντιών, με φρεζάρισμα
    yoff = (RACK_FACE / 2 + FLANGE_W / 2) / 2
    n = max(2, int(L // RACK_HOLE_STEP))
    xs = np.linspace(RACK_HOLE_STEP / 2, L - RACK_HOLE_STEP / 2, n)
    for x in xs:
        for y in (-yoff, yoff):
            h = trimesh.creation.cylinder(radius=RACK_HOLE_D / 2, height=40, sections=32)
            h.apply_translation([x, y, z_base_top])
            cs = trimesh.creation.cone(radius=3.6, height=3.6, sections=32)  # φρεζάρισμα
            cs.apply_transform(trimesh.transformations.rotation_matrix(math.pi, [1, 0, 0]))
            cs.apply_translation([x, y, z_base_top + 0.6])
            rack = boolean("difference", rack, h)
            rack = boolean("difference", rack, cs)
    # για εκτύπωση: πλάτη (φλάντζι) στο τραπέζι
    rack.apply_translation([0, 0, -rack.bounds[0][2]])
    total_h = FLANGE_T + RACK_BELOW + hf  # από την πλάτη ως τη γραμμή βήματος
    return rack, L, total_h


def make_bracket():
    # Πλάκα μοτέρ στο XY (πάχος Z), φλάντζα τοίχου όρθια στο y=0.
    L_y = YC + 21 + SLOT + 6
    plate = box(0, 0, PLATE_W, L_y)
    cx = PLATE_W / 2
    holes = []
    boss = Point(cx, YC).buffer(NEMA_BOSS_D / 2 + 0.5, 64)
    boss = unary_union([affinity.translate(boss, 0, d) for d in np.linspace(-SLOT, SLOT, 9)]).convex_hull
    holes.append(boss)
    for sx in (-1, 1):
        for sy in (-1, 1):
            c = Point(cx + sx * NEMA_HOLE_SPACING / 2, YC + sy * NEMA_HOLE_SPACING / 2).buffer(1.7, 32)
            slot = unary_union([affinity.translate(c, 0, d) for d in np.linspace(-SLOT, SLOT, 9)]).convex_hull
            holes.append(slot)
    plate2d = plate.difference(unary_union(holes))
    plate3d = extrude(plate2d, PLATE_T)

    flange = trimesh.creation.box(extents=[PLATE_W, PLATE_T, FLANGE_H])
    flange.apply_translation([PLATE_W / 2, PLATE_T / 2, FLANGE_H / 2])
    part = boolean("union", plate3d, flange)
    # νεύρα ενίσχυσης στις άκρες (εκτός του χώρου του μοτέρ, που ξεκινά στο y=YC-21)
    gy = YC - 21 - SLOT - 1
    for x0 in (0, PLATE_W - 4):
        tri = Polygon([(0, 0), (gy, 0), (0, FLANGE_H - 2)])   # (y, z) τρίγωνο
        g = extrude(tri, 4)                                    # πάχος κατά x
        T = np.array([[0, 0, 1, x0], [1, 0, 0, 0], [0, 1, 0, 0], [0, 0, 0, 1]], float)
        g.apply_transform(T)
        part = boolean("union", part, g)
    for x in (9, PLATE_W - 9):
        h = trimesh.creation.cylinder(radius=WALL_HOLE_D / 2, height=30, sections=32)
        h.apply_transform(trimesh.transformations.rotation_matrix(math.pi / 2, [1, 0, 0]))
        h.apply_translation([x, 0, FLANGE_H - 9])
        part = boolean("difference", part, h)
    return part


if __name__ == "__main__":
    pinion, gear2d = make_pinion()
    pinion.export(os.path.join(OUT, "pinion_m1_z12.stl"))
    rack, L, total_h = make_rack()
    rack.export(os.path.join(OUT, f"rack_m1_{RACK_TEETH}t_{L:.1f}mm.stl"))
    bracket = make_bracket()
    bracket.export(os.path.join(OUT, "motor_bracket_nema17.stl"))
    print(f"Pitch diameter        : {2*R:.2f} mm, tip diameter {2*RA:.2f} mm")
    print(f"Lift per motor rev    : {2*math.pi*R:.2f} mm")
    print(f"Axis -> rack pitch    : {CENTER_TO_RACK_PITCH:.2f} mm")
    print(f"Rack back -> pitch ln : {total_h:.2f} mm,  segment length {L:.2f} mm")
    print(f"Axis -> rack back     : {CENTER_TO_RACK_PITCH + total_h:.2f} mm")
    for n, m in [("pinion", pinion), ("rack", rack), ("bracket", bracket)]:
        print(n, "watertight:", m.is_watertight, "extents:", np.round(m.extents, 1))


# ---------- Κρεμαγιέρα σε 2 κομμάτια που κουμπώνουν (χελιδονοουρά στο φλάντζι) ----------
DT_LEN, DT_NARROW, DT_WIDE, DT_CLR = 10.0, 8.0, 12.0, 0.25

def dovetail(clr=0.0):
    # βάση στο x=0, απλώνει προς +x, στενό στη ρίζα, φαρδύ στην άκρη
    n, w = DT_NARROW / 2 + clr, DT_WIDE / 2 + clr
    return Polygon([(-0.01, -n), (DT_LEN + clr, -w), (DT_LEN + clr, w), (-0.01, n)])

def make_rack_pair():
    a, L, _ = make_rack()
    b = a.copy()
    tab = extrude(dovetail(), FLANGE_T)                     # αρσενικό, στο τέλος του A
    tab.apply_translation([L, 0, 0])
    a = boolean("union", a, tab)
    slot = extrude(dovetail(DT_CLR), FLANGE_T + 0.4, -0.2)  # θηλυκό, στην αρχή του B
    b = boolean("difference", b, slot)
    return a, b, L

if __name__ == "__main__":
    a, b, L = make_rack_pair()
    a.export(os.path.join(OUT, "rack_part_A_male.stl"))
    b.export(os.path.join(OUT, "rack_part_B_female.stl"))
    print("rack A", a.is_watertight, np.round(a.extents, 1), " rack B", b.is_watertight, np.round(b.extents, 1))
