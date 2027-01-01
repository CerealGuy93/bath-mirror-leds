// Case for the bath mirror controller: tray (glued to the wall), lid and display clamp.
// All values in mm. x: left to right, y: bottom to top, z: wall to front (seen from the front).
//
// Export: openscad -D 'part="tray"' -o stl/tray.stl case.scad   (tray, lid, clamp, fit_test)

part = "assembly"; // assembly, tray, lid, clamp, fit_test, check_tray, check_lid, check_clamp, check_parts

/* [Case] */
W = 200; H = 64; D = 32;
wall = 2.5; floor_t = 2.5; lid_t = 2.5;
radius = 5;
gap = 0.3;              // clearance around parts

/* [Screws: M3 with heat-set inserts] */
insert_d = 4.0;         // hole for the insert, see its data sheet
insert_depth = 8;
screw_d = 3.4;
post = 8.5;

/* [Main board] */
board = [70, 50, 1.6];
board_pos = [13.5, 8.5];
board_lift = 10;        // space below the board (step-down), works for 5 to 10 mm
usb_overhang = 4.4;     // USB socket sticks out at the bottom

/* [Relay module] */
relay = [51, 26, 1.6];
relay_pos = [137, 31];
relay_lift = 5;
relay_h = 19;

/* [Display module] */
disp = [26, 26];
disp_c = [101, 32];
disp_window = [24, 13.5];
disp_window_dy = 0.5;   // visible area is slightly above the module center
disp_thick = 3.0;       // front of the glass to back of the PCB
disp_depth = 14;        // including wires
disp_boss_h = 6.5;
disp_boss_dy = 20;

/* [Buttons] */
button_d = 12.4;
button_x = 125.5;
button_y = [22, 42];
button_depth = 20;
button_nut_d = 16;

/* [12 V socket] */
jack = [33.5, 13.5, 11]; // body without the metal ring
jack_tip_w = 11;         // body is narrower at the socket end
jack_ring_d = 9.2;       // hole for the metal ring
jack_y = 19.8;           // center

/* [LED cable] */
cable_d = 6;
cable_y = 42;
cable_z = 20;            // center

$fn = 48;
eps = 0.01;
tray_h = D - lid_t;
jack_x = W - wall - jack.x;
screws = [for (x = [6.5, W - 6.5], y = [6.5, H - 6.5]) [x, y]];

module rounded(size, r, h) {
    linear_extrude(h) translate([r, r]) offset(r) square([size.x - 2 * r, size.y - 2 * r]);
}

// Holds a circuit board: corner supports with a rim. pos/size describe the board, z its underside.
module corners(pos, size, lift, ledge = 3) {
    t = 1.8; l = 6; rim = 2.5;
    for (mx = [0, 1], my = [0, 1])
        translate([pos.x + mx * size.x, pos.y + my * size.y, floor_t - eps]) mirror([mx, 0]) mirror([0, my])
            difference() {
                translate([-gap - t, -gap - t]) cube([l + gap + t, l + gap + t, lift + rim]);
                translate([-gap, -gap, lift]) cube([20, 20, 20]);
                translate([ledge, ledge, -1]) cube([20, 20, 40]);
            }
}

// Flexible hook at the lower (dir=1) or upper (dir=-1) long edge of a board
module hook(x, y, dir, lift, t, nose, width = 8) {
    top = lift + board.z + 0.3;
    translate([x - width / 2, y, floor_t - eps]) mirror([0, dir > 0 ? 0 : 1])
        rotate([90, 0, 90]) linear_extrude(width)
            polygon([[-gap - t, 0], [-gap, 0], [-gap, top], [nose, top], [nose, top + 0.5],
                     [-gap, top + 2.2], [-gap - t, top + 2.2]]);
}

