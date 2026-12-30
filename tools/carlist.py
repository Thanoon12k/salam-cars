#!/usr/bin/env python3
"""The vehicles themselves (original shapes; no real makes). usage: carlist.py [names]"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from cars import *
def rear_pair(P, S, z0, z1, y0, y1, s, white=True):       # reversing lamp and indicator in one frame
    a, b = sorted((s * z0, s * z1)); m = (a + b) / 2; lamp(P, S, box_xy(a, m - .004, y0, y1, .008), -1, "white" if s < 0 and white else "indicator", inner=False); lamp(P, S, box_xy(m + .004, b, y0, y1, .008), -1, "indicator" if s < 0 and white else "white", inner=False)
def gate(P, S, z, y0, y1, handle=None):                   # tailgate shut line
    P.raw("black", *S.seam(dense([(-z, y1), (-z, y0 + .05), (-z + .05, y0), (z - .05, y0), (z, y0 + .05), (z, y1)], .05, False), "x", -1, .008))
    if handle: P.raw("trim", *S.patch(box_xy(-.10, .10, handle - .02, handle + .02, .015), "x", -1, .012, .05, .015))
def mir(q, s): return [(s * a, b) for a, b in (q if s > 0 else q[::-1])]
def d_salam(P, S, c, w):           # small hatch: lamps with a clipped lower corner, one body-colour bar off centre, black bumpers
    y = .60
    for s in (-1, 1):
        lamp(P, S, rounded(mir([(.40, y), (.53, y), (.59, y + .05), (.59, y + .135), (.40, y + .135)], s), .012), 1); lamp(P, S, rounded(mir([(.605, y + .045), (.655, y + .075), (.655, y + .13), (.605, y + .13)], s), .008), 1, "indicator", inner=False)
        lamp(P, S, rounded(mir([(.40, .70), (.46, .62), (.64, .62), (.64, .84), (.40, .84)], s), .012), -1, "taillight", inner=False); a, b = sorted((s * .52, s * .62)); P.raw("indicator", *S.patch(box_xy(a, b, .635, .69, .01), "x", -1, .024, .05, .014)); a, b = sorted((s * .425, s * .505)); P.raw("white", *S.patch(box_xy(a, b, .70, .75, .01), "x", -1, .024, .05, .014))
        P.raw("indicator", *S.patch(box_xy(1.52, 1.58, .60, .635, .01), "z", s, .006, .05, .01))
    grille(P, S, box_xy(-.385, .385, y + .005, y + .13, .02), 1, 7, "trim", frame="trim"); P.raw("paint", *S.patch(box_xy(-.33, -.12, y + .012, y + .123, .006), "x", 1, .016, .05, .016))
    bumper(P, S, 1, .36, .53, w, c["x1"], "trim", .05); bumper(P, S, -1, .37, .54, w, c["x0"], "trim", .05); plate(P, S, .445, 1, .055); plate(P, S, .70, -1); gate(P, S, .66, .575, .86)
def d_ahmad(P, S, c, w):           # long boxy saloon with twin round lamps, chrome and a roof rack
    y = .63
    for s in (-1, 1):
        for z in (.38, .59): q, _ = S.hit("x", (s * z, y + .07), 1); r = .082; V, T = lathe((q.x + .006, y + .07, s * z), "x", [(0, .034), (r * .5, .03), (r * .85, .014), (r, 0)], 24); P.raw("headlight", V, [t[::-1] for t in T]); V, T = lathe((q.x + .004, y + .07, s * z), "x", [(r, .004), (r * 1.1, .014), (r * 1.2, .004), (r * 1.22, -.02)], 24); P.raw("chrome", V, [t[::-1] for t in T])
        a, b = sorted((s * .285, s * .70)); P.raw("black", *S.patch(box_xy(a, b, y - .025, y + .165, .03), "x", 1, .002)); q = [S.hit("x", p, 1)[0] for p in dense(box_xy(a, b, y - .025, y + .165, .03))]; P.raw("chrome", *tube([(h.x + .006, h.y, h.z) for h in q if h is not None], .007, 5, True))
    grille(P, S, box_xy(-.275, .275, y - .025, y + .165, .02), 1, 6, "chrome", 5)
    rack(P, -.98, .02, 1.445, .50); bumper(P, S, 1, .37, .51, w, c["x1"], "chrome", .06); bumper(P, S, -1, .39, .53, w, c["x0"], "chrome", .06); plate(P, S, .44, 1, .065); plate(P, S, .66, -1)
    for s in (-1, 1):
        a, b = sorted((s * .40, s * .72)); lamp(P, S, box_xy(a, b, .60, .74), -1, "taillight", inner=False); q = [S.hit("x", p, -1)[0] for p in dense(box_xy(a - .012, b + .012, .588, .752))]; P.raw("chrome", *tube([(h.x - .006, h.y, h.z) for h in q if h is not None], .008, 5, True)); a, b = sorted((s * .29, s * .375)); lamp(P, S, box_xy(a, b, .612, .728, .01), -1, "white", inner=False); a, b = sorted((s * .38, s * .66)); P.raw("indicator", *S.patch(box_xy(a, b, .545, .59, .012), "x", 1, .01, .05, .012))
def rack(P, x0, x1, y, z):                             # roof rack on four feet
    for s in (-1, 1):
        P.raw("steel", *tube([(x0, y + .11, s * z), (x1, y + .11, s * z)], .012, 6)); P.raw("steel", *tube([(x0, y + .19, s * z), (x1, y + .19, s * z)], .010, 6))
        for x in (x0 + .12, x1 - .12): P.raw("steel", *tube([(x, y - .035, s * (z + .03)), (x, y + .19, s * z)], .010, 6))
    for x in np.linspace(x0, x1, 9): P.raw("steel", *tube([(x, y + .11, -z), (x, y + .11, z)], .009, 6))
    for x in (x0, x1): P.raw("steel", *tube([(x, y + .19, -z), (x, y + .19, z)], .010, 6)); [P.raw("steel", *tube([(x, y + .11, s * z), (x, y + .19, s * z)], .010, 6)) for s in (-1, 1)]
def d_pickup(P, S, c, w):          # the restaurant's pickup
    y = .72
    for s in (-1, 1): a, b = sorted((s * .44, s * .76)); lamp(P, S, rounded([(a, y), (b, y + .02 * (s > 0)), (b, y + .19), (a, y + .15)], .03) if s > 0 else rounded([(a, y), (b, y), (b, y + .15), (a, y + .19)], .03), 1); a, b = sorted((s * .52, s * .74)); P.raw("indicator", *S.patch(box_xy(a, b, .60, .66, .015), "x", 1, .008, .05, .012))
    grille(P, S, rounded([(-.42, y - .01), (.42, y - .01), (.40, y + .16), (-.40, y + .16)], .03), 1, 3, "chrome"); bumper(P, S, 1, .40, .59, w, c["x1"], "trim", .06); bumper(P, S, -1, .44, .58, w, c["x0"], "chrome", .07, .2); plate(P, S, .495, 1, .065); plate(P, S, .51, -1, .075)
    for s in (-1, 1): a, b = sorted((s * .66, s * .78)); lamp(P, S, box_xy(a, b, .74, .94, .02), -1, "taillight", inner=False); rear_pair(P, S, .66, .78, .66, .725, s)
    for z in (-1, 1): P.raw("black", *S.seam(dense([(z * .63, .64), (z * .63, 1.02)], .05, False), "x", -1, .008))
    P.raw("trim", *S.patch(box_xy(-.12, .12, .90, .96, .02), "x", -1, .012, .05, .015))
    # food box on the bed, steel rails; painted and lettered in game
    b0, b1 = c["bed"]; P.raw("white", *rbox((b0 + .10, .70, -.72), (b1 - .10, 1.78, .72), .045, 3)); P.raw("red", *rbox((b0 + .094, 1.12, -.726), (b1 - .094, 1.17, .726), .01)); P.raw("steel", *rbox((b0 + .085, 1.745, -.735), (b1 - .085, 1.77, .735), .01)); P.raw("steel", *rbox((b0 + .085, .70, -.735), (b1 - .085, .73, .735), .01))
    for z in (-.34, .34): P.raw("steel", *rbox((b0 + .08, .84, z - .012), (b0 + .10, 1.62, z + .012), .004))
    P.raw("steel", *rbox((b0 + .072, 1.18, .02), (b0 + .10, 1.24, .14), .008)); P.raw("black", *rbox((b0 + .092, .78, -.003), (b0 + .099, 1.69, .003), 0))
def d_sedan(P, S, c, w):           # modern city saloon
    y = .60
    for s in (-1, 1):
        q = [(.36, y + .02), (.70, y + .06), (.76, y + .16), (.60, y + .15), (.38, y + .09)]; lamp(P, S, rounded([(s * a, b) for a, b in (q if s > 0 else q[::-1])], .03), 1)
        q = [(.36, .77), (.64, .75), (.66, .86), (.44, .84)]; lamp(P, S, rounded(mir(q, s), .03), -1, "taillight", inner=False); rear_pair(P, S, .42, .62, .705, .74, s); a, b = sorted((s * .50, s * .68)); P.raw("black", *S.patch(box_xy(a, b, .34, .42, .03), "x", 1, .008, .02, .02, lim=6)); V, T = lathe((S.hit("x", (s * .59, .38), 1)[0].x + .008, .38, s * .59), "x", [(0, .012), (.03, .008), (.036, 0)], 16); P.raw("headlight", V, [t[::-1] for t in T])
    grille(P, S, rounded([(-.30, y - .06), (.30, y - .06), (.34, y + .075), (-.34, y + .075)], .03), 1, 4, "chrome"); P.raw("black", *S.patch(rounded([(-.44, .30), (.44, .30), (.40, .44), (-.40, .44)], .03), "x", 1, .004)); plate(P, S, .50, 1); plate(P, S, .60, -1)
    P.raw("black", *S.seam([(z, .53 + .02 * abs(z)) for z in np.linspace(-.66, .66, 15)], "x", -1, .007)); P.raw("trim", *S.patch(rounded([(-.5, .40), (.5, .40), (.55, .49), (-.55, .49)], .03), "x", -1, .004))
def suv_d(P, S, c, w):
    y = .80
    for s in (-1, 1): a, b = sorted((s * .47, s * .80)); lamp(P, S, box_xy(a, b, y, y + .19, .04), 1); a, b = sorted((s * .68, s * .80)); lamp(P, S, box_xy(a, b, .87, 1.05, .03), -1, "taillight", inner=False); rear_pair(P, S, .68, .80, .79, .855, s)
    grille(P, S, box_xy(-.44, .44, y - .02, y + .19, .04), 1, 3, "chrome"); bumper(P, S, 1, .44, .70, w, c["x1"], "paint", .06); bumper(P, S, -1, .46, .68, w, c["x0"], "paint", .06); plate(P, S, .57, 1, .06); plate(P, S, .82, -1); gate(P, S, .64, .72, 1.12, .94); P.raw("steel", *tube([(c["x1"] + .09, .46, -.5), (c["x1"] + .10, .45, 0), (c["x1"] + .09, .46, .5)], .035, 10))
    for s in (-1, 1): P.raw("trim", *tube([(-1.75, 1.90, s * .60), (-.6, 1.95, s * .61), (.35, 1.90, s * .60)], .016, 6))
def van_d(P, S, c, w):             # minibus: flat nose
    y = .74
    for s in (-1, 1): a, b = sorted((s * .47, s * .78)); lamp(P, S, box_xy(a, b, y, y + .17, .03), 1); a, b = sorted((s * .62, s * .76)); lamp(P, S, box_xy(a, b, .86, 1.06, .02), -1, "taillight", inner=False); rear_pair(P, S, .62, .76, .78, .845, s); a, b = sorted((s * .52, s * .74)); P.raw("indicator", *S.patch(box_xy(a, b, .66, .715, .012), "x", 1, .008, .05, .012))
    grille(P, S, box_xy(-.43, .43, y + .01, y + .15, .03), 1, 3, "trim"); bumper(P, S, 1, .40, .62, w, c["x1"], "trim", .06); bumper(P, S, -1, .42, .62, w, c["x0"], "trim", .06); plate(P, S, .51, 1, .065); plate(P, S, .70, -1); gate(P, S, .58, .645, 1.13, .84)
def ev_d(P, S, c, w):              # smooth electric saloon: closed nose, thin light bars
    y = .66
    P.raw("trim", *S.patch(rounded([(-.80, y), (.80, y), (.78, y + .035), (-.78, y + .035)], .012), "x", 1, .003)); P.raw("headlight", *S.patch(rounded([(-.77, y + .010), (.77, y + .010), (.76, y + .025), (-.76, y + .025)], .006), "x", 1, .007))
    for s in (-1, 1): q = [(.48, y - .10), (.70, y - .07), (.70, y - .005), (.50, y - .02)]; lamp(P, S, rounded([(s * a, b) for a, b in (q if s > 0 else q[::-1])], .02), 1)
    P.raw("taillight", *S.patch(rounded([(-.68, .90), (.68, .90), (.68, .935), (-.68, .935)], .012), "x", -1, .007)); [rear_pair(P, S, .50, .66, .84, .885, s) for s in (-1, 1)]; P.raw("black", *S.patch(rounded([(-.60, .36), (.60, .36), (.52, .46), (-.52, .46)], .04), "x", 1, .004)); P.raw("trim", *S.patch(rounded([(-.6, .39), (.6, .39), (.62, .49), (-.62, .49)], .03), "x", -1, .004)); plate(P, S, .50, 1); plate(P, S, .66, -1)
def muscle_d(P, S, c, w):          # wide saloon: one upright lamp a side, short fine-barred mouth, one tail lamp across, a single stripe off centre
    y = .66
    for s in (-1, 1):
        lamp(P, S, rounded(mir([(.60, y), (.76, y), (.76, y + .14), (.60, y + .14)], s), .018), 1); a, b = sorted((s * .60, s * .76)); P.raw("indicator", *S.patch(box_xy(a, b, y - .045, y - .015, .008), "x", 1, .012, .05, .012))
        P.raw("steel", *lathe((0, .28, s * .52), "x", [(.034, c["x0"] - .05), (.044, c["x0"] - .05), (.044, c["x0"] + .30), (.034, c["x0"] + .30)], 14)); P.raw("black", *lathe((0, .28, s * .52), "x", [(.034, c["x0"] - .05), (.032, c["x0"] + .06), (0, c["x0"] + .06)][::-1], 14)); P.raw("darkmetal", *tube([(c["x0"] + .28, .28, s * .52), (c["x0"] + .9, .21, s * .44)], .035, 8))
        rear_pair(P, S, .60, .74, .735, .78, s)
    lamp(P, S, rounded([(-.74, .80), (.74, .80), (.74, .90), (-.74, .90)], .02), -1, "taillight", inner=False)
    grille(P, S, rounded([(-.36, y), (.36, y), (.33, y + .10), (-.33, y + .10)], .03), 1, 1, "trim", 15, "steel")
    P.raw("paint", *rbox((1.02, .940, -.34), (1.70, .985, .34), .025, 3)); P.raw("black", *rbox((1.005, .950, -.28), (1.025, .978, .28), .004)); P.raw("black", *S.patch(rounded([(-.62, .36), (.62, .36), (.68, .47), (-.68, .47)], .04), "x", 1, .004)); plate(P, S, .55, 1); plate(P, S, .62, -1)
    for a, b in ((.96, 2.36),): P.raw("white", *S.patch([(a, -.52), (b, -.50), (b, -.40), (a, -.42)], "y", 1, .003, .10, .003))
def coupe_d(P, S, c, w):           # two-door fastback: notched lamps, full-width shelf, ribbed deck
    y = .64
    for s in (-1, 1):
        q = [(.42, y + .02), (.74, y + .02), (.74, y + .13), (.60, y + .13), (.55, y + .085), (.42, y + .085)]; lamp(P, S, rounded([(s * a, b) for a, b in (q if s > 0 else q[::-1])], .012), 1); q = [(.34, .80), (.79, .80), (.79, .87), (.58, .87), (.58, .93), (.34, .93)]; lamp(P, S, rounded([(s * a, b) for a, b in (q if s > 0 else q[::-1])], .012), -1, "taillight", inner=False)
        P.raw("black", *S.patch(rounded([(-1.16, .66), (-.86, .70), (-.90, .86), (-1.10, .86)], .03), "z", s, .003, .05, .012)); P.raw("indicator", *S.patch(box_xy(2.02, 2.12, .58, .615, .01), "z", s, .005, .05, .01)); P.raw("chrome", *rbox((c["x0"] - .06, .25, s * .34 - .05), (c["x0"] + .16, .32, s * .34 + .05), .03, 3))
    for k in range(4): P.raw("trim", *S.patch(box_xy(-.40, .40, y - .03 + k * .045, y - .006 + k * .045, .008), "x", 1, .006, .06, .012))
    for k in range(5): P.raw("black", *S.patch([(-1.98 + k * .09, -.50), (-1.95 + k * .09, -.50), (-1.95 + k * .09, .50), (-1.98 + k * .09, .50)], "y", 1, .002, .08, .004))
    P.raw("trim", *S.patch(rounded([(-.80, .27), (.80, .27), (.74, .36), (-.74, .36)], .03), "x", 1, .018, .06, .03)); plate(P, S, .47, 1, .02); plate(P, S, .62, -1)
def super_d(P, S, c, w):           # low mid-engined car: stacked slit lamps, twin fins, louvred deck
    for s in (-1, 1):
        for k in range(3): q = [(.62 + k * .03, .47 + k * .045), (.88, .485 + k * .045), (.88, .503 + k * .045), (.62 + k * .03, .492 + k * .045)]; P.raw("headlight", *S.patch(rounded([(s * a, b) for a, b in (q if s > 0 else q[::-1])], .006), "x", 1, .010, .02, .014, lim=6))
        a, b = sorted((s * .10, s * .60)); P.raw("black", *S.patch(box_xy(a, b, .295, .365, .03), "x", 1, .010, .02, .02, lim=6)); V, T = lathe((S.hit("x", (s * .66, .74), -1)[0].x - .01, .74, s * .66), "x", [(.045, -.012), (.075, -.02), (.095, 0)], 24); P.raw("taillight", V, T if s > 0 else T); P.raw("taillight", V, [t[::-1] for t in T])
        P.raw("black", *S.patch(rounded([(-.80, .46), (-.52, .52), (-.66, .70), (-.96, .70)], .04), "z", s, .003, .05, .02)); V, T = rbox((-2.10, .76, s * .70 - .015), (-1.55, 1.02, s * .70 + .015), .012); P.raw("paint", [(x + (y - .76) * -.45, y - (max(0, x + 1.75) * .9 if y > .9 else 0), z) for x, y, z in V], T)
    for k in range(8): P.raw("black", *S.patch([(-1.72 + k * .10, -.42), (-1.67 + k * .10, -.42), (-1.67 + k * .10, .42), (-1.72 + k * .10, .42)], "y", 1, .003, .08, .006))
    P.raw("trim", *S.patch(rounded([(-.78, .26), (.78, .26), (.70, .46), (-.70, .46)], .04), "x", -1, .004)); [P.raw("trim", *rbox((c["x0"] - .02, .24, z - .008), (c["x0"] + .30, .42, z + .008), .004)) for z in (-.45, -.22, 0, .22, .45)]; P.raw("chrome", *rbox((c["x0"] - .03, .48, -.12), (c["x0"] + .12, .56, .12), .03, 3)); P.raw("trim", *rbox((c["x1"] - .30, .20, -.62), (c["x1"] + .01, .265, .62), .02)); plate(P, S, .60, -1, 0, .20, .045)
def compact_d(P, S, c, w):         # everyday small saloon
    y = .66
    for s in (-1, 1): q = [(.40, y), (.74, y + .03), (.76, y + .15), (.44, y + .11)]; lamp(P, S, rounded([(s * a, b) for a, b in (q if s > 0 else q[::-1])], .03), 1); q = [(.50, .79), (.70, .77), (.71, .92), (.56, .90)]; lamp(P, S, rounded(mir(q, s), .025), -1, "taillight", inner=False); rear_pair(P, S, .50, .69, .715, .757, s)
    grille(P, S, rounded([(-.34, y - .02), (.34, y - .02), (.37, y + .09), (-.37, y + .09)], .025), 1, 2, "chrome"); P.raw("black", *S.patch(rounded([(-.5, .32), (.5, .32), (.45, .45), (-.45, .45)], .03), "x", 1, .004)); plate(P, S, .53, 1); plate(P, S, .60, -1); P.raw("trim", *S.patch(rounded([(-.66, .43), (.66, .43), (.66, .51), (-.66, .51)], .03), "x", -1, .005))
def truck_d(P, S, c, w):           # light cab-over with a drop-side bed
    y = .80
    for s in (-1, 1): a, b = sorted((s * .48, s * .78)); lamp(P, S, box_xy(a, b, y, y + .16, .03), 1); a, b = sorted((s * .50, s * .76)); P.raw("indicator", *S.patch(box_xy(a, b, y - .075, y - .02, .012), "x", 1, .008, .05, .012))
    grille(P, S, box_xy(-.44, .44, y + .01, y + .15, .02), 1, 3, "trim"); bumper(P, S, 1, .46, .68, w, c["x1"], "white", .06, .34); plate(P, S, .57, 1, .065); x0, x1, W = -2.55, .60, .92
    for z in (-.36, .36): P.raw("darkmetal", *rbox((x0 + .02, .58, z - .04), (1.2, .762, z + .04), .01))
    for x in np.linspace(x0 + .10, x1 - .10, 7): P.raw("darkmetal", *rbox((x - .03, .70, -W + .04), (x + .03, .765, W - .04), .006))
    P.raw("darkmetal", *rbox((x0 - .03, .60, -.88), (x0 + .03, .70, .88), .008)); P.raw("planks", *rbox((x0, .76, -W), (x1, .81, W), .008))
    for z in (-W, W):
        P.raw("paint", *rbox((x0, .74, z - .018), (x1, 1.16, z + .018), .01)); P.raw("steel", *rbox((x0 - .01, 1.15, z - .024), (x1 + .01, 1.18, z + .024), .008))
        for k in range(7): xx = x0 + .16 + k * (x1 - x0 - .32) / 6; P.raw("paint", *rbox((xx - .03, .77, z + np.sign(z) * .012), (xx + .03, 1.14, z + np.sign(z) * .036), .01))
        for xx in (x0 + .7, x1 - .7): P.raw("steel", *rbox((xx - .04, .80, z + np.sign(z) * .014), (xx + .04, .92, z + np.sign(z) * .045), .008))
        P.raw("black", *rbox((x0 + .10, .34, np.sign(z) * .62), (x0 + .13, .74, np.sign(z) * .90), .004)); P.raw("steel", *rbox((-.9, .46, np.sign(z) * .80), (.25, .60, np.sign(z) * .82), .004)); [P.raw("darkmetal", *rbox((x - .015, .48, np.sign(z) * .78), (x + .015, .765, np.sign(z) * .81), .003)) for x in (-.8, -.35, .15)]; V, T = lathe((-1.55, .34, np.sign(z) * .74), "z", [(.40, -.13), (.41, 0), (.40, .13)], 14, .35, 2.8); P.raw("black", V, T); P.raw("black", V, [q[::-1] for q in T]); P.raw("darkmetal", *rbox((-1.57, .72, np.sign(z) * .74 - .02), (-1.53, .765, np.sign(z) * .74 + .02), .003))
    for x in (x0, x1): P.raw("paint", *rbox((x - .018, .74, -W), (x + .018, 1.16, W), .01)); P.raw("steel", *rbox((x - .024, 1.15, -W), (x + .024, 1.18, W), .008))
    P.raw("steel", *tube([(x1, 1.16, -.80), (x1, 2.02, -.80), (x1, 2.02, .80), (x1, 1.16, .80)], .026, 10)); [P.raw("steel", *tube([(x1, 1.16, z), (x1, 2.02, z)], .016, 8)) for z in (-.4, 0, .4)]; P.raw("steel", *tube([(x1, 1.6, -.80), (x1, 1.6, .80)], .016, 8))
    for s in (-1, 1): a, b = sorted((s * .52, s * .84)); P.raw("taillight", *rbox((x0 - .055, .61, a), (x0 - .025, .69, b), .012)); a, b = sorted((s * .43, s * .51)); P.raw("indicator", *rbox((x0 - .055, .61, a), (x0 - .025, .69, b), .012))
    P.raw("trim", *rbox((x0 - .04, .595, -.25), (x0 - .02, .705, .25), .003)); P.raw("plate", *rbox((x0 - .05, .605, -.24), (x0 - .038, .695, .24), .002)); P.raw("steel", *cyl((-.2, .54, .56), "x", .17, .70, 20)); [P.raw("darkmetal", *rbox((x - .02, .36, .38), (x + .02, .72, .60), .004)) for x in (-.42, .02)]; P.raw("darkmetal", *cyl((-1.55, .34, 0), "z", .05, 1.5, 12)); P.raw("darkmetal", *lathe((-1.55, .34, 0), "z", [(.05, -.16), (.15, -.07), (.15, .07), (.05, .16)], 16)); [P.raw("darkmetal", *rbox((-2.0, .40, z - .035), (-1.1, .44, z + .035), .008)) for z in (-.36, .36)]; [P.raw("darkmetal", *rbox((x - .02, .42, z - .02), (x + .02, .60, z + .02), .004)) for z in (-.36, .36) for x in (-1.98, -1.12)]
def moto(name, dirt):
    P = Parts(); t = lambda m, p, w=.02, seg=10: P.raw(m, *tube(p, w, seg)); X0, X1 = -.64, .72; r = .31 if not dirt else .34; up = .10 if dirt else 0
    t("darkmetal", [(.42, .92 + up, 0), (.30, .60 + up, 0), (.22, .32 + up, 0), (-.12, .30 + up, 0), (-.22, .55 + up, 0), (-.30, .74 + up, 0)], .024); t("darkmetal", [(.42, .92 + up, 0), (.05, .78 + up, 0), (-.30, .74 + up, 0), (-.78, .80 + up, 0)], .024)
    for z in (-.10, .10): t("steel", [(-.14, .36 + up * .6, z), (X0, r, z)], .022); t("chrome" if not dirt else "yellow", [(-.60, .40, z), (-.46, .76 + up, z)], .024, 12); t("chrome", [(.46, .98 + up, z * .9), (X1, r, z * .9)], .022, 12); t("darkmetal", [(.60, .62 + up * .5, z * .9), (X1 + .005, r - .02, z * .9)], .032, 12)
    for q in (0, 1): P.raw("darkmetal", *rbox((.415 + q * .10, (.93 if not q else .72) + up * (1 - q * .4), -.125), (.485 + q * .10, (.965 if not q else .755) + up * (1 - q * .4), .125), .012))      # fork yokes
    t("darkmetal", [(.42, .96 + up, 0), (.555, .71 + up * .6, 0)], .030, 12); P.raw("darkmetal", *cyl((-.14, .36 + up * .6, 0), "z", .030, .26, 12)); P.raw("darkmetal", *rbox((-.20, .33 + up * .6, -.05), (-.08, .42 + up, .05), .01))
    [t("steel", [(.455, .955 + up, z), (.46, 1.06 + up, z)], .012, 8) for z in (-.055, .055)]; [t("darkmetal", [(.485, .955 + up, z * .10), (.525, .985 + up, z * .16)], .008, 6) for z in (-1, 1)]; t("darkmetal", [(.47, .955 + up, 0), (.53, 1.005 + up, 0)], .014, 8)
    P.raw("darkmetal", *cyl((-.46, .765 + up, 0), "z", .018, .24, 10)); t("darkmetal", [(-.76, .80 + up, 0), (-.885, .74 + up, 0), (-.885, .62 + up, 0)], .010, 6)
    P.raw("steel", *rbox((-.12, .30 + up, -.13), (.24, .50 + up, .13), .05, 3)); V, T = lathe((0, 0, 0), "y", [(.085, -.12), (.085, .12)], 16); P.raw("steel", [(.16 + p[0] + p[1] * .25, .60 + up + p[1], p[2]) for p in V], T)
    for k in range(7): V, T = cyl((0, 0, 0), "y", .108, .009, 16); P.raw("steel", [(.16 + p[0] + (k * .032 - .1) * .25, .505 + up + k * .032 + p[1], p[2]) for p in V], T)
    P.raw("steel", *cyl((.03, .40 + up, .15), "z", .085, .05, 18)); P.raw("steel", *cyl((.03, .40 + up, -.15), "z", .085, .05, 18))
    if dirt: t("steel", [(.24, .62 + up, .05), (.34, .52 + up, .10), (.20, .44 + up, .17), (-.20, .62 + up, .18), (-.72, .86 + up, .16)], .024); P.raw("chrome", *cyl((-.62, .82 + up, .165), "x", .045, .34, 14))
    else: t("chrome", [(.24, .62, .05), (.34, .48, .08), (.24, .30, .13), (-.20, .27, .16), (-.80, .33, .17)], .026); P.raw("chrome", *cyl((-.60, .305, .17), "x", .042, .44, 14))
    tank = rbox((.00, .80 + up, -.13), (.42, 1.02 + up, .13), .075, 4); P.raw("paint", *tank); P.raw("chrome", *cyl((.24, 1.03 + up, 0), "y", .034, .025, 14)); P.raw("trim", *rbox((-.66, .80 + up, -.115), (.04, .89 + up, .115), .035, 3))
    if dirt: [(P.raw("paint", V, T), P.raw("paint", V, [q[::-1] for q in T])) for V, T in (lathe((X1, r, 0), "z", [(r + .15, -.075), (r + .17, 0), (r + .15, .075)], 16, .75, 2.35), lathe((X0, r + .10, 0), "z", [(r + .15, -.085), (r + .17, 0), (r + .15, .085)], 16, 1.05, 2.75))]; [t("darkmetal", [(.605, r + .30, z * .09), (X1 - .02, r + .155, z * .06)], .008, 6) for z in (-1, 1)]; t("darkmetal", [(-.74, .80 + up, 0), (-.80, r + .24, 0)], .012, 6); [P.raw("paint", *rbox((-.52, .62 + up, z - .008), (-.12, .80 + up, z + .008), .006)) for z in (-.125, .125)]; [P.raw("paint", *rbox((.12, .66 + up, z - .008), (.40, .86 + up, z + .008), .006)) for z in (-.128, .128)]
    else:
        V, T = lathe((X1, r, 0), "z", [(r + .025, -.06), (r + .045, 0), (r + .025, .06)], 20, .55, 2.7); P.raw("paint", V, T); P.raw("paint", V, [q[::-1] for q in T]); V, T = lathe((X0, r, 0), "z", [(r + .03, -.075), (r + .05, 0), (r + .03, .075)], 20, .8, 3.3); P.raw("paint", V, T); P.raw("paint", V, [q[::-1] for q in T]); [P.raw("paint", *rbox((-.44, .56, z - .01), (-.12, .76, z + .01), .02)) for z in (-.12, .12)]
    y = 1.06 + up; t("trim", [(.34, y + .10, -.38), (.42, y + .09, -.22), (.46, y, -.08), (.46, y, .08), (.42, y + .09, .22), (.34, y + .10, .38)], .013)
    for z in (-1, 1): t("rubber", [(.315, y + .10, z * .41), (.375, y + .098, z * .29)], .020, 8); (t("chrome", [(.40, y + .10, z * .25), (.42, y + .27, z * .33)], .006, 6), P.raw("trim", *rbox((.41, y + .24, z * .27), (.43, y + .33, z * .41), .018, 2))) if not dirt else None; P.raw("indicator", *rbox((.50, y - .10, z * .13), (.55, y - .05, z * .19), .015, 2)); P.raw("trim", *rbox((-.05, .34 + up * .6, z * .14), (.02, .36 + up * .6, z * .26), .006))
    V, T = lathe((.55, y - .05, 0), "x", [(0, .055), (.045, .05), (.078, .025), (.084, .01), (.078, -.02), (.04, -.09), (0, -.10)], 22); P.raw("black" if dirt else "chrome", V, [q[::-1] for q in T]); V, T = lathe((.558, y - .05, 0), "x", [(0, .058), (.045, .053), (.074, .028)], 22); P.raw("headlight", V, [q[::-1] for q in T]); P.raw("taillight", *rbox((-.84 - (.13 if dirt else 0), .80 + up - (.05 if dirt else 0), -.05), (-.77 - (.13 if dirt else 0), .87 + up - (.05 if dirt else 0), .05), .012)); P.raw("plate", *rbox((-.90, .60 + up, -.09), (-.89, .72 + up, .09), .002)); write_mdl(name, P.d)
def tractor():
    P = Parts(); t = lambda m, p, w=.025, seg=10: P.raw(m, *tube(p, w, seg)); P.raw("darkmetal", *rbox((-1.0, .55, -.20), (1.35, .85, .20), .05)); P.raw("darkmetal", *rbox((-1.15, .50, -.30), (-.45, 1.0, .30), .08)); P.raw("darkmetal", *cyl((-.80, .75, 0), "z", .12, 1.10, 16)); P.raw("darkmetal", *rbox((1.02, .36, -.58), (1.14, .46, .58), .03)); P.raw("darkmetal", *rbox((.98, .42, -.09), (1.18, .60, .09), .02)); P.raw("darkmetal", *rbox((.20, .80, -.17), (1.32, .96, .17), .03))
    for k in range(4): P.raw("steel", *cyl((.42 + k * .20, .90, .18), "z", .035, .05, 10)); P.raw("steel", *tube([(.42 + k * .20, .90, .20), (.42 + k * .20, .97, .23)], .014, 6))
    P.raw("darkmetal", *rbox((-1.20, .40, -.09), (-1.05, .62, .09), .02)); [P.raw("darkmetal", *tube([(-1.08, .60, z * .10), (-1.0, .58, z * .30)], .026, 8)) for z in (-1, 1)]; [P.raw("darkmetal", *tube([(-1.02, .92, z * .24), (-1.0, 1.31, z * .36)], .022, 8)) for z in (-1, 1)]; [P.raw("darkmetal", *tube([(-1.02, 1.32, z * .48), (-1.47, 1.24, z * .66)], .014, 6)) for z in (-1, 1)]
    P.raw("paint", *rbox((.10, .94, -.27), (1.40, 1.30, .27), .05, 3)); P.raw("white", *rbox((.12, 1.285, -.12), (1.38, 1.318, .12), .012)); P.raw("white", *rbox((.14, 1.24, -.275), (1.36, 1.262, .275), .004)); P.raw("black", *rbox((1.40, .90, -.24), (1.445, 1.27, .24), .02)); [P.raw("chrome", *rbox((1.44, .93 + k * .055, -.23), (1.455, .945 + k * .055, .23), .003)) for k in range(6)]
    for z in (-1, 1):
        [P.raw("black", *rbox((.45 + k * .12, 1.0, z * .262), (.52 + k * .12, 1.20, z * .278), .004)) for k in range(6)]; V, T = lathe((1.45, 1.17, z * .16), "x", [(0, .03), (.045, .025), (.065, 0)], 18); P.raw("headlight", V, [q[::-1] for q in T]); V, T = lathe((-.80, .75, z * .66), "z", [(.80, -.19), (.84, 0), (.80, .19)], 18, .55, 2.55); P.raw("paint", V, T); P.raw("paint", V, [q[::-1] for q in T])
        P.raw("paint", *rbox((-1.05, 1.30, z * .30), (-.35, 1.34, z * .50), .015)); t("darkmetal", [(-1.01, 1.32, z * .44), (-1.05, 2.26, z * .44)], .03); P.raw("taillight", *rbox((-1.50, 1.18, z * .60), (-1.46, 1.26, z * .74), .012)); t("darkmetal", [(-1.0, .55, z * .28), (-1.55, .42, z * .34)], .028); P.raw("trim", *rbox((-.30, .62, z * .20), (.12, .65, z * .50), .01)); P.raw("indicator", *rbox((-.42, 1.33, z * .42), (-.36, 1.40, z * .49), .015))
    P.raw("paint", *rbox((-1.45, 2.25, -.62), (.10, 2.31, .62), .025, 3)); [t("darkmetal", [(.06, 1.24, z * .21), (.0, 2.26, z * .44)], .024) for z in (-1, 1)]; t("darkmetal", [(.95, 1.27, .18), (.95, 1.95, .18), (.90, 2.02, .18)], .032); P.raw("rust", *cyl((.95, 1.58, .18), "y", .055, .40, 14)); P.raw("trim", *rbox((-.86, 1.10, -.24), (-.42, 1.20, .24), .04, 3)); P.raw("trim", *rbox((-.93, 1.14, -.24), (-.82, 1.52, .24), .04, 3)); P.raw("darkmetal", *rbox((-.75, .95, -.12), (-.5, 1.12, .12), .02)); steering(P, -.08, 1.52, 0, .173); P.raw("black", *rbox((.02, 1.18, -.22), (.12, 1.40, .22), .02)); P.raw("darkmetal", *rbox((-1.75, .38, -.05), (-1.1, .44, .05), .01)); write_mdl("tractor", P.d)
def spoked(name, r, w, dirt):
    P = Parts(); h = w / 2; R = r * .80; L = LITE[0]; far = L == 2
    P.raw("rubber", *lathe((0, 0, 0), "z", [(R, -h * .7), (r * .94, -h), (r, 0), (r * .94, h), (R, h * .7)] if far else [(R, -h * .7), (r * .90, -h), (r * .97, -h * .7), (r, 0), (r * .97, h * .7), (r * .90, h), (R, h * .7)], 40), 60)
    P.raw("alloy", *lathe((0, 0, 0), "z", [(R, h * .7), (R * .94, 0), (R, -h * .7)] if far else [(R, h * .7), (R * .95, h * .5), (R * .94, 0), (R * .95, -h * .5), (R, -h * .7)], 40), 50); P.raw("steel", *cyl((0, 0, 0), "z", r * .13, w * 1.1, 16))
    if not far: P.raw("steel", *cyl((0, 0, h * .9), "z", r * .42, .006, 24))
    n = (28, 20, 10)[L]
    for k in range(n): a = 2 * math.pi * k / n; b = a + (.35 if k & 1 else -.35); z = h * .5 * (1 if k & 2 else -1); P.raw("chrome", *tube([(math.cos(a) * r * .12, math.sin(a) * r * .12, z), (math.cos(b) * R * .95, math.sin(b) * R * .95, 0)], (.0022, .0022, .004)[L], (4, 3, 3)[L]))
    n = 26 if dirt else 44
    if L: n = (18 if L == 1 else 0) if dirt else 0
    for k in range(n):
        for s in ((-1, 0, 1) if dirt and not L else (-1, 1)): a = 2 * math.pi * (k + .5 * (s == (1 if L else 0))) / n; c, q = math.cos(a), math.sin(a); d = .016 if dirt else .004; V, T = rbox((r * .97, -.02 if dirt else -.012, s * h * .62 - h * .22), (r + d, .02 if dirt else .012, s * h * .62 + h * .22), .0); P.raw("rubber", [(x * c - y * q, x * q + y * c, z) for x, y, z in V], outer(V, T), 20)
    write_mdl(copy_name(name), P.d, ao=lambda V, N: np.full(len(V), .85))
def outer(V, T):                     # a block standing on the tyre: the light copies leave out the face that touches it
    m = min(v[0] for v in V) + 1e-6; return [t for t in T if not LITE[0] or any(V[i][0] > m for i in t)]
def lugged(name, r, w, n):
    P = Parts(); h = w / 2; R = r * .58; far = LITE[0] == 2; P.raw("rubber", *lathe((0, 0, 0), "z", [(R, -h * .8), (r * .92, -h * .95), (r * .92, h * .95), (R, h * .8)] if far else [(R, -h * .8), (r * .78, -h), (r * .92, -h * .95), (r * .95, 0), (r * .92, h * .95), (r * .78, h), (R, h * .8)], 44), 50); P.raw("white", *lathe((0, 0, 0), "z", [(R, h * .8), (R * .93, h * .2), (R, -h * .8)] if far else [(R, h * .8), (R * .95, h * .6), (R * .92, -h * .6), (R, -h * .8)], 44 if LITE[0] else 40), 50); P.raw("white", *lathe((0, 0, 0), "z", [(0, h * .45), (R * .5, h * .2), (R * .93, h * .3)][::-1] if far else [(0, h * .45), (R * .3, h * .45), (R * .5, h * .2), (R * .93, h * .3)][::-1], 32), 40); P.raw("white", *lathe((0, 0, 0), "z", [(0, -h * .2), (R * .93, -h * .1)], 32), 40)
    for k in range(0 if far else 8): a = 2 * math.pi * k / 8; P.raw("chrome", *cyl((math.cos(a) * R * .22, math.sin(a) * R * .22, h * .47), "z", R * .04, h * .1, 6), 20)
    for k in range(n):
        for s in (-1, 1):
            V, T = rbox((r * .93, -.026 * r / .7, 0), (r * 1.0, .026 * r / .7, h * 1.02), 0 if LITE[0] else .004); T = outer(V, T); a0 = 2 * math.pi * (k + .5 * (s > 0)) / n; W = []
            for x, y, z in V: a = a0 + z / h * .16; W.append((x * math.cos(a) - y * math.sin(a), x * math.sin(a) + y * math.cos(a), z * s))
            P.raw("rubber", W, T if s > 0 else [q[::-1] for q in T], 20)
    write_mdl(copy_name(name), P.d, ao=lambda V, N: np.full(len(V), .85))
CARS = {
 "ev": dict(lean=.04, cush=.08, seath=.01, x0=-2.34, x1=2.36, hw=.94, wx=(-1.42, 1.48), wr=.35, sill=.22, base=(-2.02, 1.32), top=(-1.05, .10), windows=((.335, .593), (.62, .93), (.14, .31)), doors=((.005, .98, 0), (-.92, .005, .06)), drv=.05, details=ev_d, exhaust=0, flap=0, boot=-2.08, topw=.63, shoulder=.08, mirx=-.35,
   belt=[(-2.34, .96), (-2.1, 1.02), (-1.6, 1.01), (.6, .94), (1.4, .90), (2.0, .82), (2.28, .73), (2.36, .64)], roof=[(-1.15, 1.42), (-.5, 1.475), (.0, 1.46), (.2, 1.42)], plan=[(-2.34, .74), (-2.18, .88), (-1.4, 1.0), (1.4, 1.0), (2.0, .94), (2.28, .80), (2.36, .64)]),
 "muscle": dict(lean=.04, cush=.08, seath=.01, x0=-2.50, x1=2.50, hw=.96, wx=(-1.48, 1.56), wr=.37, sill=.24, base=(-1.78, .86), top=(-1.00, .02), windows=((.32, .614), (.648, .93), (.13, .295)), doors=((-.115, .86, 0), (-.98, -.115, .06)), drv=-.05, details=muscle_d, exhaust=0, boot=-1.86, topw=.62, shoulder=.09, crown=[(-2.5, .02), (.8, .03), (2.5, .04)],
   belt=[(-2.50, .96), (-2.3, 1.01), (-1.7, 1.01), (-.9, .97), (.6, .97), (1.0, .96), (2.0, .90), (2.36, .84), (2.50, .77)], roof=[(-1.1, 1.38), (-.5, 1.435), (.0, 1.42), (.1, 1.39)], plan=[(-2.50, .88), (-2.35, .95), (-1.5, 1.0), (-.2, .965), (1.5, 1.0), (2.2, .96), (2.42, .90), (2.50, .84)]),
 "coupe": dict(lean=.04, cush=.08, seath=.01, x0=-2.36, x1=2.42, hw=.95, wx=(-1.42, 1.50), wr=.36, sill=.23, base=(-2.02, .66), top=(-.86, -.10), windows=((.539, .92), (.33, .50)), doors=((-.62, .74, .06),), drv=-.18, details=coupe_d, exhaust=0, rows=(-1.10,), topw=.63, shoulder=.09, mirx=.02, pillar=.06,
   belt=[(-2.36, .95), (-2.2, 1.0), (-1.5, 1.0), (-.6, .93), (.5, .92), (1.2, .90), (2.0, .83), (2.32, .77), (2.42, .70)], roof=[(-.95, 1.31), (-.5, 1.36), (-.1, 1.345), (0, 1.32)], plan=[(-2.36, .88), (-2.2, .955), (-1.4, 1.0), (-.2, .955), (1.4, 1.0), (2.1, .95), (2.34, .88), (2.42, .80)]),
 "super": dict(lean=.18, rake=.50, cush=.08, floor=.05, sc=.90, x0=-2.18, x1=2.30, hw=.98, wx=(-1.24, 1.40), wr=.345, sill=.17, base=(-1.10, 1.16), top=(-.42, .20), windows=((.32, .90),), doors=((-.42, .86, .05),), drv=.14, details=super_d, exhaust=0, winlift=.045, flap=0, aerial=0, rearseat=0, topw=.56, cabw=.80, shoulder=.10, mirx=-.12, seath=-.01, crown=[(-2.18, .03), (-1.2, .06), (1.2, .03), (2.3, .02)],
   belt=[(-2.18, .84), (-1.9, .88), (-1.2, .86), (-.5, .76), (.6, .72), (1.05, .80), (1.45, .83), (1.8, .72), (2.05, .62), (2.22, .52), (2.30, .44)], roof=[(-.5, 1.13), (-.1, 1.17), (.2, 1.15), (.3, 1.13)], plan=[(-2.18, .92), (-1.9, .97), (-1.2, 1.0), (-.3, .93), (.6, .92), (1.4, .985), (2.0, .92), (2.2, .82), (2.30, .70)]),
 "compact": dict(lean=.04, cush=.08, seath=.01, x0=-2.12, x1=2.12, hw=.85, wx=(-1.26, 1.30), wr=.31, sill=.25, base=(-1.52, .98), top=(-1.00, .14), windows=((.27, .592), (.628, .93), (.09, .24)), doors=((.005, .90, 0), (-.88, .005, .05)), drv=.04, details=compact_d, boot=-1.62, topw=.67,
   belt=[(-2.12, .92), (-1.95, .985), (-1.4, .985), (.6, .945), (1.05, .92), (1.8, .83), (2.02, .76), (2.12, .68)], roof=[(-1.1, 1.45), (-.5, 1.505), (.0, 1.49), (.2, 1.45)], plan=[(-2.12, .84), (-1.98, .93), (-1.3, 1.0), (1.2, 1.0), (1.8, .95), (2.02, .87), (2.12, .76)]),
 "truck": dict(sc=.95, x0=.68, x1=2.26, hw=.88, wx=(-1.55, 1.52), wr=.34, sill=.46, base=(.74, 2.10), top=(.80, 1.66), windows=((.10, .90),), doors=((.86, 1.96, 0, .82),), drv=1.30, details=truck_d, exhaust=0, flap=0, rearseat=0, topw=.80, cabw=.93, mirx=.10, seath=.16, mirror="trim", pillar=.08, under=[(.68, 0), (2.26, .04)], crown=[(.68, .0), (2.26, .03)],
   belt=[(.68, 1.24), (2.05, 1.22), (2.18, 1.16), (2.26, 1.08)], roof=[(.74, 1.96), (1.3, 1.99), (1.75, 1.93)], plan=[(.68, .985), (1.9, 1.0), (2.14, .97), (2.22, .94), (2.26, .91)]),
 "salam": dict(lean=.04, cush=.08, seath=.01, sc=.90, x0=-1.84, x1=1.84, hw=.80, wx=(-1.12, 1.14), wr=.29, sill=.25, base=(-1.62, .78), top=(-1.20, .16), windows=((.335, .642), (.679, .93), (.075, .30)), doors=((-.035, .78, 0), (-.76, -.035, .02)), drv=.02, details=d_salam, moulding="trim", topw=.70, shoulder=.05,
   belt=[(-1.84, .86), (-1.7, .90), (.7, .90), (.95, .885), (1.5, .84), (1.78, .775), (1.84, .74)], roof=[(-1.25, 1.36), (-.6, 1.41), (.0, 1.40), (.2, 1.36)], plan=[(-1.84, .86), (-1.7, .95), (-1.2, 1.0), (1.0, 1.0), (1.6, .95), (1.78, .91), (1.84, .87)]),
 "ahmad": dict(lean=.04, cush=.08, seath=.01, x0=-2.28, x1=2.24, hw=.86, wx=(-1.38, 1.36), wr=.315, sill=.26, base=(-1.52, .74), top=(-1.02, .10), windows=((.275, .628), (.668, .93), (.09, .235)), doors=((-.055, .82, 0), (-.94, -.055, .04)), drv=-.02, details=d_ahmad, moulding="chrome", chrome=1, boot=-1.60, topw=.70, mirror="chrome",
   belt=[(-2.28, .80), (-2.15, .87), (-1.5, .925), (.7, .92), (1.0, .905), (2.0, .855), (2.18, .82), (2.24, .79)], roof=[(-1.1, 1.38), (-.5, 1.425), (.0, 1.41), (.15, 1.375)], plan=[(-2.28, .90), (-2.1, .955), (-1.4, 1.0), (1.2, 1.0), (2.0, .965), (2.18, .93), (2.24, .90)]),
 "wanit": dict(sc=.95, x0=-2.55, x1=2.40, hw=.875, wx=(-1.50, 1.52), wr=.36, sill=.36, base=(-.42, 1.02), top=(-.36, .42), windows=((.16, .90),), doors=((-.24, 1.00, 0),), drv=.18, details=d_pickup, flap=0, bed=(-2.46, -.50), bedfloor=.68, rearseat=0, topw=.74, cabw=.88, crown=[(-2.55, .0), (-.4, .0), (1.0, .02), (2.4, .03)], flare="trim", mirror="trim", pillar=.09,
   belt=[(-2.55, 1.05), (.9, 1.05), (1.15, 1.03), (2.2, .97), (2.36, .93), (2.40, .90)], roof=[(-.45, 1.66), (.1, 1.70), (.45, 1.66)], plan=[(-2.55, .965), (-2.4, .985), (1.6, 1.0), (2.2, .97), (2.36, .93), (2.40, .90)]),
 "sedan": dict(lean=.04, cush=.08, seath=.01, x0=-2.30, x1=2.32, hw=.89, wx=(-1.36, 1.42), wr=.325, sill=.23, base=(-1.72, 1.02), top=(-1.02, .10), windows=((.31, .606), (.639, .93), (.10, .285)), doors=((-.015, .92, 0), (-.92, -.015, .06)), drv=.02, details=d_sedan, boot=-1.80, topw=.64, shoulder=.07,
   belt=[(-2.30, .92), (-2.1, .985), (-1.6, .985), (.6, .925), (1.1, .90), (1.9, .80), (2.2, .70), (2.32, .62)], roof=[(-1.1, 1.395), (-.5, 1.455), (.0, 1.44), (.2, 1.40)], plan=[(-2.30, .78), (-2.15, .90), (-1.4, 1.0), (1.3, 1.0), (1.9, .95), (2.2, .84), (2.32, .70)]),
 "suv": dict(sc=.95, x0=-2.36, x1=2.30, hw=.95, wx=(-1.40, 1.42), wr=.40, sill=.42, base=(-2.18, .98), top=(-2.02, .36), windows=((.405, .677), (.706, .93), (.045, .37)), doors=((.005, .93, 0), (-.91, .005, 0)), drv=.05, details=suv_d, topw=.76, cabw=.88, flare="trim", crown=[(-2.36, .02), (2.3, .05)],
   belt=[(-2.36, 1.14), (.9, 1.14), (1.15, 1.13), (2.1, 1.06), (2.26, 1.01), (2.30, .97)], roof=[(-2.1, 1.84), (-.8, 1.90), (.2, 1.88), (.45, 1.84)], plan=[(-2.36, .93), (-2.2, .97), (1.6, 1.0), (2.1, .97), (2.26, .93), (2.30, .90)]),
 "minibus": dict(sc=.95, x0=-2.42, x1=2.30, hw=.86, wx=(-1.42, 1.50), wr=.32, sill=.34, base=(-2.36, 2.02), top=(-2.26, 1.36), windows=((.055, .24), (.27, .46), (.49, .745), (.785, .93)), doors=((1.00, 1.92, 0, .76), (.02, 1.00, 0)), drv=1.05, details=van_d, rows=(.12, -.68, -1.45), topw=.80, cabw=.92, mirx=.10, seath=.22,
   belt=[(-2.42, 1.14), (1.95, 1.12), (2.15, 1.05), (2.26, .98), (2.30, .92)], roof=[(-2.3, 1.90), (-1.0, 1.96), (1.0, 1.95), (1.5, 1.88)], plan=[(-2.42, .95), (-2.3, .985), (1.8, 1.0), (2.15, .96), (2.26, .93), (2.30, .90)]),
}
def stuta():                         # cargo three-wheeler
    P = Parts(); r = .30; t = lambda m, p, w, seg=10: P.raw(m, *tube(p, w, seg))
    for z in (-.30, .30): t("darkmetal", [(-1.45, .46, z), (.35, .46, z), (.62, .60, z * .55), (.86, .92, z * .12)], .032)
    for x in (-1.4, -.9, -.4, .1): t("darkmetal", [(x, .46, -.30), (x, .46, .30)], .025)
    P.raw("darkmetal", *cyl((-.95, .33, 0), "z", .045, 1.0, 14)); P.raw("darkmetal", *lathe((-.95, .33, 0), "z", [(.05, -.12), (.13, -.06), (.13, .06), (.05, .12)], 18))
    for z in (-.42, .42): P.raw("black", *rbox((-1.32, .39, z - .03), (-.58, .42, z + .03), .008)); P.raw("black", *rbox((-1.20, .42, z - .03), (-.70, .445, z + .03), .008))
    for z in (-.42, .42):      # axle clamps, spring shackles, tray posts
        P.raw("darkmetal", *rbox((-.99, .34, z - .035), (-.91, .46, z + .035), .008)); P.raw("darkmetal", *rbox((-1.34, .40, z - .02), (-1.28, .56, z + .02), .006)); P.raw("darkmetal", *rbox((-.62, .40, z - .02), (-.56, .56, z + .02), .006)); [P.raw("darkmetal", *rbox((x - .025, .47, z * .72 - .025), (x + .025, .56, z * .72 + .025), .005)) for x in (-1.4, -.7, -.1)]; P.raw("darkmetal", *rbox((-1.36, .53, z - .03), (-.54, .56, z + .03), .006))
    P.raw("darkmetal", *rbox((-1.70, .49, -.56), (-1.655, .59, .56), .008)); P.raw("darkmetal", *rbox((-1.685, .40, -.05), (-1.66, .52, .05), .004)); P.raw("darkmetal", *cyl((-.95, .33, 0), "z", .035, 1.16, 12))
    # tray: pressed panels with ribs
    x0, x1, y0, y1, w = -1.66, -.02, .58, 1.02, .60; P.raw("steel", *rbox((x0, y0 - .03, -w), (x1, y0 + .01, w), .008))
    for z in (-w, w):
        P.raw("paint", *rbox((x0, y0, z - .014), (x1, y1, z + .014), .008)); t("paint", [(x0, y1, z), (x1, y1, z)], .022)
        for k in range(6): xx = x0 + .12 + k * (x1 - x0 - .24) / 5; P.raw("paint", *rbox((xx - .035, y0 + .03, z + np.sign(z) * .010), (xx + .035, y1 - .03, z + np.sign(z) * .034), .010))
    for x in (x0, x1): P.raw("paint", *rbox((x - .014, y0, -w), (x + .014, y1, w), .008)); t("paint", [(x, y1, -w), (x, y1, w)], .022)
    for z in (-.40, .40): P.raw("taillight", *rbox((x0 - .065, .50, z - .07), (x0 - .035, .58, z + .07), .012)); P.raw("indicator", *rbox((x0 - .065, .50, z + .08 * np.sign(z)), (x0 - .035, .58, z + .15 * np.sign(z)), .012))
    P.raw("trim", *rbox((x0 - .02, .37, -.13), (x0, .47, .13), .003)); P.raw("plate", *rbox((x0 - .028, .38, -.12), (x0 - .018, .46, .12), .002))
    for z in (-.62, .62): V, T = lathe((-.95, .33, z), "z", [(.36, -.09), (.375, 0), (.36, .09)][::-1], 14, .25, 2.9); P.raw("black", V, T); P.raw("black", V, [q[::-1] for q in T])
    # engine, tank, seat
    P.raw("steel", *rbox((.05, .36, -.17), (.50, .62, .17), .05, 3)); V, T = lathe((.42, .70, 0), "y", [(.12, -.12), (.12, .12)], 18); P.raw("steel", V, T)
    for k in range(6): P.raw("steel", *cyl((.42, .60 + k * .035, 0), "y", .145, .012, 18))
    t("chrome", [(.52, .62, .06), (.60, .45, .14), (.45, .34, .22), (-.1, .33, .24), (-.55, .36, .25)], .026)
    P.raw("paint", *rbox((.28, .86, -.17), (.80, 1.10, .17), .085, 4)); P.raw("chrome", *cyl((.55, 1.11, 0), "y", .045, .03, 16)); P.raw("trim", *rbox((-.02, .86, -.20), (.34, .98, .20), .05, 3)); P.raw("trim", *rbox((-.06, .98, -.20), (.02, 1.28, .20), .035, 3)); P.raw("darkmetal", *rbox((.0, .60, -.16), (.30, .86, .16), .02))
    # fork, bars, lamp, front mudguard
    for z in (-.10, .10): t("chrome", [(.86, 1.10, z), (1.15, .40, z)], .026); t("darkmetal", [(1.02, .71, z), (1.17, .33, z)], .036)
    P.raw("darkmetal", *rbox((.82, 1.06, -.13), (.92, 1.12, .13), .015)); t("darkmetal", [(.855, 1.09, 0), (.965, .82, 0)], .034, 12); P.raw("darkmetal", *rbox((.93, .80, -.13), (1.01, .85, .13), .012)); [t("darkmetal", [(.86, .92, z * .036), (.90, .98, 0)], .032, 8) for z in (-1, 1)]; [t("steel", [(.865, 1.11, z), (.862, 1.18, z)], .013, 8) for z in (-.06, .06)]; [t("darkmetal", [(.90, 1.06, z * .10), (.96, 1.06, z * .18)], .008, 6) for z in (-1, 1)]; t("darkmetal", [(.90, 1.08, 0), (.93, 1.08, 0)], .016, 8); t("trim", [(.72, 1.28, -.40), (.80, 1.26, -.24), (.86, 1.17, -.08), (.86, 1.17, .08), (.80, 1.26, .24), (.72, 1.28, .40)], .015)
    for z in (-1, 1): P.raw("rubber", *tube([(.68, 1.288, z * .43), (.745, 1.275, z * .31)], .023, 8)); t("chrome", [(.78, 1.27, z * .27), (.80, 1.46, z * .36)], .007, 6); P.raw("trim", *rbox((.785, 1.43, z * .30), (.81, 1.53, z * .45), .02, 2)); P.raw("indicator", *rbox((.93, 1.03, z * .16), (1.0, 1.09, z * .24), .02, 2))
    V, T = lathe((.99, 1.08, 0), "x", [(.0, .07), (.05, .065), (.095, .035), (.10, .02), (.095, 0), (.06, -.09), (0, -.12)], 24); T = [q[::-1] for q in T]; k = 24; P.raw("chrome", V, T); V, T = lathe((1.0, 1.08, 0), "x", [(0, .075), (.05, .069), (.092, .038)], 24); P.raw("headlight", V, [q[::-1] for q in T])
    V, T = lathe((1.15, .33, 0), "z", [(.345, -.075), (.375, -.05), (.385, 0), (.375, .05), (.345, .075)][::-1], 20, .35, 2.75); P.raw("paint", V, T); P.raw("paint", V, [q[::-1] for q in T])
    P.raw("trim", *rbox((.30, .47, -.36), (.50, .49, -.17), .008)); P.raw("trim", *rbox((.30, .47, .17), (.50, .49, .36), .008))
    write_mdl("stuta", P.d)
def buggy():
    P = Parts(); t = lambda m, p, w=.026, seg=10: P.raw(m, *tube(p, w, seg))
    for z in (-1, 1):
        t("paint", [(-1.25, .52, z * .34), (-.6, .42, z * .56), (.55, .42, z * .56), (1.35, .55, z * .28)]); t("paint", [(-1.25, .82, z * .36), (-.62, .84, z * .60), (.45, .82, z * .60), (1.0, .78, z * .44), (1.42, .68, z * .28)])
        t("paint", [(.62, .82, z * .58), (.18, 1.50, z * .47), (-.50, 1.56, z * .47), (-.72, 1.35, z * .48), (-1.25, .84, z * .36)], .030); t("paint", [(-.50, 1.56, z * .47), (-.58, .84, z * .60), (-.6, .42, z * .56)], .030); t("paint", [(.60, .82, z * .59), (.55, .42, z * .56)])
        t("steel", [(.95, .62, z * .40), (1.20, .50, z * .74)], .022); t("steel", [(1.32, .60, z * .30), (1.22, .50, z * .74)], .022); t("steel", [(-.75, .50, z * .50), (-1.18, .50, z * .74)], .034); 
        V, T = tube([(1.02, .82, z * .42), (1.16, .56, z * .62)], .020, 8); P.raw("chrome", V, T); hx = [(1.02 + .14 * k / 60, .82 - .26 * k / 60, z * (.42 + .20 * k / 60)) for k in range(61)]; t("yellow", [(p[0] + math.cos(i * .66) * .045, p[1] + math.sin(i * .66) * .02, p[2] + math.sin(i * .66) * .045) for i, p in enumerate(hx)], .009, 5); hx = [(-1.02 - .10 * k / 60, .98 - .40 * k / 60, z * (.42 + .20 * k / 60)) for k in range(61)]; t("yellow", [(p[0] + math.cos(i * .66) * .05, p[1] + math.sin(i * .66) * .02, p[2] + math.sin(i * .66) * .05) for i, p in enumerate(hx)], .010, 5)
        P.raw("chrome", *tube([(-1.0, 1.02, z * .41), (-1.13, .54, z * .63)], .020, 8)); t("darkmetal", [(-1.02, 1.0, z * .36), (-1.0, 1.02, z * .43)], .018, 8); t("darkmetal", [(.18, 1.51, z * .30), (.235, 1.585, z * .30)], .010, 6); t("darkmetal", [(1.40, .675, z * .22), (1.40, .72, z * .22)], .014, 6); t("darkmetal", [(-1.25, .82, z * .30), (-1.29, .82, z * .30)], .012, 6)
        V, T = lathe((.24, 1.60, z * .30), "x", [(0, .05), (.05, .045), (.085, .02), (.09, 0), (.05, -.05), (0, -.06)], 20); P.raw("black", V, [q[::-1] for q in T]); V, T = lathe((.25, 1.60, z * .30), "x", [(0, .048), (.05, .044), (.08, .022)], 20); P.raw("headlight", V, [q[::-1] for q in T]); V, T = lathe((1.40, .72, z * .22), "x", [(0, .07), (.05, .064), (.09, .03), (.095, 0), (0, -.05)], 20); P.raw("chrome", V, [q[::-1] for q in T]); V, T = lathe((1.41, .72, z * .22), "x", [(0, .07), (.05, .064), (.085, .034)], 20); P.raw("headlight", V, [q[::-1] for q in T]); P.raw("taillight", *rbox((-1.32, .78, z * .24), (-1.27, .86, z * .36), .012))
        P.raw("paint", *rbox((-.55, .46, z * .565), (.55, .80, z * .585), .008))
    for x, y, w in ((-.50, 1.56, .47), (.18, 1.50, .47), (-1.25, .82, .36), (-1.25, .52, .34), (1.42, .68, .28), (.62, .82, .58), (-.72, 1.35, .48)): t("paint", [(x, y, -w), (x, y, w)], .028)
    P.raw("paint", *rbox((-.50, 1.575, -.46), (.18, 1.595, .46), .008)); V, T = rbox((0, -.012, -.30), (.92, .012, .30), .01); a = -.20; P.raw("paint", [(.60 + p[0] * math.cos(a) - p[1] * math.sin(a), .86 + p[0] * math.sin(a) + p[1] * math.cos(a), p[2] * (1 - p[0] * .12)) for p in V], T)
    P.raw("darkmetal", *rbox((-.6, .40, -.55), (1.0, .43, .55), .01)); P.raw("trim", *rbox((.50, .62, -.52), (.62, .86, .52), .03))
    for z in (-.27, .27): seat(P, -.22, z, .46, .44, "trim")
    P.raw("steel", *rbox((-1.22, .50, -.24), (-.70, .80, .24), .04)); P.raw("black", *rbox((-1.12, .80, -.18), (-.76, .92, .18), .05)); P.raw("darkmetal", *cyl((-.95, .93, 0), "y", .05, .08, 12)); V, T = lathe((-.95, .98, 0), "y", [(.0, .08), (.12, .08), (.13, .06), (.13, -.02), (.11, -.05)][::-1], 20); P.raw("chrome", V, T)
    for z in (-1, 1): t("chrome", [(-.8, .62, z * .24), (-.9, .60, z * .34), (-1.35, .70, z * .20), (-1.52, .88, z * .18)], .034)
    P.raw("black", *cyl((1.22, .50, 0), "z", .03, 1.4, 8)); P.raw("black", *cyl((-1.20, .50, 0), "z", .04, 1.4, 8)); steering(P, .292, .994, -.28, .171); write_mdl("buggy", P.d)
def extras():                        # roof signs and light bar, drawn as separate models
    P = Parts(); P.raw("yellow", *rbox((-.10, 0, -.30), (.10, .17, .30), .04, 3)); P.raw("black", *rbox((-.12, -.02, -.26), (.12, .01, .26), .01)); write_mdl("taxisign", P.d)
    P = Parts(); P.raw("black", *rbox((-.14, 0, -.58), (.14, .05, .58), .02)); P.raw("red", *rbox((-.12, .05, .06), (.12, .15, .56), .04, 3)); P.raw("blue", *rbox((-.12, .05, -.56), (.12, .15, -.06), .04, 3)); P.raw("chrome", *rbox((-.11, .05, -.05), (.11, .14, .05), .02)); write_mdl("lightbar", P.d)
if __name__ == "__main__":
    want = sys.argv[1:] or list(CARS) + ["wheels", "stuta", "buggy", "extras", "tractor", "moto", "dirt", "wheels_ps3", "wheels_lo"]
    for n in want:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        if n in ("wheels", "wheels_ps3", "wheels_lo"):      # the lighter wheels are built round, not thinned out
            LITE[0] = ("wheels", "wheels_ps3", "wheels_lo").index(n)
            for w in (("w_steel", .29, .17, "steel"), ("w_alloy", .33, .20, "alloy"), ("w_sport", .33, .22, "sport"), ("w_van", .34, .20, "van"), ("w_plain", .33, .18, "plain"), ("w_buggy", .50, .36, "buggy")): wheel(*w)
            spoked("w_moto", .31, .10, 0); spoked("w_dirt", .33, .11, 1); lugged("w_tractor", .72, .42, 15); lugged("w_tracf", .40, .22, 14); LITE[0] = 0
        elif n in ("stuta", "buggy", "extras", "tractor"): globals()[n]()
        elif n in ("moto", "dirt"): moto(n, n == "dirt")
        else: road_car(n, CARS[n])
