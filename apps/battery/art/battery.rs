// SPDX-License-Identifier: GPL-3.0-only
// ray-marched battery with an open front: the empty battery, and where and how brightly its six cells can glow
// rustc -O battery.rs && ./battery 640 420 4 24 20 3.5 0 out && python <root>/platform/sport-page/panel/pack_section.py out 640 420 \
// battery.png glow.png
use std::{env, fs, thread};
type V = [f32; 3];
fn add(a: V, b: V) -> V { [a[0]+b[0], a[1]+b[1], a[2]+b[2]] }
fn mul(a: V, k: f32) -> V { [a[0]*k, a[1]*k, a[2]*k] }
fn dot(a: V, b: V) -> f32 { a[0]*b[0]+a[1]*b[1]+a[2]*b[2] }
fn norm(a: V) -> V { mul(a, 1.0/dot(a, a).sqrt()) }
fn cross(a: V, b: V) -> V { [a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0]] }
fn smooth(a: f32, b: f32, x: f32) -> f32 { let t = ((x-a)/(b-a)).clamp(0.0, 1.0); t*t*(3.0-2.0*t) }
fn mixv(a: V, b: V, t: f32) -> V { add(mul(a, 1.0-t), mul(b, t)) }

const HX: f32 = 1.62; const HY: f32 = 0.78; const HZ: f32 = 0.86; const WX0: f32 = -1.44; const WX1: f32 = 1.44;
const WY0: f32 = -0.60; const WY1: f32 = 0.50; const DEEP: f32 = 0.34; const CELL: f32 = 0.48;
fn rbox(p: V, h: V, r: f32) -> f32 {
    let q = [p[0].abs()-h[0]+r, p[1].abs()-h[1]+r, p[2].abs()-h[2]+r];
    let o = [q[0].max(0.0), q[1].max(0.0), q[2].max(0.0)];
    dot(o, o).sqrt() + q[0].max(q[1]).max(q[2]).min(0.0) - r
}
fn cyl(p: V, c: V, r0: f32, h: f32) -> f32 {
    let r = ((p[0]-c[0]).powi(2)+(p[2]-c[2]).powi(2)).sqrt() - r0; let y = (p[1]-c[1]).abs()-h;
    r.max(y).min(0.0) + (r.max(0.0).powi(2)+y.max(0.0).powi(2)).sqrt()
}
fn window(p: V) -> f32 {
    let c = [(WX0+WX1)*0.5, (WY0+WY1)*0.5, HZ];
    rbox([p[0]-c[0], p[1]-c[1], p[2]-c[2]], [(WX1-WX0)*0.5, (WY1-WY0)*0.5, DEEP], 0.05)
}
fn map(p: V) -> (f32, u8) {
    let ribs = 0.012*(1.0-smooth(0.02, 0.05, ((p[0]*4.0).fract()-0.5).abs()))*smooth(0.45, 0.6, -p[1]+0.0);
    let case = rbox(p, [HX, HY, HZ], 0.07) - ribs;
    let shell = case.max(-window(p));
    let lid = rbox([p[0], p[1]-0.80, p[2]], [HX+0.05, 0.10, HZ+0.05], 0.05);
    let step = rbox([p[0], p[1]-0.94, p[2]+0.18], [HX-0.30, 0.09, HZ-0.36], 0.05);
    let ridge = rbox([p[0], p[1]-1.03, p[2]+0.18], [HX-0.55, 0.05, 0.12], 0.04);
    let mut best = (shell, 1u8);
    for v in [lid, step, ridge] { if v < best.0 { best = (v, 5) } }
    // walls between the six cells and the plates in them
    if p[2] > HZ-DEEP-0.4 && p[2] < HZ+0.2 {
        let x = p[0]-WX0; let k = (x/CELL).floor().clamp(0.0, 5.0); let u = x-(k+0.5)*CELL;
        let back = p[2]-(HZ-DEEP+0.03);
        let wall = ((u.abs()-CELL*0.5).abs()-0.016).max(p[2]-HZ+0.06).max(p[1]-WY1).max(WY0-p[1]).max(-(p[2]-HZ+DEEP+0.02));
        let pitch = 0.074; let v = ((u/pitch+100.5).fract()-0.5)*pitch;
        let plate = (v.abs()-0.021).max(u.abs()-0.205).max(p[2]-HZ+0.15).max(p[1]-WY1+0.07).max(WY0+0.05-p[1]).max(-(p[2]-HZ+DEEP));
        let floor = back.max((p[0]-(WX0+WX1)*0.5).abs()-(WX1-WX0)*0.5).max((p[1]-(WY0+WY1)*0.5).abs()-(WY1-WY0)*0.5);
        if wall < best.0 { best = (wall*0.9, 6) }
        if plate < best.0 { best = (plate*0.8, 3) }
        if floor < best.0 { best = (floor, 7) }
    }
    for (sx, m) in [(-1.0f32, 2u8), (1.0, 4)] {
        let c = [sx*(HX-0.24), 1.02, 0.44];
        let base = cyl(p, [c[0], 0.93, c[2]], 0.17, 0.05); if base < best.0 { best = (base, 5) }
        let post = cyl(p, [c[0], 1.10, c[2]], 0.105, 0.15); if post < best.0 { best = (post, 2) }
        let clamp = rbox([p[0]-c[0], p[1]-1.10, p[2]-c[2]], [0.20, 0.07, 0.17], 0.05); if clamp < best.0 { best = (clamp, m) }
    }
    best
}
fn normal(p: V) -> V {
    let e = 0.0012; let f = |q: V| map(q).0;
    norm([f([p[0]+e,p[1],p[2]])-f([p[0]-e,p[1],p[2]]), f([p[0],p[1]+e,p[2]])-f([p[0],p[1]-e,p[2]]), f([p[0],p[1],p[2]+e])-f([p[0],p[1],p[2]-e])])
}
// a dark studio with soft boxes: what the steel mirrors
fn studio(d: V) -> V {
    let mut c = [0.012, 0.014, 0.018];
    let top = smooth(0.50, 0.80, d[1]) * smooth(-0.9, 0.2, d[2]+0.4);
    c = add(c, mul([0.85, 0.92, 1.0], 0.95*top));
    let strip = smooth(0.10, 0.17, d[1]) * (1.0 - smooth(0.27, 0.36, d[1])) * smooth(-0.2, 0.5, d[2]);
    c = add(c, mul([0.80, 0.88, 1.0], 0.34*strip));
    let low = smooth(-0.62, -0.50, d[1]) * (1.0 - smooth(-0.44, -0.30, d[1]));
    c = add(c, mul([0.35, 0.55, 0.95], 0.26*low));
    let back = smooth(0.45, 0.95, -d[2]);
    add(c, mul([0.30, 0.48, 0.85], 0.45*back))
}
fn occlusion(p: V, n: V) -> f32 {
    let mut o = 0.0; let mut k = 1.0;
    for i in 1..6 { let h = 0.035*i as f32; o += (h - map(add(p, mul(n, h))).0).max(0.0)*k; k *= 0.72 }
    (1.0 - 2.4*o).clamp(0.0, 1.0)
}

