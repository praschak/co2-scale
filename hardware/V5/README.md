# CO₂ scale • PETG prototype 05 • adhesive flat anti-slip pads

Mechanical prototype for an A1 mini. The 20 kg marking belongs to the cell alone. The printed assembly has no verified load rating. A true 20 kg payload plus deck hardware exceeds the nominal sensor capacity. If the fitted cylinder approaches that weight, use a rated platform with headroom.

Only the base STL has changed since V4. Use the same coupon, deck and upper spacer. The STEP assembly includes four nominal flat anti-slip pads for reference. Do not print these. For an already printed V3 or V4 base the same pads can be mounted without reprinting. Use the centers shown in Feet.png.

## 1   Confirm the hardware

Try a clean M4 × 0.7 machine screw gently by hand in all four holes before assembly. It should turn several full revolutions freely with clear engagement. An M3 sliding through does not prove M4. Stop if smooth, loose or resistant. Do not tap, drill, or force the cell.

Use four M4 × 16 socket cap screws (head Ø7 × 4) with one flat Ø8 × 0.8 washer each. The nominal thread engagement is 8.6 mm. Verify against the actual bar before tightening. The outer faces have straight Ø9.4 × 5.4 deep recesses. Avoid cone-head screws.

Print 00-Fit.stl first. Test the same coupon on each end separately, with its 19 × 12 raised pad touching the metal. Both screws must start without pulling the holes into alignment. Check 10.3 mm hole spacing, 4.8 clearance bores, flush heads and unobstructed wires. The pad must touch bare metal only. Inspect for PETG sag inside the recesses. Stop and adjust if necessary.

## 2   Print

Use your filament's PETG profile, a clean compatible plate, dry filament, 0.4 nozzle and 0.20 layers. Start with 5 walls, 6 top and bottom layers and 35–40% gyroid. Use solid infill locally around the two mounting holes and raised pad if possible. Keep the STLs as oriented. The deck sits on its flat underside with its integral lip pointing up. The base and coupon sit with the screw heads facing down. Print the small spacer solid. Preview bridging across the short counterbore shoulders. Use the coupon to check whether the filament needs local support. Keep the main cavity support-free. Reject warped parts.

Print 01-Base-Stopper.stl, 02-RimDeck.stl and 03-UpperSpacer.stl once each. Check the widest diameter of the bottom 10 mm of the actual cylinder including its boot. It must fit freely in the 120 mm opening. The lip has a 4 mm wall and rounded top edges. A 110 mm foot can move about 5 mm from center. The lip limits sliding only. Including the uncompressed pads, the bottle stands about 40.75 mm above the cabinet floor. The rim reaches about 50.75 mm.

## 3   Flat anti-slip pads

Use four identical flat transparent FISHBULL Rutsch- und Lärmstopper from the 40-piece set, Sonderpreis Baumarkt 210080017. Use only the flat pads and keep the domed ones aside. The shop specifies Ø13 × 4 mm for the flat version. The package photo shows Ø10 and heights of 3 and 4 mm. The marked areas accommodate both diameters. Heights shown assume a 4 mm pad before compression. Check the actual pads and their compression under load. The shop gives no verified continuous load rating for this application.

https://www.sonderpreis-baumarkt.de/renovieren-und-wohnen/haushaltsbedarf/wohnen/stopper-und-gleiter/rutsch--und-laermstopper-210080017.html

Print bottom down. Leave the 1.3 mm wide, 0.6 mm deep circular marks free of supports. Each mark outlines a flat Ø14.4 land. The groove goes around the pad. Dry-fit before sticking. Position the four centers at x and y ±39.5 from the disk center, a 79 mm square with the USB opening at the back. Keep the bottom bolt heads accessible. Use a clean, smooth, dry, grease-free surface and follow the adhesive instructions. Press each pad firmly. Verify full contact, no rocking and no lifting at the edges on the cabinet floor. Do not stack pads. Check adhesion and compression again after the load test. Test for sliding on the actual shelf with an inert weight before use. If it slides easily, switch to non-slip pads. Maintain an independent cylinder restraint.

## 4   Assemble

1. Stand the base on a flat surface with the USB notch away from you. Fasten the wired end to the left pad from below. Keep the figure-eight opening horizontal through the sides and the screw axes vertical. Follow any manufacturer force arrow. No arrow was clear in the photos. Check the gauge coating and cables are free.
2. Dry-fit the real USB plug before final attachment. The XIAO sits at the rear with its socket facing the 18-wide open slot. The HX711 sits to the left with E+/E− toward the left. Both use removable insulating electronics mounting tape on the raised lands, nominally 1 thick. Keep solder joints clear. Two square posts beside the XIAO are optional anchors for a loose harness tie. Keep wires away from the moving deck and provide external cable strain relief.
3. For the proposed XIAO ESP32-C6, use 3V3 to VCC, GND to GND, D4/GPIO22 to DT, D5/GPIO23 to SCK. Verify the actual board variant. Use USB power. Verify the sensor wire assignment with its supplier before soldering. Typical red/black are E+/E−, green/white A+/A−. Leave B unused.
4. Place the loose 19 × 12 × 4 spacer over the two holes in the right end. Set the deck on the spacer with the lip facing up. Align both holes over the spacer. Insert the remaining screws from above. Snug evenly without crushing plastic or twisting the beam. Only the cell joins the two halves. Check the gap all around. The assembly is neither waterproof nor overload protected.

## 5   Bench test before installing

Weigh the complete fitted cylinder and regulator separately to establish the target gross weight. Allow for the deck, spacer and fasteners in the sensor load. Use stable inert test weights first. Check stability, bending, screw seating and the unloaded zero. Calibrate using zero and a known mass near the intended working load. Increase gradually to working weight, checking the deck stays clear of the rim throughout. Repeat centrally and slightly off center. Log a steady weight over 72 hours and check zero again after unloading. Investigate rubbing, settling or drift approaching the expected daily consumption before relying on readings. Stop if the rim gap closes anywhere, the PETG takes a permanent set, the hardware loosens, or any cracking appears. Recheck after a week. These checks cannot certify long-term structural safety.

Keep the cylinder upright and independently restrained against tipping without transferring its weight to the restraint. Check the added ~40.75 height, hose slack, hinge, regulator, door and plug clearance. Keep the electronics dry. Never use this prototype as a gas safety device or leak detector.

## Editing

Run python scale.py with CadQuery 2.7.0 in a fresh directory to regenerate STL and STEP files. Layout.png is a static illustration. The source checks solid validity, opposite edge pairs in the STL files and nominal component interference. Physical fit, PETG creep and load performance remain untested.
