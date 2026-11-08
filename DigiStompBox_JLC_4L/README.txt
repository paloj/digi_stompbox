DIGI STOMPBOX - KiCad 10 starter project
Target MCU: MIMXRT1064DVL6B

OPEN
Extract the entire folder, then open DigiStompBox_JLC_4L.kicad_pro in KiCad 10.
Keep the .kicad_pro, .kicad_pcb, .kicad_sch and .kicad_dru together with the
same basename. The schematic and PCB are intentionally empty. No MCU symbol,
footprint, board outline, copper plane, or circuit has been placed or verified.

STACKUP
Nominal board thickness: 1.6 mm. Finish: ENIG.
F.Cu      signal/components         0.0350 mm copper
Prepreg   FR4 7628, Er 4.4          0.2104 mm
In1.Cu    L2_GND, power type        0.0152 mm copper
Core      FR4, Er 4.6              1.0650 mm
In2.Cu    L3_PWR_SLOW, mixed type   0.0152 mm copper
Prepreg   FR4 7628, Er 4.4          0.2104 mm
B.Cu      signal                   0.0350 mm copper

This preserves the discussed JLC04161H-7628 nominal layer dimensions.
Their copper/dielectric sum is 1.5862 mm, not exactly 1.6000 mm. Solder mask
is provisionally 0.010 mm per side, giving a detailed total of 1.6062 mm.
The general board thickness remains nominally 1.6 mm. Do not automatically
redistribute dielectric thickness to force an exact total: confirm the actual
fabrication stackup and mask properties before impedance calculation.

GLOBAL CONSTRAINTS (mm)
Track minimum 0.09; clearance minimum 0.09.
Via diameter minimum 0.25; drilled hole minimum 0.15.
Via annular ring minimum 0.05 (permits the 0.25/0.15 escape via).
Copper-edge clearance 0.30; copper-hole clearance 0.20; hole-hole gap 0.25.
Microvias and blind/buried vias are disabled and explicitly prohibited by DRC.
Mask expansion is 0; vias are tented on both sides; no global BGA mask expansion.

NET CLASSES (mm)
Name             Clearance  Width  Via diameter/drill
Default          0.15       0.20   0.60/0.30
SIGNAL           0.15       0.20   0.60/0.30
BGA_ESCAPE       0.09       0.09   0.25/0.15
AUDIO_DIGITAL    0.15       0.20   0.45/0.20
AUDIO_ANALOG     0.20       0.25   0.60/0.30
SDIO             0.15       0.20   0.45/0.20
USB_HS           0.15       0.20*  0.45/0.20
PWR_LOW          0.15       0.30   0.60/0.30
PWR_3V3          0.15       0.50   0.60/0.30
PWR_5V           0.20       0.75   0.80/0.40
USB_VBUS         0.20       1.00   0.80/0.40

Assign nets explicitly in Board Setup > Net Classes, or use schematic net
class directives. No broad automatic assignments are included. Unassigned
nets use Default. Power widths are starting values, not current ratings.

*USB_HS geometry is PROVISIONAL: track/differential width 0.20 mm, pair gap
0.20 mm, pair via gap 0.25 mm. These are editor placeholders, NOT calculated
90-ohm geometry. Before routing USB, create a USB_90R differential tuning
profile using F.Cu over In1.Cu, calculate width/gap from the confirmed stackup,
validate with JLCPCB, and assign the profile to USB_HS. No unverified tuning
profile is included. Avoid vias where practical. Use paired net names such
as USB_D+ and USB_D-. The active skew rule checks each USB_HS pair separately
and limits mismatch to 0.127 mm. Impedance is not verified by this template.

PREDEFINED ROUTING SIZES (mm)
Tracks: 0.09, 0.10, 0.15, 0.20, 0.25, 0.30, 0.40, 0.50, 0.75, 1.00, 1.50.
Vias: 0.25/0.15, 0.35/0.20, 0.45/0.20, 0.60/0.30, 0.80/0.40, 1.00/0.50.
The leading zero entries in the project mean 'use net class' in KiCad.

GROUND AND LOCAL BGA ESCAPE
L2 rejects all routed tracks and rejects zones whose net is not GND.
Through vias and pads can traverse L2. Once the enclosure outline is known,
draw it on Edge.Cuts and add a continuous GND zone on In1.Cu; avoid splits.
Layer naming and DRC restrictions do not create a plane automatically.
Ordinary zone clearance defaults to 0.20 mm. When creating zones, use about
0.20 mm minimum copper width, 0.25 mm thermal gap and 0.30 mm spoke width.

Keep functional nets in their normal classes. Do not assign every MCU net
to BGA_ESCAPE: net class clearance applies along the whole net. For local
escape clearance, create a tightly bounded rule area named BGA_ESCAPE and
enable the commented local clearance rule in the .kicad_dru file. Fine trace
widths and vias can already be selected from the routing presets. The area
is intentionally absent until MCU placement is known. Validate the package
and fanout before committing to fabrication; fine features may require a
different JLC fabrication option or pricing.

VALIDATION
KiCad 10.0.6 native board parser/writer accepted the PCB and physical stackup.
KiCad CLI parsed the project, schematic, PCB and custom rules.
Schematic ERC: 0 violations.
PCB DRC: 1 expected error: no board outline on Edge.Cuts.
PCB/schematic parity: 0 issues. Unconnected items: 0.
This is a valid empty starter, not a fabrication-ready design.
The included JSON reports record those checks.

A separate temporary PCB with deliberate errors confirmed that KiCad applies
0.09 mm minimum track, 0.25 mm minimum via, 0.15 mm minimum drill, Default's
0.15 mm clearance, and the prohibition on routing L2. Those test objects are
not included in the delivered PCB. Project JSON and all 11 classes were
checked after native validation.

REFERENCES
KiCad 10 Board Setup, net classes, tuning profiles and custom rule syntax:
https://docs.kicad.org/10.0/en/pcbnew/pcbnew.html
JLCPCB stackup selection and impedance calculator:
https://jlcpcb.com/impedance

The setup follows the values requested in the prior Digi StompBox discussion.
USB geometry, BGA footprint/fanout and the manufacturer's final order-specific
capabilities remain design work to complete before fabrication.