module tray() {
    difference() {
        union() {
            difference() {
                rounded([W, H], radius, tray_h);
                translate([wall, wall, floor_t]) rounded([W - 2 * wall, H - 2 * wall], radius - wall, D);
            }
            // screw posts
            intersection() {
                rounded([W, H], radius, tray_h);
                for (x = [0, W - wall - post], y = [0, H - wall - post])
                    translate([x, y]) cube([wall + post, wall + post, tray_h]);
            }
            corners(board_pos, board, board_lift);
            corners(relay_pos, relay, relay_lift, 2);
            jack_cradle();
        }
        for (s = screws) translate([s.x, s.y, tray_h - insert_depth]) {
            cylinder(d = insert_d, h = insert_depth + 1);
            translate([0, 0, insert_depth - 0.6]) cylinder(d1 = insert_d, d2 = insert_d + 1.2, h = 0.6 + eps);
        }
        // 12 V socket
        translate([W - wall - 1, jack_y, floor_t + jack.z / 2]) rotate([0, 90, 0]) cylinder(d = jack_ring_d, h = 10);
        // LED cable, open towards the lid
        translate([W - wall - 1, cable_y, cable_z]) rotate([0, 90, 0]) cylinder(d = cable_d, h = 10);
        translate([W - wall - 1, cable_y - cable_d / 2, cable_z]) cube([10, cable_d, D]);
        // ventilation, only at the bottom because of splash water
        for (x = [88 : 5 : 128]) translate([x, -1, 8]) cube([2, wall + 2, 12]);
    }
    // hooks, placed beside the ESP32 where it overhangs
    hook(board_pos.x + 56, board_pos.y, 1, board_lift, 1.6, 0.8);
    hook(board_pos.x + 22, board_pos.y + board.y, -1, board_lift, 1.4, 0.7);
    hook(board_pos.x + 56, board_pos.y + board.y, -1, board_lift, 1.4, 0.7);
    hook(relay_pos.x + relay.x / 2, relay_pos.y, 1, relay_lift, 1.2, 0.6);
    hook(relay_pos.x + relay.x / 2, relay_pos.y + relay.y, -1, relay_lift, 1.2, 0.6);
}

// Side walls and an end stop with an opening for the wires. A rib of the lid holds the socket down.
module jack_cradle() {
    t = 1.6; h = 7;
    for (s = [-1, 1]) {
        translate([jack_x, jack_y + s * (jack.y / 2 + gap + t / 2) - t / 2, 0]) cube([14, t, floor_t + h]);
        translate([W - wall - 4, jack_y + s * (jack_tip_w / 2 + gap + t / 2) - t / 2, 0]) cube([4 + eps, t, floor_t + h - 1]);
        translate([jack_x - gap - 2, jack_y + s * (jack.y / 2 + gap + t - 2.3) - 2.3, 0]) cube([2, 4.6, floor_t + h]);
    }
}

module lid() {
    z0 = tray_h;
    difference() {
        union() {
            // plate with chamfered front edge
            hull() {
                translate([0, 0, z0]) rounded([W, H], radius, lid_t - 1);
                translate([1, 1, z0]) rounded([W - 2, H - 2], radius - 1, lid_t);
            }
            // alignment lips, only where there is space
            for (y = [wall + gap, H - wall - gap - 1.5]) translate([88, y, z0 - 2]) cube([40, 1.5, 2 + eps]);
            for (x = [wall + gap, W - wall - gap - 1.5]) translate([x, 13, z0 - 2]) cube([1.5, 20, 2 + eps]);
            // closes the slot above the LED cable
            translate([W - wall, cable_y - cable_d / 2 + 0.2, cable_z + cable_d / 2]) cube([wall, cable_d - 0.4, z0 - cable_z - cable_d / 2 + eps]);
            // rib that holds the 12 V socket down
            translate([jack_x + 6, jack_y - 4, floor_t + jack.z + 0.4]) cube([3, 8, z0 - floor_t - jack.z - 0.4 + eps]);
            // display: corner rims and bosses for the clamp
            translate([disp_c.x, disp_c.y, z0]) {
                for (mx = [0, 1], my = [0, 1]) mirror([mx, 0]) mirror([0, my]) difference() {
                    translate([disp.x / 2 - 4, disp.y / 2 - 4, -2.6]) cube([4 + gap + 1.4, 4 + gap + 1.4, 2.6 + eps]);
                    translate([0, 0, -5]) cube([disp.x / 2 + gap, disp.y / 2 + gap, 10]);
                }
                for (s = [-1, 1]) translate([0, s * disp_boss_dy, -disp_boss_h]) cylinder(d = 8.5, h = disp_boss_h + eps);
            }
        }
        for (s = screws) translate([s.x, s.y, 0]) cylinder(d = screw_d, h = D + 1);
        // display window, widening to the front
        translate([disp_c.x, disp_c.y + disp_window_dy, z0]) hull() {
            translate([-disp_window.x / 2, -disp_window.y / 2, -1]) cube([disp_window.x, disp_window.y, 1.8]);
            translate([-disp_window.x / 2 - 1.5, -disp_window.y / 2 - 1.5, lid_t]) cube([disp_window.x + 3, disp_window.y + 3, 1]);
        }
        for (s = [-1, 1]) translate([disp_c.x, disp_c.y + s * disp_boss_dy, z0 - disp_boss_h - 1]) cylinder(d = insert_d, h = disp_boss_h + 1.6);
        for (y = button_y) translate([button_x, y, 0]) cylinder(d = button_d, h = D + 1);
    }
}

