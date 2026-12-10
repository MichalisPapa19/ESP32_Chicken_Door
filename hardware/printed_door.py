"""
Εκτυπωμένη πόρτα κοτετσιού: πλάκα 22 x 25 cm με "Γ" (στράντζα) 5 cm στο πάνω μέρος, πάχος 2.5 mm.
Το STL βγαίνει ΕΤΟΙΜΟ για εκτύπωση: όρθια (ύψος εκτύπωσης = πλάτος πόρτας 220 mm),
πατώντας στο προφίλ Γ, γυρισμένη 45° ώστε να χωρά σε τραπέζι 220 x 220.
python printed_door.py -> stl/printed_door.stl
"""
import math, os
import numpy as np
import trimesh
from shapely.geometry import Polygon

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "stl")

W       = 220.0   # πλάτος πόρτας (mm)
H       = 250.0   # ύψος πόρτας
LIP     = 50.0    # το "Γ" στο πάνω μέρος
T       = 2.5     # πάχος παντού
HOLE_D  = 4.0     # τρύπα για τη ντίζα, στη μέση του Γ (0 = χωρίς τρύπα)
HOLE_Y  = 12.0    # απόσταση τρύπας από την πλάκα (κοντά στην πόρτα, να μη γέρνει)
BED     = 220.0

# Προφίλ Γ (τομή): η πλάκα κατά X (ύψος πόρτας), το Γ κατά Y. Πάνω άκρη πόρτας στο x = 0.
profile = Polygon([(0, 0), (H, 0), (H, T), (T, T), (T, LIP), (0, LIP)])
door = trimesh.creation.extrude_polygon(profile, W)          # κατά Z = πλάτος πόρτας

if HOLE_D > 0:
    hole = trimesh.creation.cylinder(radius=HOLE_D / 2, height=T * 4, sections=48)
    hole.apply_transform(trimesh.transformations.rotation_matrix(math.pi / 2, [0, 1, 0]))   # άξονας κατά X
    hole.apply_translation([T / 2, HOLE_Y, W / 2])
    door = trimesh.boolean.difference([door, hole], engine="manifold")

# 45° στο τραπέζι, στο κέντρο
door.apply_transform(trimesh.transformations.rotation_matrix(math.radians(45), [0, 0, 1]))
b = door.bounds
door.apply_translation([-(b[0][0] + b[1][0]) / 2, -(b[0][1] + b[1][1]) / 2, -b[0][2]])

if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    door.export(os.path.join(OUT, "printed_door.stl"))
    ext = door.extents
    vol_cm3 = door.volume / 1000
    print(f"watertight={door.is_watertight}  πάτημα {ext[0]:.1f} x {ext[1]:.1f} mm, ύψος {ext[2]:.1f} mm")
    print(f"χωρά σε {BED:.0f}x{BED:.0f}: {max(ext[0], ext[1]) <= BED}  (περιθώριο {(BED - max(ext[0], ext[1])) / 2:.1f} mm ανά πλευρά)")
    print(f"όγκος {vol_cm3:.0f} cm³ -> PETG ~{vol_cm3 * 1.27:.0f} g, PLA ~{vol_cm3 * 1.24:.0f} g (100% γέμισμα)")
