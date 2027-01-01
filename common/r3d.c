#include "r3d.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
Sky r_sky; Env3 r_env = {.0012f, 30, 1, 1, {0, 0, 0}, 1, 0, .06f, 0, {.30f, .22f, .14f, 0}}; Occ3 r_occ[4]; int r_nocc; Body3 r_body[6]; int r_nbody; static float occ_d[4], body_d[6]; Light3 r_lights[MAX_LIGHTS]; int r_nlights; int r_quality = 2;
M4 m_ident(void) { M4 r; int i; for (i = 0; i < 16; i++) r.m[i] = i % 5 == 0; return r; }
M4 m_mul(M4 a, M4 b) { M4 r; int i, j; for (j = 0; j < 4; j++) for (i = 0; i < 4; i++) r.m[j * 4 + i] = a.m[i] * b.m[j * 4] + a.m[4 + i] * b.m[j * 4 + 1] + a.m[8 + i] * b.m[j * 4 + 2] + a.m[12 + i] * b.m[j * 4 + 3]; return r; }
M4 m_trans(float x, float y, float z) { M4 r = m_ident(); r.m[12] = x; r.m[13] = y; r.m[14] = z; return r; }
M4 m_scale(float x, float y, float z) { M4 r = m_ident(); r.m[0] = x; r.m[5] = y; r.m[10] = z; return r; }
M4 m_rotx(float a) { M4 r = m_ident(); float c = cosf(a), s = sinf(a); r.m[5] = c; r.m[6] = s; r.m[9] = -s; r.m[10] = c; return r; }
M4 m_roty(float a) { M4 r = m_ident(); float c = cosf(a), s = sinf(a); r.m[0] = c; r.m[2] = -s; r.m[8] = s; r.m[10] = c; return r; }
M4 m_rotz(float a) { M4 r = m_ident(); float c = cosf(a), s = sinf(a); r.m[0] = c; r.m[1] = s; r.m[4] = -s; r.m[5] = c; return r; }
M4 m_look(v3 e, v3 at, v3 up) { v3 f = vnorm(vsub(at, e)), s = vnorm(vcross(f, up)), u = vcross(s, f); M4 r = m_ident(); r.m[0] = s.x; r.m[4] = s.y; r.m[8] = s.z; r.m[1] = u.x; r.m[5] = u.y; r.m[9] = u.z; r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z; r.m[12] = -vdot(s, e); r.m[13] = -vdot(u, e); r.m[14] = vdot(f, e); return r; }
M4 m_persp(float fy, float a, float n, float f) { M4 r; float t = 1 / tanf(fy / 2); memset(&r, 0, sizeof r); r.m[0] = t / a; r.m[5] = t; r.m[10] = (f + n) / (n - f); r.m[11] = -1; r.m[14] = 2 * f * n / (n - f); return r; }
M4 m_ortho(float l, float r_, float b, float t, float n, float f) { M4 r = m_ident(); r.m[0] = 2 / (r_ - l); r.m[5] = 2 / (t - b); r.m[10] = -2 / (f - n); r.m[12] = -(r_ + l) / (r_ - l); r.m[13] = -(t + b) / (t - b); r.m[14] = -(f + n) / (f - n); return r; }
v3 m_dir(const M4 *m, v3 p) { return V(m->m[0] * p.x + m->m[4] * p.y + m->m[8] * p.z, m->m[1] * p.x + m->m[5] * p.y + m->m[9] * p.z, m->m[2] * p.x + m->m[6] * p.y + m->m[10] * p.z); }
v3 m_point(const M4 *m, v3 p) { v3 r = m_dir(m, p); return V(r.x + m->m[12], r.y + m->m[13], r.z + m->m[14]); }
M4 m_inv_rigid(M4 a) { M4 r = m_ident(); int i, j; v3 t = V(a.m[12], a.m[13], a.m[14]); for (i = 0; i < 3; i++) for (j = 0; j < 3; j++) r.m[i * 4 + j] = a.m[j * 4 + i]; t = m_dir(&r, t); r.m[12] = -t.x; r.m[13] = -t.y; r.m[14] = -t.z; return r; }
static uint32_t rd32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static uint8_t *slurp(const char *file, int *n) { FILE *f = fopen(plat_asset(file), "rb"); uint8_t *b; long l; if (!f) { if (!strstr(file, "_lo.")) fprintf(stderr, "missing asset %s\n", file); return 0; } fseek(f, 0, SEEK_END); l = ftell(f); fseek(f, 0, SEEK_SET); b = malloc(l + 1); *n = (int)fread(b, 1, l, f); b[*n] = 0; fclose(f); return b; }
static struct { char n[32]; Tex t; } tc[128]; static int ntc;
Tex r_tex(const char *name) {
    int i, n; char f[64]; uint8_t *b; Tex t = {0, 0, 0};
    for (i = 0; i < ntc; i++) if (!strcmp(tc[i].n, name)) return tc[i].t;
    snprintf(f, sizeof f, "%s.tex", name); b = slurp(f, &n);
    if (b && !memcmp(b, "TEX1", 4)) { t.w = rd32(b + 8); t.h = rd32(b + 12); t.id = gpu_tex(rd32(b + 4) | (strncmp(name, "sky_", 4) && (strlen(name) < 3 || strcmp(name + strlen(name) - 2, "_n")) ? 2 : 0), t.w, t.h, rd32(b + 16), b + 20, n - 20, !strncmp(name, "sky_", 4) || !strcmp(name, "frond") || !strcmp(name, "tuft") || !strcmp(name, "drytuft") || !strcmp(name, "reeds") || !strcmp(name, "leaves")); }
    free(b); if (ntc < 128) { snprintf(tc[ntc].n, 32, "%s", name); tc[ntc++].t = t; } return t;
}
static struct { char n[24]; Mtl m; } mc[160]; static int nmc;
Mtl *r_mtl(const char *name) { int i; for (i = 0; i < nmc; i++) if (!strcmp(mc[i].n, name)) return &mc[i].m; if (nmc >= 160) return &mc[0].m; snprintf(mc[nmc].n, 24, "%s", name); { Mtl *m = &mc[nmc++].m; m->albedo = r_tex("white"); m->normal = r_tex("flat_n"); m->rough = .6f; m->uvscale = 1; m->tint[0] = m->tint[1] = m->tint[2] = .5f; m->bump = 0; return m; } }
static Tex relief(const char *tex) { char t[40]; if (!strcmp(tex, "white")) return r_tex("flat_n"); snprintf(t, sizeof t, "%s_n", tex); return r_tex(t); }
Mtl *r_mtl_def(const char *name, const char *tex, float uvs, float rough, int flags, float r, float g, float b) {
    Mtl *m = r_mtl(name); m->uvscale = uvs; m->rough = rough; m->flags = flags; m->tint[0] = r; m->tint[1] = g; m->tint[2] = b;
    if (tex) { m->albedo = r_tex(tex); if (!(flags & (MF_CUTOUT | MF_BLEND))) { if (strcmp(tex, "signs")) m->normal = relief(tex); m->bump = 1; } } return m;
}
void r_sky_aim(float az) { float t = atan2f(r_sky.sun.z, r_sky.sun.x) - az, c = cosf(t), n = sinf(t), x = r_sky.sun.x, z = r_sky.sun.z, c0 = r_sky.rc, s0 = r_sky.rs; r_sky.sun.x = x * c + z * n; r_sky.sun.z = -x * n + z * c; r_sky.rc = c0 * c - s0 * n; r_sky.rs = s0 * c + c0 * n; }
Mtl *r_mtl_ground(const char *name, const char *base, float uv, const char *top, float uv2) { Mtl *m = r_mtl_def(name, base, uv, 1, MF_WORLDUV | MF_SPLAT, 1, 1, 1); m->blend = r_tex(top); m->blendn = relief(top); m->uv2 = uv2; return m; }
void r_sky_load(const char *name) {
    char f[64], *b, *p; int n, k = 0; snprintf(f, sizeof f, "sky_%s.txt", name); b = (char *)slurp(f, &n); if (!b) return;
    for (p = strtok(b, "\n"); p; p = strtok(0, "\n")) { v3 a; char w[16]; if (sscanf(p, "%15s %f %f %f", w, &a.x, &a.y, &a.z) == 4) { if (!strcmp(w, "sun")) r_sky.sun = vnorm(a); else if (!strcmp(w, "suncol")) r_sky.suncol = a; else if (!strcmp(w, "horizon")) r_sky.horizon = a; else if (!strcmp(w, "ground")) r_sky.ground = a; else if (!strcmp(w, "sh") && k < 9) r_sky.sh[k++] = a; } }
    free(b); snprintf(f, sizeof f, "sky_%s", name); r_sky.tex = r_tex(f); r_env.fogcol = r_sky.horizon; r_sky.rc = 1; r_sky.rs = 0;
}
void r_sky_light(float g, v3 sun, v3 al) {
    v3 *h = r_sky.sh, u, G, d; float sy = r_sky.sun.y; int i; r_sky.gain = g; for (i = 0; i < 9; i++) h[i] = vmul(h[i], g); r_sky.ground = vmul(r_sky.ground, g); r_sky.suncol = sun;
    u = vadd(vadd(vmul(h[0], .282095f), vmul(h[1], .488603f)), vmul(h[6], .630784f)); G = V(al.x * (u.x + sun.x * sy), al.y * (u.y + sun.y * sy), al.z * (u.z + sun.z * sy)); d = vsub(G, r_sky.ground);
    h[0] = vadd(h[0], vmul(d, 1.7725f)); h[1] = vsub(h[1], vmul(d, 1.0233f)); r_sky.ground = G;
}
static void bounds(Mesh *m, const Vtx *v, int n) { float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f}; int i, k; for (i = 0; i < n; i++) for (k = 0; k < 3; k++) { if (v[i].p[k] < lo[k]) lo[k] = v[i].p[k]; if (v[i].p[k] > hi[k]) hi[k] = v[i].p[k]; } m->cx = (lo[0] + hi[0]) / 2; m->cy = (lo[1] + hi[1]) / 2; m->cz = (lo[2] + hi[2]) / 2; m->hx = (hi[0] - lo[0]) / 2; m->hy = (hi[1] - lo[1]) / 2; m->hz = (hi[2] - lo[2]) / 2; m->rad = .5f * sqrtf((hi[0] - lo[0]) * (hi[0] - lo[0]) + (hi[1] - lo[1]) * (hi[1] - lo[1]) + (hi[2] - lo[2]) * (hi[2] - lo[2])); }
Mesh r_mesh(const Vtx *v, int nv, const uint16_t *i, int ni) { Mesh m; memset(&m, 0, sizeof m); if (nv) bounds(&m, v, nv); m.nvtx = nv; m.nidx = ni; gpu_mesh_create(&m, v, nv, i, ni); return m; }
void r_mesh_update(Mesh *m, const Vtx *v, int nv, const uint16_t *i, int ni) { if (nv) bounds(m, v, nv); m->nvtx = nv; m->nidx = ni; gpu_mesh_update(m, v, nv, i, ni); }
void r_mesh_free(Mesh *m) { gpu_mesh_free(m); memset(m, 0, sizeof *m); }
/* The same triangles in an order that lets the chip use its last 20 or so finished corners again: a third to a half less work per corner.
   Fans around one corner at a time, after "Fast triangle reordering for vertex locality" (Sander, Nehab, Barczak 2007). */
