// SPDX-License-Identifier: CC-BY-NC-SA-4.0
// Copyright (c) 2026 12113775 Canada Inc. Non-commercial use only; credit required. See LICENSE.
// Closed desk station: round display on the front, SEN55 hidden low behind it, vents at the back.
// Pieces: "shell", "back" (rear plate) and the existing "cap" from display_stand.scad, which holds
// the board in the shell. NOT yet test-printed.
//
// SEN55 numbers are from Sensirion's SEN5x datasheet (outline drawing) and mechanical design
// guidelines: inlets and outlet on one long face, sealed from the case and from each other,
// sensor below the heat sources.

include <display_stand.scad>
PART  = "none";
button_holes = true;
PIECE = "preview";   // "shell", "back", "cap", "preview", "preview_back", "section", "lineup"
$st   = "slab";      // outline: "squircle", "capsule" (round top) or "slab" (crisp corners)

// ---------- sensor ----------
sen      = [52.3, 43.3, 22.3];   // x, y (depth, air face at the back), z (flat face down)
out_u    = 15.8;   out_h = 11.3;   out_d = 19;        // outlet: from the connector end, from the flat face
in_u     = 41.5;   in_h  = 8.8;    in_wh = [9, 14];   // inlets: window covering both
cable_gap = 9;     // room beside the sensor's connector end: the cable leaves straight out

// ---------- body ----------
st_tilt  = 10;                      // front face leans back
sw       = 2.0;                     // shell wall
W        = sen[0] + cable_gap + 0.4 + 2*sw;     // overall width
H        = 89;                      // overall height (room above the ring for the 12-pin wires)
DP       = 62;                      // overall depth
r_bot    = 8;                       // bottom corners; more would hit the sensor
edge_r   = 5;                       // softened front edge
gap_h    = 2.5;                     // shadow gap under the body: height and inset
gap_in   = 2.5;
face_t   = 1.0;                     // black front: print this depth in black, then change filament
floor_t  = 6;                       // bottom thickness (holds the cable groove)
plate_t  = 2;                       // rear plate
rebate   = 1.0;                     // shell lip around the rear plate
plate_fit = 0.15;
seal_h   = 0.8;                     // sealing ribs on the rear plate (add thin foam if loose)
groove   = [7, 4.5];                // USB cable groove under the base: width, depth
hdr_w    = 16;                      // slot at the top of the display ring for the 12-pin wires

s_c      = floor_t + 5 + plug_straight + usb_out + D/2;   // display centre, up the front face
x0       = W/2 - sw - 0.4 - sen[0];                       // sensor's connector-end face
sen_y1   = DP - plate_t - seal_h;                         // sensor's air face
sen_y0   = sen_y1 - sen[1];
shelf_z  = floor_t + sen[2] + 0.8;

function r_top() = $st == "capsule" ? W/2 - 0.01 : $st == "slab" ? 9 : 19;
module front2d() {
    hull() {
        for (sx = [-1, 1]) {
            translate([sx*(W/2 - r_top()), H - r_top()]) circle(r=r_top());
            translate([sx*(W/2 - r_bot), r_bot]) circle(r=r_bot);
        }
    }
}
module along_y(y0, y1) { translate([0, y1, 0]) rotate([90, 0, 0]) linear_extrude(height=y1 - y0) children(); }
module behind_face(d)  { rotate([-st_tilt, 0, 0]) translate([-200, d, -100]) cube([400, 300, 400]); }
module tilted()        { rotate([-st_tilt, 0, 0]) children(); }
module above(z)        { translate([-200, -100, z]) cube([400, 400, 300]); }

