// SPDX-License-Identifier: CC-BY-NC-SA-4.0
// Copyright (c) 2026 12113775 Canada Inc. Non-commercial use only; credit required. See LICENSE.
// Viewing aid only (nothing here is printed): the air station assembled, with the parts inside.
// Press F5 to preview, then drag to rotate; scroll to zoom.

include <air_station.scad>
PIECE = "none";

cutaway     = true;    // remove the right side wall (opposite the air vents) to look in
show_back   = false;   // rear plate
pull_back   = 18;      // [0:40] how far the rear plate is slid off, when shown
show_inside = true;    // sensor, adapter, cap

// SEN55 standing: black front, bare metal back, fan ring and inlets on the left, connector below
module sen55() {
    metal = [0.75, 0.76, 0.78];
    translate([vx, vy, vz]) {
        color([0.1, 0.1, 0.1]) translate([0.2, 0, 0]) cube([sen[0] - 0.2, sen[1] - 2, sen[2]]);
        color(metal) translate([0.2, sen[1] - 2, 0]) cube([sen[0] - 0.2, 2, sen[2]]);
        color(metal) cube([0.2, sen[1], 29]);                                    // outlet plate
        color("black") translate([-0.1, sen[1] - out_h, out_u]) rotate([0, 90, 0])
            difference() { cylinder(d=out_d, h=0.15); translate([0, 0, -1]) cylinder(d=out_d - 6, h=3); }
        color("black") translate([-0.05, 2, in_u - 6]) cube([0.3, sen[1] - 4, 12]);
        color([0.4, 0.4, 0.4]) for (y = [6, 14]) translate([-0.1, y, in_u - 2]) cube([0.15, 5, 4]);
        color("white") translate([27.3, 12.3, -2.5]) cube([10, 6, 2.5]);          // connector
        for (i = [0:3]) color(["red", "black", "yellow", "blue"][i])
            translate([29 + 2*i, 15, -7]) cylinder(d=1.1, h=5, $fn=12);
    }
}

if (show_inside) {
    sen55();
    color("darkgreen") adapter_ghost();
    color([0.2, 0.45, 0.8]) cap_in_place();
    screen_ghost();
}
module opened() {
    difference() { children(); if (cutaway) translate([W/2 - sw - 0.5, 14, 7]) cube([10, 100, H]); }
}
if (show_back) translate([0, pull_back, 0]) color(col_body) back_plate();
color(col_face) opened() intersection() { shell(); face_slab(); }
color(col_body) opened() difference() { shell(); face_slab(); }
