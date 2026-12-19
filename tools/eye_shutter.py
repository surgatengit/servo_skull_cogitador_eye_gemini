"""Generate the eye's blink diaphragm (app_cogitador_eye).

SETS hidden groups of six blades (thick GSP lines) whose edges form a hexagon, each set rotated
STEP_DEG more: the C code shows one set per blink step, so the hexagon turns as it closes.

Usage (from the project folder):
  python tools/eye_shutter.py components/app_cogitador_eye/ui/main.json components/app_cogitador_eye/ui/main.json
rewrites the scene and prints the SHUTTER table to paste into app_cogitador_eye.c.
Preview one step:  ... main.json preview.json <set> <distance>  (then `mosaico.py project sim --scene`).
"""
import json, math, sys
C = 240; L = 580; T = 230; EDGE = 3; N = 6
SETS = 4; STEP_DEG = 10; DOPEN = 200; DCLOSED = -4
SHADES = ("#262C32", "#262C32"); EDGE_COLOR = "#9AA4AC"

HALF = 460  # half-lines from the blade0/blade5 vertex out past the rim

def line_obj(name, ux, uy, length, width, color, cx, cy):
    """Thick GSP line centred on (cx, cy) along (ux, uy): its bbox, direction and top-left."""
    bw = round(length * abs(ux)); bh = round(length * abs(uy))
    if bh <= 1: direction, w, h = "horizontal", bw, width + 2
    elif bw <= 1: direction, w, h = "vertical", width + 2, bh
    else:
        direction = "tl_br" if ux * uy > 0 else "bl_tr"
        w, h = bw + width, bh + width
    return dict(name=name, direction=direction, w=w, h=h, width=width, color=color,
                x=round(cx - w / 2), y=round(cy - h / 2))

def normal(s, k):
    phi = math.radians(-90 + k * 360 / N + s * STEP_DEG)
    return math.cos(phi), math.sin(phi)

def closing_pieces(s, d):
    """Close the overlap cycle: blade5 is painted last, but blade0 must lie over it.
    edge5 is cut at the blade0/blade5 vertex (only the part outside blade0 is drawn) and
    the part of edge0 that lies over blade5 is drawn again on top."""
    n0 = normal(s, 0); n5 = normal(s, N - 1)
    dot = n0[0] * n5[0] + n0[1] * n5[1]
    vx = C + d * (n0[0] + n5[0]) / (1 + dot); vy = C + d * (n0[1] + n5[1]) / (1 + dot)
    out = []
    for name, n_self, n_other, sign in (("edge5", n5, n0, -1), ("edge0b", n0, n5, +1)):
        ux, uy = -n_self[1], n_self[0]                    # along this edge
        if (ux * n_other[0] + uy * n_other[1]) * sign < 0: ux, uy = -ux, -uy
        # edge5: away from blade0 (sign -1); edge0b: into blade5 (sign +1)
        cx = vx + ux * HALF / 2; cy = vy + uy * HALF / 2
        out.append(line_obj(f"s{s}_{name}", ux, uy, HALF, EDGE, EDGE_COLOR, cx, cy))
    return out

def pieces(s, d):
    out = []
    for k in range(N):
        phi = math.radians(-90 + k * 360 / N + s * STEP_DEG)
        nx, ny = math.cos(phi), math.sin(phi)
        a = phi + math.pi / 2
        tx, ty = math.cos(a), math.sin(a)
        if tx < 0: tx, ty = -tx, -ty
        bw = round(L * abs(tx)); bh = round(L * abs(ty))
        horizontal = bh <= 1; vertical = bw <= 1
        direction = ("horizontal" if horizontal else "vertical" if vertical
                     else "tl_br" if ty > 0 else "bl_tr")
        for kind, off, width, color in (("blade", T / 2, T, SHADES[k % 2]), ("edge", 0, EDGE, EDGE_COLOR)):
            if horizontal: w, h = bw, width + 2
            elif vertical: w, h = width + 2, bh
            else: w, h = bw + width, bh + width
            cx = C + (d + off) * nx; cy = C + (d + off) * ny
            if kind == "edge" and k == N - 1:
                continue                                  # replaced by closing_pieces()
            out.append(dict(name=f"s{s}_{kind}{k}", direction=direction, w=w, h=h, width=width,
                            color=color, x=round(cx - w / 2), y=round(cy - h / 2)))
    return out + closing_pieces(s, d)

def build(objs, i, preview=None):
    """Replace objs[i] (the 'shutter' group placeholder) and its children with the flipbook sets.
    preview=(set, d): make that set visible at d (scene check only)."""
    groups = {i}; end = i + 1
    while end < len(objs) and (objs[end].get("parent") in groups or
                               str(objs[end].get("name", "")).startswith("shutter")):
        if str(objs[end].get("name", "")).startswith("shutter"): groups.add(end)
        end += 1
    new = []; table = []
    for s in range(SETS):
        gi = i + len(new)
        visible = preview is not None and preview[0] == s
        new.append({"type": "container", "name": f"shutter{s}", "bind": f"shutter{s}", "bind_target": "visible",
                    "hidden": not visible, "x": 0, "y": 0, "w": 480, "h": 480, "bg_color": "#00000000", "parent": -1})
        op, cl = pieces(s, DOPEN), pieces(s, DCLOSED)
        cur = pieces(s, preview[1]) if visible else op
        for a, b, c in zip(op, cl, cur):
            o = {"type": "shape", "shape": "line", "line_direction": a["direction"], "name": a["name"],
                 "w": a["w"], "h": a["h"], "border_color": a["color"], "border_width": a["width"], "parent": gi}
            for ax in ("x", "y"):
                lo, hi = sorted((a[ax], b[ax]))
                if lo == hi: hi += 1
                o[ax] = {"default": c[ax], "min": lo, "max": hi}
            new.append(o); table.append((s, a["name"], a["x"], a["y"], b["x"], b["y"]))
    removed = end - i
    objs[i:end] = new
    shift = len(new) - removed
    for o in objs[i + len(new):]:
        if isinstance(o.get("parent"), int) and o["parent"] >= end: o["parent"] += shift
    return table

if __name__ == "__main__":
    src, dst = sys.argv[1], sys.argv[2]
    preview = (int(sys.argv[3]), float(sys.argv[4])) if len(sys.argv) > 4 else None
    scene = json.load(open(src, encoding="utf-8")); objs = scene["objects"]
    i = [j for j, o in enumerate(objs) if o.get("name") in ("shutter", "shutter0")][0]
    table = build(objs, i, preview)
    json.dump(scene, open(dst, "w", encoding="utf-8", newline="\n"), ensure_ascii=False, indent=2)
    if preview is None:
        rows = [f"    {{ gsp_cogitador_{n}_set_position, {xo}, {yo}, {xc}, {yc} }}," for s, n, xo, yo, xc, yc in table]
        print("\n".join(rows))