// the colour, how brightly this spot can glow and its place from 0 at the plus side to 1, where the charge begins
fn shade(p: V, d: V, id: u8) -> (V, f32, f32) {
    let n = normal(p); let ao = occlusion(p, n); let refl = add(d, mul(n, -2.0*dot(d, n)));
    let fres = (1.0+dot(d, n)).clamp(0.0, 1.0).powi(4); let key = norm([-0.35, 0.80, 0.55]); let lam = dot(n, key).max(0.0);
    let s = studio(refl);
    let solid = |base: V, gloss: f32, soft: f32, rim: f32| {
        let mut c = mul([base[0]*s[0], base[1]*s[1], base[2]*s[2]], gloss);
        c = add(c, mul(base, soft*lam+0.05*soft)); add(c, mul([0.55, 0.70, 1.0], rim*fres))
    };
    match id {
        1 => (mul(solid([0.135, 0.15, 0.18], 0.62, 0.07, 0.17), 0.25+0.75*ao), 0.0, 0.0),
        5 => (mul(solid([0.165, 0.18, 0.215], 0.74, 0.09, 0.20), 0.25+0.75*ao), 0.0, 0.0),
        2 => (mul(solid([0.62, 0.64, 0.68], 1.05, 0.22, 0.30), 0.25+0.75*ao), 0.0, 0.0),
        4 => (mul(solid([0.80, 0.07, 0.08], 0.80, 0.55, 0.20), 0.30+0.70*ao), 0.0, 0.0),
        6 => (mul(solid([0.27, 0.30, 0.35], 0.50, 0.22, 0.12), 0.35+0.65*ao), 0.0, 0.0),
        7 => (mul([0.05, 0.055, 0.065], 0.5), 0.35, ((WX1-p[0])/(WX1-WX0)).clamp(0.004, 1.0)),
        _ => {
            let face = n[2].max(0.0);
            let c = mul([0.15, 0.16, 0.185], (0.08+0.45*lam+0.20*face)*(0.30+0.70*ao));
            let grain = 0.90+0.10*((p[1]*46.0).sin());
            (c, (0.30+0.70*face)*grain, ((WX1-p[0])/(WX1-WX0)).clamp(0.004, 1.0))
        }
    }
}
fn main() {
    let a: Vec<String> = env::args().collect(); let f = |i: usize| a[i].parse::<f32>().unwrap();
    let (w, h, fine) = (f(1) as usize, f(2) as usize, f(3) as usize);
    let (az, el, zoom, cx) = (f(4).to_radians(), f(5).to_radians(), f(6), f(7));
    let eye = mul([-az.sin()*el.cos(), el.sin(), az.cos()*el.cos()], 14.0); let to = norm(mul(eye, -1.0));
    let right = norm(cross(to, [0.0, 1.0, 0.0])); let up = cross(right, to); let n = 12;
    let ray = |x: f32, y: f32| -> Option<(V, f32, f32)> {
        let sx = (x-w as f32*0.5)/h as f32*zoom+cx; let sy = -(y-h as f32*0.5)/h as f32*zoom;
        let d = norm(add(mul(to, 14.0), add(mul(right, sx), mul(up, sy)))); let mut t = 9.0;
        for _ in 0..260 {
            let p = add(eye, mul(d, t)); let m = map(p);
            if m.0 < 0.0011 { return Some(shade(p, d, m.1)) }
            t += m.0*0.85; if t > 20.0 { break }
        }
        None
    };
    // per pixel: red, green, blue, cover, glow, place
    let rows: Vec<Vec<(usize, Vec<[f32; 6]>)>> = thread::scope(|s| {
        let parts: Vec<_> = (0..n).map(|k| { let ray = &ray; s.spawn(move || (k..h).step_by(n).map(|y| (y, (0..w).map(|x| {
            let mut sum = [0f32; 6];
            for i in 0..fine*fine {
                let at = |v: usize| (v as f32+0.5)/fine as f32;
                if let Some((c, glow, place)) = ray(x as f32+at(i%fine), y as f32+at(i/fine)) {
                    for k in 0..3 { sum[k] += c[k] } sum[3] += 1.0; sum[4] += glow; sum[5] += glow*place;
                }
            }
            sum
        }).collect())).collect::<Vec<_>>()) }).collect();
        parts.into_iter().map(|p| p.join().unwrap()).collect()
    });
    let enc = |v: f32| ((v.max(0.0)/(1.0+0.18*v)).powf(1.0/2.2).min(1.0)*255.0) as u8;
    let mut out = vec![0u8; w*h*6]; let all = (fine*fine) as f32;
    for (y, row) in rows.into_iter().flatten() { for (x, v) in row.iter().enumerate() {
        let o = &mut out[(y*w+x)*6..(y*w+x)*6+6];
        for k in 0..3 { o[k] = enc(if v[3] > 0.0 { v[k]/v[3] } else { 0.0 }) }
        o[3] = (v[3]/all*255.0) as u8; o[4] = enc(v[4]/all); o[5] = if v[4] > 0.0 { (v[5]/v[4]*255.0) as u8 } else { 0 };
    } }
    fs::write(&a[8], out).unwrap();
}