static void tri_order(uint16_t *ix, int ni) {
    int nt = ni / 3, nv = 0, i, k, t, f = 0, clock = 21, cur = 0, nd = 0, no = 0, *mem, *first, *tri, *left, *when, *dead; uint16_t *out; uint8_t *done; if (nt < 8) return;
    for (i = 0; i < nt * 3; i++) if (ix[i] >= nv) nv = ix[i] + 1;
    mem = malloc(((size_t)nv * 3 + 1 + nt * 6) * sizeof(int)); out = malloc(nt * 6); done = calloc(nt, 1); if (!mem || !out || !done) { free(mem); free(out); free(done); return; }
    first = mem; left = first + nv + 1; when = left + nv; tri = when + nv; dead = tri + nt * 3; memset(mem, 0, ((size_t)nv * 3 + 1) * sizeof(int));
    for (i = 0; i < nt * 3; i++) left[ix[i]]++; for (i = 0; i < nv; i++) first[i + 1] = first[i] + left[i]; for (i = 0; i < nt * 3; i++) tri[first[ix[i]] + when[ix[i]]++] = i / 3; memset(when, 0, nv * sizeof(int));
    while (f >= 0) {
        int from = nd, best = -1, bp = -1;
        for (i = first[f]; i < first[f + 1]; i++) if (!done[t = tri[i]]) { done[t] = 1; for (k = 0; k < 3; k++) { int v = ix[t * 3 + k]; out[no++] = v; dead[nd++] = v; left[v]--; if (clock - when[v] > 20) when[v] = clock++; } }
        for (i = from; i < nd; i++) { int v = dead[i], p = 0; if (left[v] <= 0) continue; if (clock - when[v] + 2 * left[v] <= 20) p = clock - when[v]; if (p > bp) bp = p, best = v; }
        while (best < 0 && nd > 0) { int v = dead[--nd]; if (left[v] > 0) best = v; }
        while (best < 0 && cur < nv) { if (left[cur] > 0) best = cur; cur++; }
        f = best;
    }
    if (no == nt * 3) memcpy(ix, out, no * 2); free(mem); free(out); free(done);
}
/* MDL1: nv, ni, nparts; parts {char name[24]; u32 first, count}; vtx; idx - little endian */
static struct { char n[32]; Model *m; } moc[128]; static int nmoc;
Model *r_model(const char *name) {
    int i, n, nv, ni, np, big; char f[64]; uint8_t *b, *p; Model *m; union { uint16_t s; uint8_t c[2]; } e; e.s = 1; big = !e.c[0];
    for (i = 0; i < nmoc; i++) if (!strcmp(moc[i].n, name)) return moc[i].m;
    snprintf(f, sizeof f, "%s.mdl", name); b = slurp(f, &n); if (!b || memcmp(b, "MDL1", 4)) { free(b); return 0; }
    nv = rd32(b + 4); ni = rd32(b + 8); np = rd32(b + 12); p = b + 16; m = calloc(1, sizeof *m); m->nparts = np > 24 ? 24 : np;
    for (i = 0; i < np; i++, p += 32) if (i < 24) { memcpy(m->part[i].name, p, 23); m->part[i].first = rd32(p + 24); m->part[i].count = rd32(p + 28); m->part[i].mtl = r_mtl(m->part[i].name); }
    if (big) { uint8_t *q = p; for (i = 0; i < nv; i++, q += 32) { int k; uint8_t t; for (k = 0; k < 3; k++) { uint32_t u = rd32(q + k * 4); memcpy(q + k * 4, &u, 4); } for (k = 12; k < 20; k += 2) { t = q[k]; q[k] = q[k + 1]; q[k + 1] = t; } for (k = 20; k < 28; k += 4) { uint32_t u = rd32(q + k); memcpy(q + k, &u, 4); } } for (i = 0; i < ni; i++, q += 2) { uint8_t t = q[0]; q[0] = q[1]; q[1] = t; } }
    for (i = 0; i < m->nparts; i++) if (!(m->part[i].mtl->flags & (MF_BLEND | MF_GLASS)) && m->part[i].first >= 0 && m->part[i].first + m->part[i].count <= ni) tri_order((uint16_t *)(p + nv * 32) + m->part[i].first, m->part[i].count);
    m->mesh = r_mesh((Vtx *)p, nv, (uint16_t *)(p + nv * 32), ni); free(b);
    if (ni > 1800 && strlen(name) < 24 && !strstr(name, "_lo")) { Model *l; int k; char ln[32]; snprintf(ln, sizeof ln, "%s_lo", name); l = r_model(ln); if (l) { m->lo = &l->mesh; for (i = 0; i < m->nparts; i++) for (k = 0; k < l->nparts; k++) if (!strcmp(m->part[i].name, l->part[k].name)) { m->part[i].lfirst = l->part[k].first; m->part[i].lcount = l->part[k].count; } } }
    if (nmoc < 128) { snprintf(moc[nmoc].n, 32, "%s", name); moc[nmoc++].m = m; } return m;
}
/* ANM1: nv ni nparts nframes nclips scale; parts; clips; per vertex uv+colour; indices; frames of int16 position + int8 normal */
static struct { char n[24]; Anim3 *a; } anc[24]; static int nanc;
Anim3 *r_anim(const char *name) {
    int i, k, n, nv, ni, np, nf, nc; char f[64]; uint8_t *b, *p, *st, *ix; Anim3 *a; FVtx *v; uint16_t *id; float sc, l2; uint32_t u;
    for (i = 0; i < nanc; i++) if (!strcmp(anc[i].n, name)) return anc[i].a;
    snprintf(f, sizeof f, "%s.anm", name); b = slurp(f, &n); if (!b || memcmp(b, "ANM1", 4)) { free(b); return 0; }
    nv = rd32(b + 4); ni = rd32(b + 8); np = rd32(b + 12); nf = rd32(b + 16); nc = rd32(b + 20); u = rd32(b + 24); memcpy(&sc, &u, 4); p = b + 28; a = calloc(1, sizeof *a); a->nparts = np > 8 ? 8 : np; a->nframes = nf; a->nclips = nc > 12 ? 12 : nc; a->fr = calloc(nf, sizeof(Mesh));
    for (i = 0; i < np; i++, p += 32) if (i < 8) { memcpy(a->part[i].name, p, 23); a->part[i].first = rd32(p + 24); a->part[i].count = rd32(p + 28); a->part[i].mtl = r_mtl(a->part[i].name); if (!strncmp(a->part[i].name, "face_", 5)) { Mtl *m = a->part[i].mtl; m->albedo = r_tex(a->part[i].name); m->rough = .74f; m->flags = MF_SKIN; m->tint[0] = m->tint[1] = m->tint[2] = 1; } }
    for (i = 0; i < nc; i++, p += 16) if (i < 12) { memcpy(a->clip[i].name, p, 7); a->clip[i].first = rd32(p + 8); a->clip[i].count = rd32(p + 12); }
    st = p; ix = st + nv * 12; p = ix + ni * 2 + (ni & 1) * 2; v = malloc((size_t)nv * nf * sizeof(FVtx)); id = malloc(ni * 2); for (i = 0; i < ni; i++) id[i] = ix[i * 2] | ix[i * 2 + 1] << 8;
    for (i = 0; i < a->nparts; i++) if (a->part[i].first >= 0 && a->part[i].first + a->part[i].count <= ni) tri_order(id + a->part[i].first, a->part[i].count);
    for (i = 0; i < nv * 12; i += 12) { u = rd32(st + i); memcpy(st + i, &u, 4); u = rd32(st + i + 4); memcpy(st + i + 4, &u, 4); }
    for (k = 0; k < nf; k++) { int lo[3] = {99999, 99999, 99999}, hi[3] = {-99999, -99999, -99999}, j; Mesh *m = &a->fr[k];
        for (i = 0; i < nv; i++, p += 10) { FVtx *q = &v[k * nv + i]; float l; int8_t *g = (int8_t *)p + 6; for (j = 0; j < 3; j++) { q->p[j] = (int16_t)(p[j * 2] | p[j * 2 + 1] << 8); if (q->p[j] < lo[j]) lo[j] = q->p[j]; if (q->p[j] > hi[j]) hi[j] = q->p[j]; } q->pad = 0; l = sqrtf(g[0] * g[0] + g[1] * g[1] + g[2] * g[2]) + 1e-6f; q->n = gpu_packn(g[0] / l, g[1] / l, g[2] / l); }
        m->cx = (lo[0] + hi[0]) * .5f * sc; m->cy = (lo[1] + hi[1]) * .5f * sc; m->cz = (lo[2] + hi[2]) * .5f * sc; for (l2 = 0, j = 0; j < 3; j++) l2 += (float)(hi[j] - lo[j]) * (hi[j] - lo[j]); m->rad = .5f * sqrtf(l2) * sc; }
    gpu_frames(a->fr, nf, st, nv, id, ni, v, sc);
    free(v); free(id); free(b); if (nanc < 24) { snprintf(anc[nanc].n, 24, "%s", name); anc[nanc++].a = a; } return a;
}
#define MAXITEMS 6000
static Item3 items[MAXITEMS]; static int nitems;
void r_begin(void) { nitems = 0; r_nlights = 0; r_nocc = r_nbody = 0; }
Occ3 *r_occ_add(float d) { int i; if (r_nocc == 4) { if (occ_d[3] <= d) return 0; r_nocc--; } for (i = r_nocc++; i > 0 && occ_d[i - 1] > d; i--) { r_occ[i] = r_occ[i - 1]; occ_d[i] = occ_d[i - 1]; } occ_d[i] = d; return &r_occ[i]; }
Body3 *r_body_add(float d) { int i; if (r_nbody == 6) { if (body_d[5] <= d) return 0; r_nbody--; } for (i = r_nbody++; i > 0 && body_d[i - 1] > d; i--) { r_body[i] = r_body[i - 1]; body_d[i] = body_d[i - 1]; } body_d[i] = d; return &r_body[i]; }
void r_draw(const Mesh *m, const Mtl *mt, int first, int count, const M4 *mm, uint32_t tint) {
    Item3 *it; v3 c; float s; if (nitems >= MAXITEMS || !count) return; it = &items[nitems++]; it->mesh = m; it->mesh2 = 0; it->lo = 0; it->blend = 0; it->hid = 0; it->mtl = mt; it->first = first; it->count = count; it->m = *mm;
    it->tint[0] = powf(((tint >> 16) & 255) / 255.f, 2.2f); it->tint[1] = powf(((tint >> 8) & 255) / 255.f, 2.2f); it->tint[2] = powf((tint & 255) / 255.f, 2.2f); it->tint[3] = (tint >> 24) / 255.f;
    c = m_point(mm, V(m->cx, m->cy, m->cz)); it->x = c.x; it->y = c.y; it->z = c.z; s = sqrtf(mm->m[0] * mm->m[0] + mm->m[1] * mm->m[1] + mm->m[2] * mm->m[2]); { float s2 = sqrtf(mm->m[4] * mm->m[4] + mm->m[5] * mm->m[5] + mm->m[6] * mm->m[6]); if (s2 > s) s = s2; } it->rad = m->rad * s;
}
#ifdef GPU_STATS
float r_lod = 15;      /* as on the PS3 */
#else
float r_lod = 34;
#endif
int r_far(const Item3 *t, const View3 *v) { float dx = t->x - v->eye.x, dy = t->y - v->eye.y, dz = t->z - v->eye.z, k = tanf(v->fovy / 2) * 1.732f / (t->mtl->flags & MF_CUTOUT ? r_lod * 2.2f : r_lod); return t->lo && (dx * dx + dy * dy + dz * dz) * k * k > 1; }
void r_draw_model(const Model *m, const M4 *mm, uint32_t paint) {
    int i; if (!m) return;
    for (i = 0; i < m->nparts; i++) { int n0 = nitems; r_draw(&m->mesh, m->part[i].mtl, m->part[i].first, m->part[i].count, mm, m->part[i].mtl->flags & MF_PAINT ? paint : 0xFFFFFFFFu); if (m->lo && nitems > n0) { items[n0].lo = m->lo; items[n0].lfirst = m->part[i].lfirst; items[n0].lcount = m->part[i].lcount; } }
}
void r_draw_anim(const Anim3 *a, const char *clip, float t, int loop, const M4 *mm, uint32_t tint) {
    int i, k, n0, f0, f1; float x, fr; if (!a) return; for (k = 0; k < a->nclips; k++) if (!strcmp(a->clip[k].name, clip)) break; if (k == a->nclips) k = 0;
    if (loop) { t -= floorf(t); x = t * a->clip[k].count; } else { t = t < 0 ? 0 : t > 1 ? 1 : t; x = t * (a->clip[k].count - 1); }
    f0 = (int)x; fr = x - f0; if (f0 >= a->clip[k].count) f0 = a->clip[k].count - 1; f1 = f0 + 1; if (f1 >= a->clip[k].count) f1 = loop ? 0 : f0;
    for (i = 0; i < a->nparts; i++) { n0 = nitems; r_draw(&a->fr[a->clip[k].first + f0], a->part[i].mtl, a->part[i].first, a->part[i].count, mm, tint); if (nitems > n0 && f1 != f0 && fr > .01f) { items[n0].mesh2 = &a->fr[a->clip[k].first + f1]; items[n0].blend = fr; } }
}
#ifdef GPU_STATS
/* measuring builds: what the list costs, model by model (whole list, before culling) */
void r_stats(const Item3 *t, int count) { int i, k; static struct { const Mesh *m; int n, t; } q[400]; static int nq; if (!t) { for (k = 0; k < 28; k++) { int b = -1; const char *nm = "built mesh"; for (i = 0; i < nq; i++) if (q[i].t > 0 && (b < 0 || q[i].t > q[b].t)) b = i; if (b < 0) break; for (i = 0; i < nmoc; i++) if (&moc[i].m->mesh == q[b].m) nm = moc[i].n; for (i = 0; i < nanc; i++) if (q[b].m >= anc[i].a->fr && q[b].m < anc[i].a->fr + anc[i].a->nframes) nm = anc[i].n; printf("%6dk triangles %4d draws  %s (%d)\n", q[b].t / 1000, q[b].n, nm, q[b].m->nidx / 3); q[b].t = 0; } nq = 0; return; }
    for (i = 0; i < nq; i++) if (q[i].m == t->mesh) break; if (i == nq) { if (nq >= 400) return; q[nq].m = t->mesh; q[nq].n = q[nq].t = 0; nq++; } q[i].n++; q[i].t += count / 3; }
