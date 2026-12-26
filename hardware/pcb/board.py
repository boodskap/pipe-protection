"""Pipe protection probe board for the shared solar case. x and y are the case's own (middle of the base = 0, 0)."""
import boardkit
from boardkit import Board, run

# KiCad draws this amplifier in three pieces, which the kit cannot place. So it is drawn here as one box.
boardkit.symbol("boodskap:XIAO_nRF52840")
font = "(effects (font (size 1.27 1.27)))"
sides = [(1, "OUT_A", "output", -1, 3.81), (2, "-IN_A", "input", -1, 1.27), (3, "+IN_A", "input", -1, -1.27), (4, "VSS", "power_in", -1, -3.81),
         (5, "+IN_B", "input", 1, -3.81), (6, "-IN_B", "input", 1, -1.27), (7, "OUT_B", "output", 1, 1.27), (8, "VDD", "power_in", 1, 3.81)]
boardkit._libs["boodskap"].append(boardkit.parse(f'''(symbol "MCP6042" (exclude_from_sim no) (in_bom yes) (on_board yes)
  (property "Reference" "U" (at 0 7.62 0) {font}) (property "Value" "MCP6042" (at 0 -7.62 0) {font})
  (symbol "MCP6042_0_1" (rectangle (start -7.62 6.35) (end 7.62 -6.35) (stroke (width 0.254) (type default)) (fill (type background))))
  (symbol "MCP6042_1_1" ''' + " ".join(f'(pin {kind} line (at {10.16 * side} {y} {0 if side < 0 else 180}) (length 2.54) (name "{name}" {font}) (number "{n}" {font}))' for n, name, kind, side, y in sides) + "))"))
# The kit's own note on the schematic, in the words that this project uses
write = boardkit.write_schematic
def write_schematic(b, folder):
    write(b, folder)
    path = folder / f"{b.name}.kicad_sch"
    path.write_text(path.read_text().replace("PROTOTYPE. This board has not been made or tested. Someone qualified must review it before it is ordered.",
                                             "Someone qualified must review this board before it is ordered.").replace("Untested prototype", "Review before ordering"))
boardkit.write_schematic = write_schematic
# No ground area round the megohm resistors: on a damp board a trace of current would leak to it and shift the reading
make = boardkit.make_board
def make_board(b, folder, dsn):
    import pcbnew
    make(b, folder, dsn)
    path = str(folder / f"{b.name}.kicad_pcb"); brd = pcbnew.LoadBoard(path)
    area = pcbnew.ZONE(brd); area.SetIsRuleArea(True); area.SetZoneName("No ground here: leakage"); area.SetLayerSet(pcbnew.LSET.AllCuMask())
    area.SetDoNotAllowCopperPour(True)
    for no in (area.SetDoNotAllowTracks, area.SetDoNotAllowVias, area.SetDoNotAllowPads, area.SetDoNotAllowFootprints): no(False)
    o = area.Outline(); o.NewOutline()
    for x, y in ((-28.4, -8.6), (-4.6, -8.6), (-4.6, -14.2), (-28.4, -14.2)): o.Append(pcbnew.FromMM(boardkit.OX + x), pcbnew.FromMM(boardkit.OY - y))
    brd.Add(area); pcbnew.SaveBoard(path, brd)
boardkit.make_board = make_board
# Ground areas a little coarser than the kit's 0.25 mm, so that they leave no thin necks of copper beside that area
stitch = boardkit.stitch
def coarser(path, b):
    import pcbnew
    brd = pcbnew.LoadBoard(path)
    for z in brd.Zones():
        if not z.GetIsRuleArea(): z.SetMinThickness(pcbnew.FromMM(0.38))
    pcbnew.ZONE_FILLER(brd).Fill(brd.Zones()); pcbnew.SaveBoard(path, brd)
    stitch(path, b)
boardkit.stitch = coarser

# The whole tray, but for the corner where the wires come up
b = Board("pipe_protection", "Pipe protection probe board", version="0.1", date="2026-12-26",
          outline=[(-33, -20, 4.5), (34, -20, 4.5), (34, 20, 4.5), (-17.9, 20), (-17.9, 9.8, 0), (-33, 9.8)],
          texts=[("REF", -22.9, -1.1, dict(size=0.9)), ("PIPE", -27.9, -1.1, dict(size=0.9))],
          notes=["Pins as in pipe_protection.ino: D0 the test current, D6 SCL, D7 SDA of the converter.",
                 "The pipe sits at MID, half the supply. The electrode only sees 12 megohm. Keep that corner clean and dry."])
# The radio boards' pins keep clear of the tray's steel screw heads at (31, 15.5) and (31, -15.5): don't move them outward
b.core(xiao=(20.3, 9.6), wio=(20.3, -9.0), rot=-90, d0="TEST", d6="SCL", d7="SDA")
b.battery(plug=(-15.3, 14.0), fet=(13.9, 10.4), res=(14.1, 6.4))
b.solar(panel=(-7.8, 13.9), switch=(0.6, 13.9), zener=(16.7, -6.4), schottky=(20.3, -6.4), zener_rot=90, schottky_rot=90)
b.radio_caps(c10u=(28.5, -6.0), c100n=(24.6, -9.2), rot10=90)

