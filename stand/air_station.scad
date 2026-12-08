// SPDX-License-Identifier: CC-BY-NC-SA-4.0
// Copyright (c) 2026 12113775 Canada Inc. Non-commercial use only; credit required. See LICENSE.
// Closed desk station: round display on the front, SEN55 standing upright behind it, breathing
// through the left side (as seen from the front). Pieces: "shell", "back" (rear plate) and "cap"
// (from display_stand.scad, with button holes), which holds the board in the shell.
// NOT yet test-printed. The earlier sensor-lying-flat layout is in air_station_flat.scad.
//
// SEN55 numbers are from Sensirion's SEN5x datasheet (outline drawing) and mechanical design
// guidelines: inlets and outlet on one long face, sealed from the case and from each other;
// when vertical, inlets above the outlet.

include <display_stand.scad>
PART  = "none";
button_holes = true;
PIECE = "preview";   // "shell", "back", "cap", "preview", "preview_back"

// ---------- sensor, standing: connector end down, air face to -x, flat metal side to the back ----------
sen    = [43.3, 22.3, 52.3];     // width, depth, height
out_u  = 15.8;  out_h = 11.3;  out_d = 19;         // outlet: from the connector end, from the flat side
in_u   = 41.5;  in_h  = 8.8;   in_wh = [9, 14];    // inlets: window covering both
cable_under = 10;                // room under the sensor for its plug and the bend in the wires

// ---------- body ----------
st_tilt  = 10;                      // front face leans back
sw       = 2.0;                     // shell wall
seal_h   = 0.8;                     // sealing ribs on the left wall (add thin foam if loose)
W        = 49;                      // overall width
DP       = 54;                      // overall depth
lift     = cable_under - 7;         // raises the display so a toothpick passes over the sensor
H        = 89 + lift;               // overall height
r_top    = 9;                       // top corners
r_bot    = 8;                       // bottom corners
edge_r   = 5;                       // softened front edge
gap_h    = 2.5;                     // shadow gap under the body: height and inset
gap_in   = 2.5;
face_t   = 1.0;                     // black front: print this depth in black, then change filament
floor_t  = 6;                       // bottom thickness (holds the cable groove)
plate_t  = 2;                       // rear plate
rebate   = 1.0;                     // shell lip around the rear plate
plate_fit = 0.15;
groove   = [7, 4.5];                // USB cable groove under the base: width, depth
hdr_w    = 16;                      // slot at the top of the display ring for the 12-pin wires
adapter  = [25.4, 5, 17.8];         // adapter board standing on edge (measure yours)

s_c   = floor_t + 5 + plug_straight + usb_out + D/2 + lift;   // display centre, up the front face
wl    = -W/2 + sw;                  // left wall, inner face
wr    =  W/2 - sw;                  // right wall, inner face
vx    = wl + seal_h;                // sensor's air face
vy    = DP - plate_t - 0.4 - sen[1];  // sensor's front (black) face
vz    = floor_t + cable_under;      // sensor's connector end
adp_y = 18.5;                       // adapter board, front face

