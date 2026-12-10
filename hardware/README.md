# Hardware files

Parametric generators (Python) and ready-to-print STL files for the 3D-printed parts.

| Script | Output (`stl/`) | Part |
|---|---|---|
| `winch_drum.py` | `winch_drum.stl` | Cable drum for the NEMA17 shaft |
| `printed_door.py` | `printed_door.stl` | 220 × 250 mm door with 50 mm "Γ" lip, print-ready (45° on a 220 × 220 bed) |
| `enclosure.py` | `enclosure_box.stl`, `enclosure_lid.stl` | Electronics box for a 5 × 7 cm perfboard |
| `generate_parts.py` | `motor_bracket_nema17.stl` | NEMA17 bracket (the script also builds the legacy rack & pinion) |

```bash
pip install -r requirements.txt
python winch_drum.py
```

All dimensions are in mm, as named constants at the top of each script. Design notes and print settings are in [../docs/mechanical.md](../docs/mechanical.md).