// body with a softened front edge (starts at 40 degrees, so it still prints face down)
module outer() {
    hull() {
        for (a = [40 : 10 : 90])
            intersection() {
                along_y(-5, DP) offset(r=-edge_r*(1 - sin(a))) front2d();
                behind_face(edge_r*(cos(40) - cos(a)));
                above(0);
            }
    }
}
// material removed around the bottom for the shadow gap
module shadow_gap() {
    difference() {
        translate([-100, -50, -1]) cube([200, 200, gap_h + 1]);
        intersection() {
            translate([-W/2 + gap_in, -50, -2]) cube([W - 2*gap_in, 200, gap_h + 4]);
            behind_face(gap_in);
        }
    }
}
module face_slab() { difference() { behind_face(-3); behind_face(face_t); } }
module cavity() {
    intersection() { along_y(-5, DP + 5) offset(r=-sw) front2d(); behind_face(sw); above(floor_t); }
}

module shell() {
    difference() {
        union() {
            difference() { outer(); cavity(); }
            intersection() {
                outer();
                union() {
                    tilted() translate([0, 0, s_c]) along_axis(ring_d) ring2d();     // display pocket
                    // shelf above the sensor: blocks heat from the screen, carries the small boards
                    translate([-W/2, 0, shelf_z]) cube([W, sen_y1, 1.6]);
                    // stops in front of and beside the sensor
                    for (x = [x0 + 6, x0 + sen[0] - 12])
                        translate([x, sen_y0 - 1.6, floor_t - 0.01]) cube([6, 1.6, 6]);
                    translate([x0 - 1.8, sen_y1 - 14, floor_t - 0.01]) cube([1.6, 6, 6]);
                    // corner grips on the shelf for the adapter and the optional CO2 board
                    for (b = [[-W/2 + 5, 25.4], [W/2 - 5 - 25.4, 25.4]])
                        translate([b[0], 36, shelf_z + 1.59])
                            for (cx = [-1.2, b[1]], cy = [-1.2, 18.3]) translate([cx, cy, 0]) cube([1.2, 1.2, 3]);
                }
            }
        }
        // display window, pocket and cap recess (as on the stand)
        tilted() {
            translate([0, -1, s_c]) rotate([-90, 0, 0]) cylinder(d=view_d, h=ring_d + 2);
            translate([0, -0.01, s_c]) rotate([-90, 0, 0]) cylinder(d1=view_d + 2*lip_t, d2=view_d, h=lip_t);
            translate([0, lip_t, s_c]) along_axis(ring_d) pocket2d();
            translate([0, ring_d, s_c]) rotate([-90, 0, 0]) cylinder(r=R_out + 0.4, h=22);
            translate([-hdr_w/2, lip_t + pcb_back, s_c + D/2 - 4]) cube([hdr_w, ring_d, wall + 8]);
            // USB plug channel from the socket down
            translate([-plug_w/2, ch_y0, floor_t]) cube([plug_w, plug_t, s_c - floor_t]);
        }
        // the plug is pushed up through the bottom; its cable runs back in a groove underneath
        translate([-plug_w/2, 3, -1]) cube([plug_w, 12, floor_t + 2]);
        translate([-groove[0]/2, 3, -1]) cube([groove[0], DP, groove[1] + 1]);
        // wires from the sensor's connector up through the shelf
        translate([-W/2 + sw, 20, shelf_z - 1]) cube([11, 14, 4]);   // in front of the boards (they start at y 36)
        shadow_gap();
        // seat for the rear plate
        along_y(DP - plate_t, DP + 5) offset(r=-rebate) front2d();
    }
}

module slots2d(w, h, pitch = 3.2, sw = 1.8) {
    for (z = [-h/2 : pitch : h/2]) translate([0, z]) square([w, sw], center=true);
}

// where a toothpick along the display axis from a button leaves through the rear plate
btn_s  = s_c + button_xy[1];
btn_z  = btn_s*cos(st_tilt) - (DP - btn_s*sin(st_tilt))/cos(st_tilt)*sin(st_tilt);