module front2d() {
    hull() {
        for (sx = [-1, 1]) {
            translate([sx*(W/2 - r_top), H - r_top]) circle(r=r_top);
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

// A ledge growing out of a side wall: p = how far it reaches in, [y0, y1] its flat part.
// The underside toward the front face slopes at 45 degrees, so it prints without support.
module ledge(side, p, y0, y1, z, h) {
    x = side < 0 ? wl : wr;
    hull() {
        translate([side < 0 ? x - 0.5 : x - p, y0, z]) cube([p + 0.5, y1 - y0, h]);
        translate([side < 0 ? x - 0.5 : x, y0 - p, z]) cube([0.5, 0.1, h]);
    }
}

module sensor_mounts() {
    // shelves under the two side edges of the sensor (its connector hangs between them)
    ledge(-1, seal_h + 2.5, vy, vy + sen[1] - 1, vz - 1.6, 1.6);
    ledge( 1, wr - (vx + sen[0]) + 2.5, vy, vy + sen[1] - 1, vz - 1.6, 1.6);
    // front stops; the left one runs the full height and closes the air channels at the front
    ledge(-1, seal_h + 2, vy - 1.4, vy, vz - 1.6, sen[2] + 1.6);
    ledge( 1, wr - (vx + sen[0]) + 2, vy - 1.4, vy, vz - 0.01, 10);
    ledge( 1, wr - (vx + sen[0]) + 2, vy - 1.4, vy, vz + sen[2] - 10, 10);
    // seals: below the outlet, between outlet and inlets, above the inlets
    for (u = [out_u - out_d/2 - 1.2, (out_u + out_d/2 + in_u - in_wh[0]/2)/2, in_u + in_wh[0]/2 + 1.7])
        ledge(-1, seal_h + 0.05, vy, vy + sen[1], vz + u - 0.6, 1.2);
    // crush ridges on the right wall press the sensor against the seals
    for (u = [8, sen[2] - 12])
        hull() {
            translate([wr, vy + 3, vz + u]) cube([0.5, sen[1] - 6, 3]);
            translate([vx + sen[0] - 0.1, vy + 5, vz + u + 1]) cube([0.1, sen[1] - 10, 1]);
        }
}

// two grooved posts standing on the floor hold the adapter board by its short edges
module adapter_posts() {
    for (s = [-1, 1]) translate([s*(adapter[0]/2 + 0.2), 0, floor_t - 0.5])
        difference() {
            hull() {
                translate([-1.6, adp_y - 1.4, 0]) cube([3.2, adapter[1] + 2.8, 11]);
                translate([-1.6, adp_y - 12, 0]) cube([3.2, 0.1, 0.5]);
            }
            translate([s < 0 ? -0.2 : -1.6, adp_y - 0.15, 1.5]) cube([1.8, adapter[1] + 0.3, 12]);
        }
}

module air_slots() {
    // fan outlet (round) and inlets (rectangle) through the left wall; long slots run front to back
    intersection() {
        translate([-W/2 - 1, vy + sen[1] - out_h, vz + out_u]) rotate([0, 90, 0]) cylinder(d=out_d - 0.5, h=sw + 2);
        for (z = [-8 : 3.2 : 8]) translate([-W/2 - 1, vy - 5, vz + out_u + z - 0.9]) cube([sw + 2, sen[1] + 10, 1.8]);
    }
    for (z = [0 : 3.2 : in_wh[0] - 1.8])
        translate([-W/2 - 1, vy + sen[1] - in_h - in_wh[1]/2, vz + in_u - in_wh[0]/2 + z])
            cube([sw + 2, in_wh[1], 1.8]);
}

module shell() {
    // The sensor mounts go in after the display cuts, which would otherwise slice through the seals.
    // So the cap goes in turned sideways to pass them, then squares up into its seat.
    difference() {
        intersection() { outer(); sensor_mounts(); }
        air_slots();
        // the cap's own seat only (it stops short of the seals)
        tilted() translate([0, ring_d, s_c]) rotate([-90, 0, 0]) cylinder(r=R_out + 0.4, h=cap_t + 0.3);
        shadow_gap();
        along_y(DP - plate_t, DP + 5) offset(r=-rebate) front2d();
    }
    difference() {
        union() {
            difference() { outer(); cavity(); }
            intersection() {
                outer();
                union() {
                    tilted() translate([0, 0, s_c]) along_axis(ring_d) ring2d();     // display pocket
                    adapter_posts();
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
        air_slots();
        shadow_gap();
        // seat for the rear plate
        along_y(DP - plate_t, DP + 5) offset(r=-rebate) front2d();
    }
}

module slots2d(w, h, pitch = 3.2, t = 1.8) {
    for (z = [-h/2 : pitch : h/2]) translate([0, z]) square([w, t], center=true);
}

// where a toothpick along the display axis from a button leaves through the rear plate
btn_s  = s_c + button_xy[1];
btn_z  = btn_s*cos(st_tilt) - (DP - btn_s*sin(st_tilt))/cos(st_tilt)*sin(st_tilt);

module back_plate() {
    difference() {
        union() {
            along_y(DP - plate_t, DP) offset(r=-rebate - plate_fit) front2d();
            // closes the air channels at the back, and holds the sensor against its front stops
            translate([wl + 0.15, vy + sen[1] + 0.05, vz - 1]) cube([seal_h + 1.8, 0.4, sen[2] + 1]);
            translate([vx + sen[0] - 4, vy + sen[1] + 0.05, vz + 20]) cube([3, 0.4, 12]);
            // friction bumps on the sides
            for (sx = [-1, 1], z = [14, 80])
                translate([sx*(W/2 - rebate - plate_fit - 0.45), DP - plate_t/2, z]) sphere(r=0.75, $fn=24);
        }
        shadow_gap();
        along_y(DP - 10, DP + 5) {
            // warm air out at the top
            translate([0, btn_z]) intersection() { circle(d=14); slots2d(14, 14, 3.5); }
            // and in at the bottom
            translate([0, 13]) slots2d(20, 7, 3.5);
            // BOOT and RESET, reachable with a toothpick
            for (sx = [-1, 1]) translate([sx*button_xy[0], btn_z]) hull()
                for (dz = [-1, 1]) translate([0, dz*(button_hole[1] - button_hole[0])/2]) circle(d=button_hole[0]);
            // cable leaves here
            square([groove[0] + 1, 2*groove[1]], center=true);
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
module sensor_ghost()  { translate([vx, vy, vz]) cube(sen); }
module adapter_ghost() { translate([-adapter[0]/2, adp_y, floor_t + 1]) cube(adapter); }
module cap_in_place()  { tilted() translate([0, ring_d + cap_t, s_c]) rotate([90, 0, 0]) cap(); }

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
}
