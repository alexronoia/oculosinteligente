// ============================================================================
// Hinged Pocket EDC Box — Parametric OpenSCAD model
// ----------------------------------------------------------------------------
// Model based on "Hinged+Pocket EDC Profile presets" (.3mf, Bambu Studio).
//
// A small rectangular pocket box with a hinged lid. The lid is joined to the
// box at the back by a pin hinge; the pin is a short 1.75 mm filament segment
// slid through the hinge (exactly as the original designer describes).
//
// All dimensions are OUTSIDE dimensions, matching the original design notes.
// To fit an object inside, add roughly: Length +8 mm, Width +5 mm, Height +3 mm.
//
// Print notes:
//   - Box and lid print flat (no support) in their own orientation.
//   - Hinge barrels are vertical walls; print the assembly on its side, add
//     support for the barrel overhangs, or print box / lid / hinge / pin
//     separately and assemble.
// ----------------------------------------------------------------------------
// ============================================================================

/* [Box outside dimensions] */
box_length   = 86.0;   // mm, long side  (X)
box_width    = 57.0;   // mm, short side (Y)
box_height   = 7.0;    // mm, outside height (Z)

/* [Wall / lid] */
wall_thickness   = 1.2;   // mm, wall thickness
bottom_thickness = 1.2;   // mm, bottom thickness
lid_thickness    = 2.0;   // mm, lid plate thickness
lid_overhang     = 1.0;   // mm, lid overhangs the opening on each side

/* [Hinge — at the back edge, pin runs along the length (X)] */
pin_dia         = 1.75;   // mm, filament diameter
pin_clearance   = 0.25;   // mm, clearance so the filament slides
hinge_span      = 26.0;   // mm, how far along X the hinge knuckles extend
knuckle_count   = 4;      // number of interleaved knuckles along the hinge
knuckle_len     = hinge_span / knuckle_count;
knuckle_od      = pin_dia + 2 * wall_thickness; // outer diameter of knuckles
leaf_height     = 9.0;    // mm, leaf height above/below the seam

/* [Display toggles] */
show_box      = 1;
show_lid      = 1;
show_hinge    = 1;
show_pin      = 1;
show_exploded = 0;   // 1 = explode the parts apart to inspect them

$fn = 48;

// ============================================================================
// Derived geometry (globals)
// ============================================================================
seam_z = box_height;                       // box top / lid bottom
pin_y  = -box_width / 2;                   // hinge line sits at the back edge

// ============================================================================
// Modules
// ============================================================================

/// Hollow rectangular box, open at the top, with a hinge leaf at the back.
module box() {
    union() {
        difference() {
            // outside envelope
            translate([-box_length / 2, -box_width / 2, 0])
                cube([box_length, box_width, box_height]);

            // inner cavity — hollows the walls, open at the top
            translate([-box_length / 2 + wall_thickness,
                       -box_width / 2 + wall_thickness,
                       bottom_thickness])
                cube([box_length - 2 * wall_thickness + 1,
                      box_width - 2 * wall_thickness + 1,
                      box_height - bottom_thickness + 2]);
        }
        // hinge leaf fixed to the outside of the back wall, above the seam
        hinge_leaf(1);
    }
}

/// Lid: plate slightly larger than the opening, sitting on top of the walls.
module lid() {
    union() {
        // lid plate
        translate([-(box_length + 2 * lid_overhang) / 2,
                   -(box_width + 2 * lid_overhang) / 2,
                   0])
            cube([box_length + 2 * lid_overhang,
                  box_width + 2 * lid_overhang,
                  lid_thickness]);

        // hinge leaf fixed to the underside of the lid's back edge
        hinge_leaf(0);
    }
}

/// One hinge leaf: vertical plate at the back edge with interleaved knuckle
// barrels that wrap the pin. box_side = 1 -> box leaf (above the seam);
// box_side = 0 -> lid leaf (below the seam).
module hinge_leaf(box_side) {
    z_bottom = box_side == 1 ? seam_z : seam_z - leaf_height;
    z_top    = box_side == 1 ? seam_z + leaf_height : seam_z;

    union() {
        // flat leaf plate at the back edge (thin in Y), spanning hinge_span in X
        translate([-hinge_span / 2, -box_width / 2 - wall_thickness, z_bottom])
            cube([hinge_span, wall_thickness, z_top - z_bottom]);

        // interleaved knuckle barrels wrapping the pin
        for (i = [0 : knuckle_count - 1]) {
            knuckle(-hinge_span / 2 + (i + 0.5) * knuckle_len, box_side);
        }
    }
}

/// Single knuckle: a half-barrel around the pin, fixed to the box or lid leaf.
module knuckle(kx, box_side) {
    intersection() {
        // full barrel around the pin, centred at kx (axis = X after rotation)
        translate([kx, pin_y, seam_z])
            rotate([0, 90, 0])
                cylinder(d = knuckle_od, h = knuckle_len + 2, center = true);

        // slab covering the full barrel in X/Y and only the desired half in Z
        translate([kx - (knuckle_len + 2) / 2,
                   pin_y - knuckle_od / 2,
                   box_side == 1 ? seam_z : seam_z - knuckle_od])
            cube([knuckle_len + 2, knuckle_od, knuckle_od]);
    }
}

/// The hinge pin: a short cylinder of 1.75 mm filament diameter.
module pin() {
    translate([0, pin_y, seam_z])
        rotate([0, 90, 0])
            cylinder(d = pin_dia, h = hinge_span + 4, center = true);
}

// ============================================================================
// Assembly
// ============================================================================

assembly() {
    ex = show_exploded ? 45 : 0;
    ez = show_exploded ? 14 : 0;

    if (show_box)  color("Silver")   box();
    if (show_lid)  color("Silver")   translate([ex, 0, box_height + ez]) lid();
    if (show_hinge) color("DarkGrey") {
        for (i = [0 : knuckle_count - 1]) {
            if (i % 2 == 0)
                color("DarkGrey") knuckle(-hinge_span / 2 + (i + 0.5) * knuckle_len, 1);
            else
                color("DarkGrey")
                translate([ex, 0, box_height + ez])
                    knuckle(-hinge_span / 2 + (i + 0.5) * knuckle_len, 0);
        }
    }
    if (show_pin) color("Orange") translate([ex, 0, box_height + ez]) pin();
}

// ============================================================================
// Preview: uncomment ONE of the following lines
// ============================================================================

assembly();          // closed assembly (default)
// box();             // box only
// lid();             // lid only
// pin();             // pin only

// ============================================================================
// Dimensions reference (from the original 3MF model, outside dims):
//   Box  : 56.85 x 85.60 x 7.00 mm  (W x L x H)
//   Lid  : 55.25 x 85.60 x 16.00 mm
//   Hinge pin : 1.75 mm filament segment
// ============================================================================