// Presses the four corners of the display module against the lid
module clamp() {
    t = 2.5; ly = 2 * disp_boss_dy + 9;
    translate([disp_c.x, disp_c.y, tray_h - disp_boss_h - t]) {
        difference() {
            translate([-disp.x / 2, -ly / 2, 0]) cube([disp.x, ly, t]);
            translate([-9, -15.2, -1]) cube([18, 30.4, 10]);
            for (s = [-1, 1]) translate([0, s * disp_boss_dy, -1]) cylinder(d = screw_d, h = 10);
        }
        for (x = [-1, 1], y = [-1, 1]) translate([x * 11 - 1.75, y * 11 - 1.75, t - eps]) cube([3.5, 3.5, disp_boss_h - disp_thick]);
    }
}

// Dummies with the measured sizes, to look at and to check for collisions
module parts_in_tray() {
    translate([board_pos.x, board_pos.y, floor_t + board_lift]) {
        color("green") cube(board);
        color("dimgray") translate([8, -2.6, 4]) cube([28, 52.6, 11]);
        color("silver") translate([18, -usb_overhang, 5.6]) cube([8, 6, 3]);
        color("darkgreen") translate([7, 7, 5 - board_lift]) cube([56, 36, board_lift - 5]);
    }
    translate([relay_pos.x, relay_pos.y, floor_t + relay_lift]) {
        color("black") cube(relay);
        color("royalblue") translate([12, 3, 1.6]) cube([38, 20, relay_h - 1.6]);
    }
    color("#333") hull() {
        translate([jack_x, jack_y - jack.y / 2, floor_t]) cube([14, jack.y, jack.z]);
        translate([W - wall - 1, jack_y, floor_t + jack.z / 2]) rotate([0, 90, 0]) cylinder(d = jack_tip_w, h = 1 - eps);
    }
    color("silver") translate([W - wall, jack_y, floor_t + jack.z / 2]) rotate([0, 90, 0]) cylinder(d = 8, h = 4.5);
}

module parts_in_lid() {
    translate([disp_c.x, disp_c.y, tray_h]) {
        color("navy") translate([-disp.x / 2, -disp.y / 2, -disp_thick]) cube([disp.x, disp.y, 1.2]);
        color("black") translate([-disp.x / 2, -8.5, -1.8]) cube([disp.x, 16, 1.8 - eps]);
        color("gold") translate([-6, 7.5, -disp_depth]) cube([12, 5, disp_depth - disp_thick]);
    }
    for (i = [0, 1]) translate([button_x, button_y[i], 0]) color(i == 1 ? "red" : "#222") {
        translate([0, 0, D + eps]) cylinder(d = 14, h = 2);
        translate([0, 0, tray_h - button_depth]) cylinder(d = 11.8, h = button_depth + lid_t);
        translate([0, 0, tray_h - 3]) cylinder(d = button_nut_d, h = 3 - eps, $fn = 6);
    }
}

module lid_print() { translate([0, H, D]) rotate([180, 0, 0]) children(); }

if (part == "tray") tray();
else if (part == "lid") lid_print() lid();
else if (part == "clamp") translate([0, 0, -(tray_h - disp_boss_h - 2.5)]) clamp();
else if (part == "fit_test") lid_print() intersection() { lid(); translate([85, 5, 0]) cube([51, H - 10, 50]); }
else if (part == "check_tray") intersection() { tray(); union() { parts_in_tray(); parts_in_lid(); clamp(); } }
else if (part == "check_lid") intersection() { union() { lid(); clamp(); } union() { tray(); parts_in_tray(); } }
else if (part == "check_clamp") intersection() { union() { lid(); clamp(); } parts_in_lid(); }
else if (part == "check_parts") intersection() { parts_in_tray(); parts_in_lid(); }
else {
    tray(); parts_in_tray();
    translate([0, 0, 45]) { color("lightgray", 0.6) lid(); parts_in_lid(); color("orange") clamp(); }
}