#endif
/* ---- what the houses hide ----
   Most of a town stands behind its first row of houses. The view is cut into upright strips a quarter of a degree wide; for every strip and a row of
   distances the steepest line of sight that still ends at a house is kept. A thing farther away whose top stays under that line in all of its strips
   cannot be seen and is left out of the picture (never out of the shadow maps). Strips and distances are rounded against hiding: the picture is the same, pixel for pixel. */
#define HC 640
#define HB 26
static struct { float x0, z0, x1, z1, top; } house[800]; static int nhouse;
void r_house(float x0, float z0, float x1, float z1, float top) { if (nhouse >= 800) return; house[nhouse].x0 = fminf(x0, x1); house[nhouse].x1 = fmaxf(x0, x1); house[nhouse].z0 = fminf(z0, z1); house[nhouse].z1 = fmaxf(z0, z1); house[nhouse++].top = top; }
void r_house_top(float top) { if (nhouse && top > house[nhouse - 1].top) house[nhouse - 1].top = top; }
/* strips that a rectangle touches, seen from the eye; 0 when it reaches behind the view */
static int strips(float ax, float az, float dx0, float dz0, float dx1, float dz1, float *lo, float *hi) {
    int i; *lo = 1e9f; *hi = -1e9f; for (i = 0; i < 4; i++) { float dx = i & 1 ? dx1 : dx0, dz = i & 2 ? dz1 : dz0, f = dx * ax + dz * az, r = dz * ax - dx * az, a; if (f < .05f * fabsf(r) + .01f) return 0; a = atan2f(r, f) * (720 / 3.1415927f) + HC / 2; if (a < *lo) *lo = a; if (a > *hi) *hi = a; } return 1;
}
static void hide(const View3 *v) {
    static float H_[HB][HC], ux[HC + 1], uz[HC + 1], at[HB]; float ax = v->at.x - v->eye.x, az = v->at.z - v->eye.z, l = sqrtf(ax * ax + az * az), lo, hi, ey = v->eye.y; int i, k, c; if (!nhouse || l < .2f) return; ax /= l; az /= l;
    for (i = 0; i <= HC; i++) { float a = (i - HC / 2) * (3.1415927f / 720), q = cosf(a), s = sinf(a); ux[i] = ax * q - az * s; uz[i] = az * q + ax * s; } for (at[0] = 5, k = 1; k < HB; k++) at[k] = at[k - 1] * 1.18f; for (k = 0; k < HB; k++) for (c = 0; c < HC; c++) H_[k][c] = -1e9f;
    for (i = 0; i < nhouse; i++) {
        float x0 = house[i].x0 - v->eye.x, x1 = house[i].x1 - v->eye.x, z0 = house[i].z0 - v->eye.z, z1 = house[i].z1 - v->eye.z, px = x0 > 0 ? x0 : x1 < 0 ? x1 : 0, pz = z0 > 0 ? z0 : z1 < 0 ? z1 : 0, h = house[i].top - ey, ix, iz, e0; int c0, c1;
        if (h < .2f || px * px + pz * pz > 250 * 250 || px * px + pz * pz < .6f * .6f || !strips(ax, az, x0, z0, x1, z1, &lo, &hi)) continue; c0 = (int)ceilf(lo); c1 = (int)floorf(hi); if (c0 < 0) c0 = 0; if (c1 > HC) c1 = HC; if (c0 >= c1) continue; ix = px != 0 ? 1 / px : 0; iz = pz != 0 ? 1 / pz : 0; k = 0;
#define NEAR_(c) (ix == 0 ? uz[c] * iz : iz == 0 ? ux[c] * ix : fminf(ux[c] * ix, uz[c] * iz))      /* one over the distance to the house along the edge of a strip */
        for (e0 = NEAR_(c0), c = c0; c < c1; c++) { float e1 = NEAR_(c + 1), m = e0 < e1 ? e0 : e1, d; e0 = e1; if (m < .002f) continue; d = 1 / m; while (k > 0 && at[k - 1] >= d) k--; while (k < HB && at[k] < d) k++; if (k < HB && h * m > H_[k][c]) H_[k][c] = h * m; }
    }
    for (k = 1; k < HB; k++) for (c = 0; c < HC; c++) if (H_[k - 1][c] > H_[k][c]) H_[k][c] = H_[k - 1][c];
    for (i = 0; i < nitems; i++) {
        Item3 *t = &items[i]; const float *m = t->m.m; float hx = t->rad, hy = t->rad, hz = t->rad, dx, dz, nx, nz, d, s; int c0, c1; t->hid = 0; if (!t->mesh->ps && m[0] == 1 && m[5] == 1 && m[10] == 1) { hx = t->mesh->hx; hy = t->mesh->hy; hz = t->mesh->hz; }
        dx = t->x - v->eye.x; dz = t->z - v->eye.z; nx = fmaxf(0, fabsf(dx) - hx); nz = fmaxf(0, fabsf(dz) - hz); d = sqrtf(nx * nx + nz * nz) * .999f; if (d < at[0] || !strips(ax, az, dx - hx, dz - hz, dx + hx, dz + hz, &lo, &hi) || lo < 0 || hi >= HC) continue;
        s = t->y + hy + .02f - ey; if (s < 0) { nx = fabsf(dx) + hx; nz = fabsf(dz) + hz; s /= sqrtf(nx * nx + nz * nz); } else s /= d; for (k = HB - 1; at[k] > d; k--); c0 = (int)floorf(lo); c1 = (int)floorf(hi); for (c = c0; c <= c1 && H_[k][c] > s; c++); t->hid = c > c1;
    }
}
/* the shadow maps keep one of a few fixed sizes: a size that follows the speed of the car moves every shadow edge in every picture */
void r_view(const View3 *v) { static float keep[2]; float *k = &keep[v->y > 0]; View3 q = *v; if (v->shadow_r > *k || v->shadow_r < *k * .7f) *k = powf(2, ceilf(log2f(v->shadow_r) * 3) / 3); q.shadow_r = *k; hide(&q); gpu_view(&q, items, nitems); }
/* ---- builder ---- */
void mb_init(MB *b, int cv, int ci) { memset(b, 0, sizeof *b); b->cv = cv; b->ci = ci; b->v = malloc(cv * sizeof(Vtx)); b->i = malloc(ci * 2); }
void mb_free(MB *b) { free(b->v); free(b->i); memset(b, 0, sizeof *b); }
void mb_reset(MB *b) { b->nv = b->ni = 0; }
int mb_v(MB *b, v3 p, v3 n, float u, float v, uint32_t c, float wind) {
    Vtx *q; if (b->nv >= b->cv || b->nv >= 65535) return 0; q = &b->v[b->nv]; q->p[0] = p.x; q->p[1] = p.y; q->p[2] = p.z; q->n[0] = (int16_t)(n.x * 32767); q->n[1] = (int16_t)(n.y * 32767); q->n[2] = (int16_t)(n.z * 32767); q->n[3] = (int16_t)(wind * 32767); q->uv[0] = u; q->uv[1] = v; q->c[0] = c >> 16; q->c[1] = c >> 8; q->c[2] = c; q->c[3] = c >> 24; return b->nv++;
}
void mb_tri(MB *b, int a, int c, int d) { if (b->ni + 3 > b->ci) return; b->i[b->ni++] = a; b->i[b->ni++] = c; b->i[b->ni++] = d; }
void mb_quad(MB *b, v3 a, v3 c, v3 d, v3 e, float u0, float v0, float u1, float v1, uint32_t col) { v3 n = vnorm(vcross(vsub(c, a), vsub(e, a))); int i = mb_v(b, a, n, u0, v0, col, 0); mb_v(b, c, n, u1, v0, col, 0); mb_v(b, d, n, u1, v1, col, 0); mb_v(b, e, n, u0, v1, col, 0); mb_tri(b, i, i + 1, i + 2); mb_tri(b, i, i + 2, i + 3); }
void mb_box(MB *b, v3 l, v3 h, float s, uint32_t c) {
    float x = (h.x - l.x) * s, y = (h.y - l.y) * s, z = (h.z - l.z) * s;
    mb_quad(b, V(l.x, l.y, h.z), V(h.x, l.y, h.z), V(h.x, h.y, h.z), V(l.x, h.y, h.z), 0, 0, x, y, c); mb_quad(b, V(h.x, l.y, l.z), V(l.x, l.y, l.z), V(l.x, h.y, l.z), V(h.x, h.y, l.z), 0, 0, x, y, c);
    mb_quad(b, V(h.x, l.y, h.z), V(h.x, l.y, l.z), V(h.x, h.y, l.z), V(h.x, h.y, h.z), 0, 0, z, y, c); mb_quad(b, V(l.x, l.y, l.z), V(l.x, l.y, h.z), V(l.x, h.y, h.z), V(l.x, h.y, l.z), 0, 0, z, y, c);
    mb_quad(b, V(l.x, h.y, h.z), V(h.x, h.y, h.z), V(h.x, h.y, l.z), V(l.x, h.y, l.z), 0, 0, x, z, c); mb_quad(b, V(l.x, l.y, l.z), V(h.x, l.y, l.z), V(h.x, l.y, h.z), V(l.x, l.y, h.z), 0, 0, x, z, c);
}
Mesh mb_mesh(MB *b) { return r_mesh(b->v, b->nv, b->i, b->ni); }
