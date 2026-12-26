#!/usr/bin/env python3
"""
Build finer Schneider materials, to reduce the composition (and stopping power, s_m) steps between consecutive materials.

Schneider et al. 2000 (Phys. Med. Biol. 45, 459) give the elemental weights as continuous functions of HU in two ranges:
  - soft tissue, eq. (22): bins -120 ... 18 HU (Table 6 step function)
  - skeletal tissue, eq. (20): bins 120 ... 1600 HU
Only these two ranges are subdivided. The other boundaries (-950, -120, 18/19, 80, 120 HU) are true changes of
tissue family in the paper (air, lung, adipose/soft tissue mean, connective tissue, bone) and are kept.

Inside each range, the composition of a new material is linearly interpolated in HU between the compositions of the
original bins, placed at the centre of each bin (clamped at the ends of the range), so the original Table 6 compositions
are kept at the bin centres.
The density limit (:MATE value) of a new material is linearly interpolated between the :MATE values of the original bin
and of the previous one, at the upper HU edge of the new material. As eqs. (19) and (21) are linear in HU, this is the
Schneider density at that edge, and the original boundaries keep exactly their original :MATE values.

Input:
  -g  geometry file with the original :MIXT Sch_LOW_HIGH materials (e.g. Schneider_HU.geom)
  -m  metadata file with the original :MATE lines (e.g. dicom.mdat0); other lines are ignored
  -s  approximate width of the new materials in HU (default 20)
  -o  output name: writes OUT.geom (all :MIXT) and OUT.mate (all :MATE, to replace the :MATE lines of the .mdat file)
Materials whose bins are subdivided lose their :MATE_MEE lines (a warning is printed): recalculate I-values if needed.
"""
import argparse
import math
import re
import sys

SOFT_RANGE = (-120., 8.)     # bins subdivided with eq. (22) compositions ( 8_18 is too narrow and is kept, but used for interpolation)
SOFT_NODES = (-120., 18.)    # bins used as composition nodes for eq. (22)
BONE_RANGE = (120., 1600.)   # bins subdivided with eq. (20) compositions

def parse_bin(name):
    m = re.match(r'^Sch_(-?\d+(?:\.\d+)?)_(-?\d+(?:\.\d+)?)$', name)
    if not m:
        return None
    return float(m.group(1)), float(m.group(2))

def read_geom(fname):
    mixt = {}      # name -> (density, [(elem, frac)])
    order = []
    other = []     # other lines, kept verbatim
    mee = {}
    with open(fname, encoding="utf-8", errors="replace") as fin:
        for line in fin:
            w = line.split()
            if not w:
                continue
            if w[0] == ":MIXT":
                name = w[1]; dens = float(w[2]); nel = int(w[3])
                comps = [(w[4+2*i], float(w[5+2*i])) for i in range(nel)]
                mixt[name] = (dens, comps)
                order.append(name)
            elif w[0] == ":MATE_MEE":
                mee[w[1]] = line
            else:
                other.append(line)
    return mixt, order, other, mee

def read_mate(fname):
    mates = []
    with open(fname, encoding="utf-8", errors="replace") as fin:
        for line in fin:
            w = line.split()
            if len(w) >= 3 and w[0] == ":MATE":
                mates.append((w[1], float(w[2])))
    mates.sort(key=lambda x: x[1])
    return mates

def interp_comp(h, nodes):
    """nodes: list of (hcentre, {elem:frac}) sorted by hcentre. Linear interpolation, clamped."""
    if h <= nodes[0][0]:
        return dict(nodes[0][1])
    if h >= nodes[-1][0]:
        return dict(nodes[-1][1])
    for (h1, c1), (h2, c2) in zip(nodes[:-1], nodes[1:]):
        if h1 <= h <= h2:
            f = (h-h1)/(h2-h1)
            elems = set(c1) | set(c2)
            comp = {e: (1.-f)*c1.get(e, 0.) + f*c2.get(e, 0.) for e in elems}
            tot = sum(comp.values())
            return {e: v/tot for e, v in comp.items() if v > 0.}
    raise RuntimeError("interpolation error at HU %g" % h)