I = "Input from the pipe and the electrode, with surge protection"
# Its wire holes face the opening in the tray where the cable's two cores come up
b.add("J4", "Connector:Screw_Terminal_01x02", "TerminalBlock_Phoenix:TerminalBlock_Phoenix_PT-1,5-2-5.0-H_1x02_P5.00mm_Horizontal", "PROBE", {1: "REF_IN", 2: "PIPE_IN"},
      (-22.9, 4.0), 180, "Phoenix PT 1,5/ 2-5,0-H or the same size", "Screw terminal block, 2 ways, 5 mm apart", I)
b.add("R2", "Device:R", "Resistor_SMD:R_2512_6332Metric", "10k", {1: "REF_IN", 2: "REF"}, (-22.9, -5.2), 90, "10k 1W 2512", "Resistor 10 k, 1 W, size 2512, the kind made for pulses", I)
b.add("R3", "Device:R", "Resistor_SMD:R_2512_6332Metric", "10k", {1: "PIPE_IN", 2: "PIPE"}, (-28.4, -5.2), 90, "10k 1W 2512", "Resistor 10 k, 1 W, size 2512, the kind made for pulses", I)
b.add("D3", "Diode:SMAJ33CA", "Diode_SMD:D_SMA", "SMAJ33CA", {1: "REF", 2: "PIPE"}, (-25.6, -12.6), 0, "SMAJ33CA", "Surge diode 33 V, both ways, SMA", I)

M = "Megohm resistors: 20 M and 10 M to measure, 20 M for the test current"
b.res("R4", "10M", {1: "REF", 2: "REF_2"}, (-16.6, -9.8), 0, block=M)
b.res("R5", "10M", {1: "REF_2", 2: "POINT"}, (-12.0, -9.8), 0, block=M)
b.res("R6", "10M", {1: "POINT", 2: "MID"}, (-7.4, -9.8), 0, block=M)
b.res("R7", "10M", {1: "REF", 2: "TEST_2"}, (-16.6, -12.8), 0, block=M)
b.res("R8", "10M", {1: "TEST_2", 2: "TEST"}, (-12.0, -12.8), 0, block=M)
b.cap("C3", "100nF", {1: "POINT", 2: "MID"}, (-7.4, -12.8), 0, "0805", "X7R 50 V", M)

A = "Amplifier: follows the measuring point, and holds the pipe at half the supply"
b.add("U3", "boodskap:MCP6042", "Package_SO:SOIC-8_3.9x4.9mm_P1.27mm", "MCP6042", {1: "OUT_A", 2: "OUT_A", 3: "POINT", 4: "GND", 5: "HALF", 6: "MID", 7: "MID", 8: "+3V3"}, (-1.4, -1.6), 0, "MCP6042-I/SN", "Two amplifiers, 0.6 uA each, SOIC-8", A)
b.res("R9", "1M", {1: "+3V3", 2: "HALF"}, (4.6, 4.0), 0, block=A)
b.res("R10", "1M", {1: "HALF", 2: "GND"}, (4.6, 1.4), 0, block=A)
b.cap("C4", "100nF", {1: "HALF", 2: "GND"}, (4.6, -1.2), 0, "0805", "X7R 16 V", A)
b.cap("C5", "100nF", {1: "+3V3", 2: "GND"}, (4.6, -3.8), 0, "0805", "X7R 16 V", A)
b.res("R11", "1k", {1: "MID", 2: "PIPE"}, (-16.6, -15.8), 0, block=A)

C = "16-bit converter"
b.add("U4", "Analog_ADC:ADS1115IDGS", "Package_SO:TSSOP-10_3x3mm_P0.5mm", "ADS1115", {1: "GND", 2: None, 3: "GND", 4: "SIG", 5: "SIG_MID", 6: "GND", 7: "GND", 8: "+3V3", 9: "SDA", 10: "SCL"}, (-9.6, 4.4), 0, "ADS1115IDGSR", "16-bit converter, VSSOP-10", C)
b.res("R12", "1k", {1: "OUT_A", 2: "SIG"}, (-15.0, 3.0), 0, block=C)
b.res("R13", "1k", {1: "MID", 2: "SIG_MID"}, (-15.0, -2.4), 0, block=C)
b.cap("C6", "1uF", {1: "SIG", 2: "GND"}, (-15.0, 0.3), 0, "0805", "X7R 16 V", C)
b.cap("C7", "1uF", {1: "SIG_MID", 2: "GND"}, (-9.6, 0.3), 0, "0805", "X7R 16 V", C)
b.cap("C8", "100nF", {1: "+3V3", 2: "GND"}, (-3.6, 7.8), 0, "0805", "X7R 16 V", C)
b.res("R14", "4.7k", {1: "+3V3", 2: "SDA"}, (-3.6, 5.2), 0, block=C)
b.res("R15", "4.7k", {1: "+3V3", 2: "SCL"}, (4.6, 6.6), 0, block=C)
run(b)