module back_plate() {
    ox = x0 + out_u;  oz = floor_t + out_h;
    ix = x0 + in_u;   iz = floor_t + in_h;
    difference() {
        union() {
            along_y(DP - plate_t, DP) offset(r=-rebate - plate_fit) front2d();
            // seals around the outlet and the inlets
            along_y(sen_y1, DP - plate_t + 0.01) {
                translate([ox, oz]) difference() { circle(d=out_d + 2.4); circle(d=out_d); }
                translate([ix, iz]) difference() {
                    square([in_wh[0] + 2.4, in_wh[1] + 2.4], center=true);
                    square(in_wh, center=true);
                }
            }
            // friction bumps on the sides
            for (sx = [-1, 1], z = [14, 56])
                translate([sx*(W/2 - rebate - plate_fit - 0.45), DP - plate_t/2, z]) sphere(r=0.75, $fn=24);
        }
        shadow_gap();
        along_y(DP - 10, DP + 5) {
            translate([ox, oz]) intersection() { circle(d=out_d - 0.5); slots2d(out_d, out_d); }
            translate([ix, iz]) intersection() { square(in_wh, center=true); slots2d(in_wh[0], in_wh[1]); }
            // warm air out at the top, room air to the optional CO2 board above the shelf
            translate([0, btn_z]) intersection() { circle(d=14); slots2d(14, 14, 3.5); }
            // BOOT and RESET, reachable with a toothpick
            for (sx = [-1, 1]) translate([sx*button_xy[0], btn_z]) hull()
                for (dz = [-1, 1]) translate([0, dz*(button_hole[1] - button_hole[0])/2]) circle(d=button_hole[0]);
            translate([W/2 - 18, shelf_z + 8]) slots2d(18, 8, 3.5);
            // cable leaves here
            translate([0, 0]) square([groove[0] + 1, 2*groove[1]], center=true);
        }
    }
}

// preview stand-ins
module line(t, y, sz, c, f = "Helvetica:style=Bold") {
    color(c) translate([0, y]) linear_extrude(0.1) text(t, size=sz, halign="center", font=f);
}
module screen_ghost() {
    tilted() translate([0, lip_t - 0.05, s_c]) rotate([90, 0, 0]) {
        color("black") translate([0, 0, -1]) cylinder(d=view_d + 0.5, h=1);
        line("AIR", 9, 2.8, [0.55, 0.55, 0.6]);
        line("3.2", 0, 7.5, [0.2, 0.85, 0.45]);
        line("ug/m3  PM2.5", -3.8, 2.2, [0.55, 0.55, 0.6]);
        line("VOC 51   NOx 1", -8.8, 2.8, [0.95, 0.95, 0.95]);
        line("23.4 C   35 %RH", -12.6, 2.2, [0.55, 0.55, 0.6]);
    }
}
col_body = [0.86, 0.86, 0.84];
col_face = [0.06, 0.06, 0.07];
module finished() {
    color(col_face) intersection() { shell(); face_slab(); }
    color(col_body) difference() { shell(); face_slab(); }
    color(col_body) back_plate();
    screen_ghost();
}
module sensor_ghost() { color("black") translate([x0, sen_y0, floor_t]) cube(sen); }
module boards_ghost() {
    color("darkgreen") translate([-W/2 + 5, 36, shelf_z + 1.6]) cube([25.4, 17.8, 4]);
    color("teal") translate([W/2 - 30.4, 36, shelf_z + 1.6]) cube([25.4, 17.8, 4]);
}

if (PIECE == "shell") {
    rotate([90 + st_tilt, 0, 0]) shell();     // front face on the bed
} else if (PIECE == "back") {
    rotate([-90, 0, 0]) translate([0, -DP, 0]) back_plate();   // outside face on the bed
} else if (PIECE == "cap") {
    cap();
} else if (PIECE == "preview") {
    finished();
} else if (PIECE == "preview_back") {
    color(col_body) shell();
    color(col_body) back_plate();
} else if (PIECE == "lineup") {
    for (i = [0 : 2]) translate([(i - 1) * (W + 30), 0, 0]) {
        $st = ["squircle", "capsule", "slab"][i];
        finished();
    }
} else if (PIECE == "section") {
    difference() { union() { color(col_body) shell(); color(col_body) back_plate(); }
                   translate([2, -50, -10]) cube([100, 200, 200]); }
    sensor_ghost();
    boards_ghost();
}