def fmt(x):
    return ("%.7g" % x)

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("-g", "--geom", required=True)
    ap.add_argument("-m", "--mdat", required=True)
    ap.add_argument("-s", "--step", type=float, default=20.)
    ap.add_argument("-o", "--out", required=True)
    args = ap.parse_args()

    mixt, order, other, mee = read_geom(args.geom)
    mates = read_mate(args.mdat)
    mateNames = [n for n, d in mates]
    missing = [n for n in mateNames if n not in mixt]
    if missing:
        print("WARNING: materials in :MATE lines without :MIXT in %s (kept as they are, they must be defined elsewhere): %s" % (args.geom, " ".join(missing)))

    def nodes_in(rng):
        nodes = []
        for n in mateNames:
            b = parse_bin(n)
            if b and b[0] >= rng[0] and b[1] <= rng[1]:
                nodes.append(((b[0]+b[1])/2., dict(mixt[n][1])))
        nodes.sort(key=lambda x: x[0])
        return nodes
    softNodes = nodes_in(SOFT_NODES)
    boneNodes = nodes_in(BONE_RANGE)

    outMates = []   # (name, density limit, comp)
    prevDens = 0.
    nSplit = 0
    for name, dens in mates:
        b = parse_bin(name)
        split = None
        if b is not None:
            if b[0] >= SOFT_RANGE[0] and b[1] <= SOFT_RANGE[1]:
                split = softNodes
            elif b[0] >= BONE_RANGE[0] and b[1] <= BONE_RANGE[1]:
                split = boneNodes
        if split is None or len(split) < 2:
            outMates.append((name, dens, None))
            prevDens = dens
            continue
        lo, hi = b
        nsub = max(1, int(math.ceil((hi-lo)/args.step - 1.e-9)))
        if nsub == 1:
            outMates.append((name, dens, None))
            prevDens = dens
            continue
        nSplit += 1
        if name in mee:
            print("WARNING: %s is subdivided, its :MATE_MEE line is not copied to the new materials" % name)
        edges = [lo + (hi-lo)*i/nsub for i in range(nsub+1)]
        edges = [int(round(e)) for e in edges]
        for i in range(nsub):
            e1, e2 = edges[i], edges[i+1]
            f = (e2-lo)/(hi-lo)
            dlim = prevDens + f*(dens-prevDens)
            if i == nsub-1:
                dlim = dens
            comp = interp_comp(0.5*(e1+e2), split)
            outMates.append(("Sch_%d_%d" % (e1, e2), dlim, comp))
        prevDens = dens

    #--- checks
    for (n1, d1, c1), (n2, d2, c2) in zip(outMates[:-1], outMates[1:]):
        if d2 <= d1:
            sys.exit("ERROR: :MATE densities not increasing: %s %g >= %s %g" % (n1, d1, n2, d2))
    names = [n for n, d, c in outMates]
    if len(set(names)) != len(names):
        sys.exit("ERROR: repeated material names, use a different step")

    elemOrder = []
    for n in order:
        for e, f in mixt[n][1]:
            if e not in elemOrder:
                elemOrder.append(e)
    with open(args.out+".geom", "w") as fout:
        fout.write("// Finer Schneider materials built with buildFineSchneiderMaterials.py from %s and %s, step %g HU\n" % (args.geom, args.mdat, args.step))
        for line in other:
            fout.write(line)
        for name, dens, comp in outMates:
            if comp is None:
                if name not in mixt:
                    continue
                d0, c0 = mixt[name]
                fout.write(":MIXT %s %s %d %s\n" % (name, fmt(d0), len(c0), " ".join("%s %s" % (e, fmt(f)) for e, f in c0)))
                if name in mee:
                    fout.write(mee[name])
            else:
                elems = sorted(comp, key=lambda e: elemOrder.index(e) if e in elemOrder else 999)
                fout.write(":MIXT %s %s %d %s\n" % (name, fmt(dens), len(elems), " ".join("%s %s" % (e, fmt(comp[e])) for e in elems)))
        # original materials not in :MATE lines (e.g. G4 materials) are not needed by the phantom; :MIXT not in :MATE are copied
        for name in order:
            if name not in mateNames:
                d0, c0 = mixt[name]
                fout.write(":MIXT %s %s %d %s\n" % (name, fmt(d0), len(c0), " ".join("%s %s" % (e, fmt(f)) for e, f in c0)))
    with open(args.out+".mate", "w") as fout:
        fout.write("// :MATE lines for %s.geom (density at the upper HU edge of each material)\n" % args.out)
        for name, dens, comp in outMates:
            fout.write(":MATE %s %s\n" % (name, fmt(dens)))

    print("%d original materials, %d subdivided, %d new materials -> %s.geom %s.mate" % (len(mates), nSplit, len(outMates), args.out, args.out))

if __name__ == "__main__":
    main()
