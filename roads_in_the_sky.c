/* A Game With Roads in the Sky - a D3D9 test game drawn entirely through the
 * D3D9 HLE and shown in an SDL window.  It exercises the effects a D3D9 game
 * of that era uses, each one individually switchable, so a wrong colour can be
 * traced to a single effect.  The effect list, keys and HUD order come from
 * roads_in_the_sky_effects.h (shared with the pixel test).
 *
 * Controls: Space = jump (only from the ground, one thrust per landing),
 * gravity pulls down, the ship moves forward on its own, Left/Right steer.
 * After a crash one Space press restarts (0.3 s lock).  After the goal one
 * Space press advances to the next level (level 1 <-> harder level 2).
 * 1/2 = select level, N = next level after a win, R = restart, T = mute,
 * Esc = quit.  Level 2 is longer, narrower and faster.
 * The effect keys toggle each effect; the HUD grid shows every effect's state
 * (green = OK, red = HLE missing, grey = not built) and the window title lists
 * the counts and the names that the HLE does not provide.
 *
 * Environment: ROADS_EFFECTS = 33 chars of 1/0 (start state of each effect),
 * ROADS_SHOT = path to write one PPM frame (for the checks).
 * Not part of run_tests.sh (no test_ prefix); build with roads_in_the_sky.sh. */
#define RECOMP_GENERATED_CODE
#define _GNU_SOURCE
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL.h>
#include "win32hle.h"
#include "host.h"
#include "d3d9_hle.h"
#include "d3d9_metal.h"
#include "d3dx9_asm.h"
#include "d3dx9_hle.h"
#include "roads_in_the_sky_effects.h"

const recomp_dispatch_entry_t recomp_dispatch_table[] = { {0,0} };
const uint32_t recomp_dispatch_count = 0;
#define W 640
#define H 480
#define LANES 7
#define TILE_LEN 2.0f
#define FOG_START 8.0f
#define FOG_END 55.0f
#define FOG_COLOR 0xFF0A0C24u
#define SPEED_L1 10.0f
#define SPEED_L2 12.5f   /* level 2 is faster and therefore harder */
static uint32_t dev;
static uint32_t call(const char *n, int c, const uint32_t *a) {
    uint32_t h = hle_resolve(n);
    if (!h) { fprintf(stderr, "roads: missing export %s\n", n); return 0xFFFFFFFFu; }
    return hle_call_guest(h, c, a);
}
/* like call(), but reports "not exported" instead of dereferencing a null
 * resolver; used to probe whether the HLE provides an effect at all. */
static uint32_t trycall(const char *n, int c, const uint32_t *a) {
    uint32_t h = hle_resolve(n);
    if (!h) return 0xFFFFFFFFu;
    return hle_call_guest(h, c, a);
}
#define A(p) hle_va(p)
static uint32_t fbits(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
static uint32_t rs(uint32_t state, uint32_t value) { return call("IDirect3DDevice9::SetRenderState", 3, (uint32_t[]){ dev, state, value }); }
static uint32_t ss(uint32_t stage, uint32_t type, uint32_t value) { return call("IDirect3DDevice9::SetSamplerState", 4, (uint32_t[]){ dev, stage, type, value }); }
static uint32_t sts(uint32_t stage, uint32_t type, uint32_t value) { return call("IDirect3DDevice9::SetTextureStageState", 4, (uint32_t[]){ dev, stage, type, value }); }
static void settex(uint32_t stage, uint32_t tex) { call("IDirect3DDevice9::SetTexture", 3, (uint32_t[]){ dev, stage, tex }); }
static void *gcopy(const void *p, size_t n) { void *g = hle_alloc((uint32_t)n); memcpy(g, p, n); return g; }

/* ---- effect state lives in the shared registry roads_fx[] --------------- */

/* ---- tracks: one string per row, nearest first. '.' gap, colour letters
 * flat tiles, upper case = raised block (must be jumped over).
 * Level 1 is the gentle introduction; level 2 is longer, narrower and has
 * more gaps and raised blocks, so it is clearly harder. */
static const char *kTrack1[] = {
    "ggggggg","ggggggg","ggggggg","ggggggg","ggggggg","bbbbbbb","bbbbbbb","bbbbbbb",
    "..bbb..","..bbb..","..bbb..","yyyyyyy","yyyyyyy","y.....y","y.....y","yyyyyyy",
    "rrrrrrr","rrrRrrr","rrrrrrr","rrrrrrr","ccccccc","c.c.c.c","ccccccc","ccccccc",
    "...m...","...m...","...m...","..mmm..",".mmmmm.","mmmmmmm","GGG.GGG","ggggggg",
    "ggggggg","ggggggg",".......",".......","bbbbbbb","bbbbbbb","bbBBBbb","bbbbbbb",
    "yy...yy","yy...yy","yy...yy","yyyyyyy","rrrrrrr","r.r.r.r","rrrrrrr","ccccccc",
    "ccccccc","ccCCCcc","ccccccc",".......","mmmmmmm","mmmmmmm","wwwwwww","wwwwwww",
};
static const char *kTrack2[] = {
    "ggggggg","ggggggg","..ggg..","..ggg..","...g...","...g...","..GGG..","ggggggg",
    "bbb.bbb","bbb.bbb",".bbBbb.","bbbbbbb",".b...b.",".b...b.","bbbbbbb","yyyYYYY",
    "yyyYYYY","yy...yy",".y...y.",".yYYYy.","yyyyyyy","rrrrrrr","rrRRRrr","rrRRRrr",
    "r.....r","r.....r","rrrrrrr","ccccccc",".cc.CC.",".cc.CC.","c.....c","ccccccc",
    "...m...","..mMm..","..mMm..",".m...m.","mmmmmmm",".m.m.m.","mmmmmmm","GG.G.GG",
    "GG.G.GG",".G...G.","ggggggg",".......",".......","..bBb..","bbbbbbb","bbBBBbb",
    "b.....b","bbbbbbb","yyYyYYY","yy...yy",".y...y.","yyyyyyy","rrRRRrr","r.....r",
    "r.RRR.r","rrrrrrr",".c...c.","ccCCCcc","c.....c","ccccccc",".......","...m...",
    "..mMm..",".m...m.","mmmmmmm","mwWWWwm","mwWWWwm","mmmmmmm","wwwwwww","wwwwwww",
};
#define NROWS1 ((int)(sizeof kTrack1 / sizeof *kTrack1))
#define NROWS2 ((int)(sizeof kTrack2 / sizeof *kTrack2))
/* Active level state: the game and the capture path always go through these,
 * so the track can be switched without touching the physics or rendering. */
static int g_level = 0; /* 0 = level 1, 1 = level 2 (harder) */
static const char **g_track = kTrack1;
static int g_nrows = NROWS1;
static float level_speed(void) { return g_level == 1 ? SPEED_L2 : SPEED_L1; }
static void set_level(int lv) {
    g_level = lv ? 1 : 0;
    g_track = g_level ? kTrack2 : kTrack1;
    g_nrows = g_level ? NROWS2 : NROWS1;
}
#define NROWS (g_nrows)

static uint32_t tile_color(char t) {
    switch (t | 0x20) {
    case 'r': return 0xFFD03030u; case 'g': return 0xFF30B040u; case 'b': return 0xFF3050D0u;
    case 'y': return 0xFFE0D040u; case 'c': return 0xFF30C0C0u; case 'm': return 0xFFC040C0u;
    default:  return 0xFFE0E0E0u;
    }
}
static char tile_at(int row, int lane) {
    if (row < 0 || row >= g_nrows || lane < 0 || lane >= LANES) return '.';
    return g_track[row][lane];
}
static float tile_top(char t) { return t == '.' ? -100.0f : (t >= 'A' && t <= 'Z') ? 1.0f : 0.0f; }

/* ---- lit geometry: position, normal, colour (FVF XYZ|NORMAL|DIFFUSE) ---- */
typedef struct { float x, y, z, nx, ny, nz; uint32_t c; } vtx_t;
static vtx_t g_v[60000];
static int g_n;
static void quad(const float p[4][3], uint32_t c) {
    if (g_n + 6 > (int)(sizeof g_v / sizeof *g_v)) return;
    float ax = p[1][0] - p[0][0], ay = p[1][1] - p[0][1], az = p[1][2] - p[0][2];
    float bx = p[2][0] - p[0][0], by = p[2][1] - p[0][1], bz = p[2][2] - p[0][2];
    float nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx;
    float l = sqrtf(nx * nx + ny * ny + nz * nz); if (l > 0) nx /= l, ny /= l, nz /= l;
    static const int order[6] = { 0, 1, 2, 0, 2, 3 };
    for (int i = 0; i < 6; i++) {
        const float *q = p[order[i]];
        g_v[g_n++] = (vtx_t){ q[0], q[1], q[2], nx, ny, nz, c };
    }
}
/* Arkanoid look: bright top, darker sides (bevel), from one base colour. */
static uint32_t shade(uint32_t c, int add) {
    int a = (c >> 24) & 255, r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
    r += add; g += add; b += add;
    if (r < 0) r = 0; if (r > 255) r = 255;
    if (g < 0) g = 0; if (g > 255) g = 255;
    if (b < 0) b = 0; if (b > 255) b = 255;
    return ((uint32_t)a << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}
static void box(float x0, float x1, float y0, float y1, float z0, float z1, uint32_t c) {
    float top[4][3]   = { {x0,y1,z0}, {x0,y1,z1}, {x1,y1,z1}, {x1,y1,z0} };
    float front[4][3] = { {x0,y0,z0}, {x0,y1,z0}, {x1,y1,z0}, {x1,y0,z0} };
    float left[4][3]  = { {x0,y0,z1}, {x0,y1,z1}, {x0,y1,z0}, {x0,y0,z0} };
    float right[4][3] = { {x1,y0,z0}, {x1,y1,z0}, {x1,y1,z1}, {x1,y0,z1} };
    uint32_t side = shade(c, -28);
    quad(top, shade(c, 30)); quad(front, side); quad(left, side); quad(right, side);
}

/* ---- matrices (column form: clip = M * v) --------------------------------- */
static void mul4(const float a[16], const float b[16], float o[16]) {
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++) {
            float s = 0;
            for (int k = 0; k < 4; k++) s += a[r * 4 + k] * b[k * 4 + c];
            o[r * 4 + c] = s;
        }
}
static void transpose(const float a[16], float o[16]) {
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) o[c * 4 + r] = a[r * 4 + c];
}
static float g_shake_x, g_shake_y;   /* camera shake during the explosion */
static void camera(float cx, float cy, float cz, float view[16], float proj[16]) {
    cx += g_shake_x; cy += g_shake_y;
    float fov = 1.0f / tanf(0.5f * 1.05f), aspect = (float)W / H, zn = 0.3f, zf = 140.0f;
    float pitch = 0.32f, cp = cosf(pitch), sp = sinf(pitch);
    float v[16] = { 1, 0, 0, -cx,
                    0, cp, sp, -(cp * cy + sp * cz),
                    0, -sp, cp, -(-sp * cy + cp * cz),
                    0, 0, 0, 1 };
    float p[16] = { fov / aspect, 0, 0, 0,
                    0, fov, 0, 0,
                    0, 0, zf / (zf - zn), -zn * zf / (zf - zn),
                    0, 0, 1, 0 };
    memcpy(view, v, sizeof v); memcpy(proj, p, sizeof p);
}

static uint32_t make_shader(const char *src, int pixel) {
    uint32_t *words = NULL, n = 0;
    char err[256];
    if (d3dx9_assemble(src, (uint32_t)strlen(src), &words, &n, err, sizeof err) != 0) {
        fprintf(stderr, "assemble: %s\n%s\n", err, src); exit(1);
    }
    uint32_t *g = (uint32_t *)hle_alloc(n * 4); memcpy(g, words, n * 4); free(words);
    uint32_t *p = (uint32_t *)hle_alloc(4); *p = 0;
    call(pixel ? "IDirect3DDevice9::CreatePixelShader" : "IDirect3DDevice9::CreateVertexShader", 3,
         (uint32_t[]){ dev, A(g), A(p) });
    if (!*p) { fprintf(stderr, "shader create failed:\n%s\n", src); exit(1); }
    return *p;
}
static uint32_t make_rt(uint32_t w, uint32_t h, uint32_t *surf) {
    uint32_t *pt = (uint32_t *)hle_alloc(4); *pt = 0;
    call("IDirect3DDevice9::CreateTexture", 9,
         (uint32_t[]){ dev, w, h, 1, 1 /* RENDERTARGET */, D3DFMT_A8R8G8B8, 0 /* DEFAULT */, A(pt), 0 });
    if (!*pt) { fprintf(stderr, "render target %ux%u failed\n", w, h); exit(1); }
    uint32_t *ps = (uint32_t *)hle_alloc(4); *ps = 0;
    call("IDirect3DTexture9::GetSurfaceLevel", 3, (uint32_t[]){ *pt, 0, A(ps) });
    *surf = *ps;
    return *pt;
}
static uint32_t make_tex(uint32_t w, uint32_t h, uint32_t fmt, uint32_t pool, uint32_t *levels) {
    uint32_t *pt = (uint32_t *)hle_alloc(4); *pt = 0;
    call("IDirect3DDevice9::CreateTexture", 9,
         (uint32_t[]){ dev, w, h, levels ? *levels : 1, 0, fmt, pool, A(pt), 0 });
    return *pt;
}
/* a 1D lookup table: 1x256 (vertical) or 256x1, value in one channel */
static uint32_t make_lut(int vertical, int shift, float (*curve)(float)) {
    uint32_t w = vertical ? 1 : 256, h = vertical ? 256 : 1;
    uint32_t *pt = (uint32_t *)hle_alloc(4); *pt = 0;
    call("IDirect3DDevice9::CreateTexture", 9,
         (uint32_t[]){ dev, w, h, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, A(pt), 0 });
    uint32_t *lr = (uint32_t *)hle_alloc(8);
    call("IDirect3DTexture9::LockRect", 5, (uint32_t[]){ *pt, 0, A(lr), 0, 0 });
    for (uint32_t i = 0; i < 256; i++) {
        float v = curve(i / 255.0f);
        uint32_t b = (uint32_t)(v < 0 ? 0 : v > 1 ? 255 : v * 255.0f + 0.5f);
        MEM32(lr[1] + (vertical ? i * lr[0] : i * 4)) = b << shift;
    }
    call("IDirect3DTexture9::UnlockRect", 2, (uint32_t[]){ *pt, 0 });
    return *pt;
}
static float curve_r(float x) { return powf(x, 0.85f) * 1.05f; }
static float curve_g(float x) { return x * x * (3.0f - 2.0f * x) * 0.5f + x * 0.5f; }
static float curve_b(float x) { return 0.05f + x * 0.9f; }

/* full-target quad, pre-transformed (FVF XYZRHW|DIFFUSE|TEX1) */
static void *g_quad;
static void fullquad(float w, float h, uint32_t diffuse) {
    float v[4][7];
    const float q[4][4] = { {0,0,0,0}, {w,0,1,0}, {0,h,0,1}, {w,h,1,1} };
    for (int i = 0; i < 4; i++) {
        v[i][0] = q[i][0] - 0.5f; v[i][1] = q[i][1] - 0.5f; v[i][2] = 0; v[i][3] = 1;
        memcpy(&v[i][4], &diffuse, 4); v[i][5] = q[i][2]; v[i][6] = q[i][3];
    }
    memcpy(g_quad, v, sizeof v);
    call("IDirect3DDevice9::SetFVF", 2, (uint32_t[]){ dev, 0x144 });
    call("IDirect3DDevice9::DrawPrimitiveUP", 5, (uint32_t[]){ dev, 5, 2, A(g_quad), 28 });
}
static void rect(float x0, float y0, float x1, float y1, uint32_t diffuse) {
    float v[4][7];
    const float q[4][2] = { {x0,y0}, {x1,y0}, {x0,y1}, {x1,y1} };
    for (int i = 0; i < 4; i++) {
        v[i][0] = q[i][0] - 0.5f; v[i][1] = q[i][1] - 0.5f; v[i][2] = 0; v[i][3] = 1;
        memcpy(&v[i][4], &diffuse, 4); v[i][5] = v[i][6] = 0;
    }
    memcpy(g_quad, v, sizeof v);
    call("IDirect3DDevice9::SetFVF", 2, (uint32_t[]){ dev, 0x144 });
    call("IDirect3DDevice9::DrawPrimitiveUP", 5, (uint32_t[]){ dev, 5, 2, A(g_quad), 28 });
}
static void set_rt(uint32_t surf) { call("IDirect3DDevice9::SetRenderTarget", 3, (uint32_t[]){ dev, 0, surf }); }
static void set_ds(uint32_t surf) { call("IDirect3DDevice9::SetDepthStencilSurface", 2, (uint32_t[]){ dev, surf }); }
static void shaders(uint32_t vs, uint32_t ps) {
    call("IDirect3DDevice9::SetVertexShader", 2, (uint32_t[]){ dev, vs });
    call("IDirect3DDevice9::SetPixelShader", 2, (uint32_t[]){ dev, ps });
}
static void psconst(uint32_t reg, float a, float b, float c, float d) {
    float k[4] = { a, b, c, d };
    call("IDirect3DDevice9::SetPixelShaderConstantF", 4, (uint32_t[]){ dev, reg, A(gcopy(k, 16)), 1 });
}
static void vsconst(uint32_t reg, const float *v, uint32_t n) {
    call("IDirect3DDevice9::SetVertexShaderConstantF", 4, (uint32_t[]){ dev, reg, A(gcopy(v, n * 16)), n });
}

/* ---- per-effect application.  Each returns the HRESULT of its defining call
 * (0 = the HLE executed it).  Called once at start-up to classify every effect
 * and, when enabled, again around the scene so the effect is really applied. */
static uint32_t apply_effect(int idx) {
    /* Accumulator of real call results only.  Classification never uses it:
     * roads_probe_effect() is the single defining-call source of the status. */
    uint32_t hr = D3D_OK;
    switch (idx) {
    case FX_DIRLIGHT: {
        D3DLIGHT9 l; memset(&l, 0, sizeof l);
        l.Type = D3DLIGHT_DIRECTIONAL; l.Diffuse = (D3DCOLORVALUE){0.75f,0.75f,0.75f,1};
        float d[3] = {0.4f,-0.8f,0.45f}, n = sqrtf(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]);
        l.Direction = (D3DVECTOR){d[0]/n,d[1]/n,d[2]/n};
        hr = trycall("IDirect3DDevice9::SetLight", 3, (uint32_t[]){dev,0,A(gcopy(&l,sizeof l))});
        hr |= trycall("IDirect3DDevice9::LightEnable", 3, (uint32_t[]){dev,0,1});
        hr |= rs(137, 1); hr |= rs(141,1); hr |= rs(145,1); hr |= rs(147,1);   /* LIGHTING, colour from vertex */
        break; }
    case FX_POINTLIGHT: {
        D3DLIGHT9 l; memset(&l, 0, sizeof l);
        l.Type = D3DLIGHT_POINT; l.Diffuse = (D3DCOLORVALUE){1,0.6f,0.3f,1};
        l.Position = (D3DVECTOR){0,3,-2}; l.Range = 40.0f; l.Attenuation0 = 1.0f;
        hr = trycall("IDirect3DDevice9::SetLight", 3, (uint32_t[]){dev,1,A(gcopy(&l,sizeof l))});
        hr |= trycall("IDirect3DDevice9::LightEnable", 3, (uint32_t[]){dev,1,1});
        break; }
    case FX_SPOTLIGHT: {
        D3DLIGHT9 l; memset(&l, 0, sizeof l);
        l.Type = D3DLIGHT_SPOT; l.Diffuse = (D3DCOLORVALUE){0.8f,0.8f,1,1};
        l.Position = (D3DVECTOR){0,6,-4}; l.Direction = (D3DVECTOR){0,-1,1};
        l.Range = 60.0f; l.Theta = 0.6f; l.Phi = 0.9f; l.Falloff = 1.0f;
        hr = trycall("IDirect3DDevice9::SetLight", 3, (uint32_t[]){dev,2,A(gcopy(&l,sizeof l))});
        hr |= trycall("IDirect3DDevice9::LightEnable", 3, (uint32_t[]){dev,2,1});
        break; }
    case FX_MULTILIGHT:
        hr = trycall("IDirect3DDevice9::LightEnable", 3, (uint32_t[]){dev,0,1});
        hr |= trycall("IDirect3DDevice9::LightEnable", 3, (uint32_t[]){dev,1,1});
        break;
    case FX_PERPIXEL: {
        uint32_t *ps = (uint32_t *)hle_alloc(4); *ps = 0;
        hr = trycall("IDirect3DDevice9::GetPixelShader", 2, (uint32_t[]){dev,A(ps)});
        break; }
    case FX_VFOG:
        hr |= rs(ROADS_RS_FOGENABLE, 1); hr |= rs(ROADS_RS_FOGCOLOR, FOG_COLOR);
        hr |= rs(ROADS_RS_FOGTABLEMODE, ROADS_D3DFOG_LINEAR);
        hr |= rs(ROADS_RS_FOGSTART, fbits(FOG_START)); hr |= rs(ROADS_RS_FOGEND, fbits(FOG_END));
        break;
    case FX_PFOG:
        hr |= rs(ROADS_RS_FOGENABLE, 1); hr |= rs(ROADS_RS_FOGTABLEMODE, ROADS_D3DFOG_EXP);
        /* EXP fog is exp(-density*d): with the public start/end span the
         * equivalent density is the inverse of (end - start). */
        hr |= rs(ROADS_RS_FOGDENSITY, fbits(1.0f / (FOG_END - FOG_START)));
        break;
    case FX_RFOG:
        hr |= rs(ROADS_RS_RANGEFOGENABLE, 1); hr |= rs(ROADS_RS_FOGENABLE, 1);
        break;
    case FX_MULTITEX:
        hr |= sts(0, 1, 2); hr |= sts(0, 2, 0);                     /* COLOROP selectarg1, ARG1 diffuse */
        hr |= sts(1, 1, 2); hr |= sts(1, 2, 1);                     /* second stage modulate */
        break;
    case FX_LIGHTMAP:
        hr |= sts(1, 1, 4); hr |= sts(1, 2, 2); hr |= sts(1, 3, 0);       /* lightmap: multiply by texture */
        break;
    case FX_MIPANISO:
        hr |= ss(0, 7, 2);                                    /* MIPFILTER linear */
        hr |= ss(0, 9, 4);                                    /* MAXANISOTROPY 4 */
        hr |= ss(0, 5, 3); hr |= ss(0, 6, 3);                       /* MAG/MIN linear */
        break;
    case FX_TEXTRANS:
        hr |= sts(0, 24, 2);                                  /* TEXTURETRANSFORMFLAGS = COUNT2 */
        break;
    case FX_CUBEENV:
        hr |= sts(1, 1, 2); hr |= sts(1, 2, 0); hr |= sts(1, 18, 0);      /* stage 1 as env map coordinate */
        break;
    case FX_VOLUME:
        hr |= sts(0, 1, 2); hr |= sts(0, 2, 0);
        break;
    case FX_PROJ:
        hr |= sts(0, 24, 1);                                  /* COUNT1 projective flag */
        break;
    case FX_SRGBDXT:
        hr = trycall("IDirect3DDevice9::SetTexture", 3, (uint32_t[]){dev,0,0});
        hr |= trycall("IDirect3DDevice9::SetSamplerState", 4, (uint32_t[]){dev,0,1,0}); /* ADDRESSU */
        break;
    case FX_RELIEF:
        hr |= sts(0, 1, 2); hr |= sts(0, 2, 0); hr |= sts(0, 4, 2); hr |= sts(0, 5, 1);   /* bump env: ES/HE bump map */
        break;
    case FX_BLEND:
        hr |= rs(27, 1); hr |= rs(21, 2);                           /* ALPHABLENDENABLE, BLENDOP add */
        hr |= rs(19, 5); hr |= rs(20, 6);                           /* SRCALPHA / INVSRCALPHA */
        hr |= rs(27, 0);
        break;
    case FX_ALPHATEST:
        hr |= rs(15, 1); hr |= rs(24, 0x80); hr |= rs(25, 5);             /* ALPHATESTENABLE, ref 0x80, GREATER */
        break;
    case FX_COLORMASK:
        hr |= rs(168, 0x0F);                                  /* COLORWRITEENABLE all channels */
        hr |= rs(17, 1);                                      /* DITHERENABLE */
        break;
    case FX_FILLMODE:
        hr |= rs(4, 2);                                       /* FILLMODE solid */
        hr |= rs(5, 1);                                       /* SHADEMODE gouraud */
        break;
    case FX_STENCIL:
        hr |= rs(7, 1);
        hr = trycall("IDirect3DDevice9::SetRenderState", 3, (uint32_t[]){dev,52,1}); /* STENCILENABLE */
        break;
    case FX_ZBIAS:
        hr |= rs(23, 4);                                      /* ZBIAS */
        hr = trycall("IDirect3DDevice9::SetRenderState", 3, (uint32_t[]){dev,174,1}); /* SCISSORTESTENABLE */
        break;
    case FX_POINTSPRITE:
        hr |= rs(75, 1); hr |= rs(76, 0);                           /* POINTSPRITES, scale off */
        hr |= rs(75, 0);
        break;
    case FX_INSTANCING:
        hr = trycall("IDirect3DDevice9::SetStreamSourceFreq", 4, (uint32_t[]){dev,0,1,0});
        break;
    case FX_VTEXMORPH:
        hr = trycall("IDirect3DDevice9::SetTexture", 3, (uint32_t[]){dev,0,0}); /* vertex texture stage 0 */
        break;
    case FX_BLOOM: case FX_GRADE: case FX_HDRBLUR: case FX_MOTIONHEAT: {
        uint32_t *ps = (uint32_t *)hle_alloc(4); *ps = 0;
        hr = trycall("IDirect3DDevice9::GetRenderTarget", 3, (uint32_t[]){dev,0,A(ps)});
        break; }
    case FX_MSAAQUERY: {
        uint32_t *pq = (uint32_t *)hle_alloc(4); *pq = 0;
        hr = trycall("IDirect3DDevice9::GetRenderTarget", 3, (uint32_t[]){dev,0,A(pq)});
        break; }
    case FX_DXFXSPRITE: {
        uint32_t *ps = (uint32_t *)hle_alloc(4); *ps = 0;
        hr = trycall("IDirect3DDevice9::GetTexture", 3, (uint32_t[]){dev,0,A(ps)});
        break; }
    case FX_SHADERVER: {
        uint32_t *ps = (uint32_t *)hle_alloc(4); *ps = 0;
        hr = trycall("IDirect3DDevice9::GetPixelShader", 2, (uint32_t[]){dev,A(ps)});
        break; }
    default: {
        uint32_t *pv = (uint32_t *)hle_alloc(4); *pv = 0;
        hr = trycall("IDirect3DDevice9::GetRenderState", 3,
                     (uint32_t[]){dev,ROADS_RS_FILLMODE,A(pv)});
        break; }
    }
    return hr;
}

static void probe_effects(void) {
    /* One shared defining-call table for game and test; no local shortcuts. */
    for (int i = 0; i < FX_COUNT; i++)
        roads_classify(i, roads_probe_effect(i, dev, gcopy));
    /* reset any state the probes changed so the first frame starts clean */
    rs(ROADS_RS_LIGHTING, 0); rs(ROADS_RS_FOGENABLE, 0); rs(ROADS_RS_ALPHABLENDENABLE, 0);
    rs(ROADS_RS_ALPHATESTENABLE, 0); rs(ROADS_RS_POINTSPRITEENABLE, 0); rs(ROADS_RS_FILLMODE, 2);
    rs(ROADS_RS_BLENDOP, ROADS_D3DBLENDOP_ADD);
    rs(ROADS_RS_DEPTHBIAS, 0); rs(ROADS_RS_STENCILENABLE, 0);
    rs(ROADS_RS_SEPARATEALPHABLENDENABLE, 0);
}

static uint32_t g_dsobj;
static uint32_t mkbuf(uint32_t n) {
    uint16_t *wfx = (uint16_t *)hle_alloc(18);
    memset(wfx, 0, 18); wfx[0] = 1; wfx[1] = 2; wfx[2] = 22050; wfx[4] = 88200u & 0xFFFFu; wfx[5] = 88200u >> 16;
    wfx[6] = 4; wfx[7] = 16;
    uint32_t *desc = (uint32_t *)hle_alloc(20), *out = (uint32_t *)hle_alloc(4);
    desc[0] = 20; desc[1] = 0; desc[2] = n; desc[3] = 0; desc[4] = A(wfx);
    call("IDirectSound::CreateSoundBuffer", 4, (uint32_t[]){ g_dsobj, A(desc), A(out), 0 });
    return *out;
}
/* Fill a 44100-byte (16-bit stereo, 22050 Hz) buffer.  Lock takes eight
 * arguments (this, offset, bytes, &p1, &n1, &p2, &n2, flags); the sample
 * pointer is written to p1 (lr[0]) and the byte count to n1.  Each frame is
 * 4 bytes (2 x int16), so 44100 bytes hold 11025 frames. */
static void fill(uint32_t buf, void (*gen)(int16_t *, int)) {
    uint32_t *lr = (uint32_t *)hle_alloc(8), *pn1 = (uint32_t *)hle_alloc(4);
    lr[0] = lr[1] = 0; *pn1 = 0;
    uint32_t hr = call("IDirectSoundBuffer::Lock", 8,
                       (uint32_t[]){ buf, 0, 44100, A(lr), A(pn1), 0, 0, 0 });
    int16_t *s = (int16_t *)hle_ptr(lr[0]);
    if (hr == 0 && s && *pn1) gen(s, *pn1 / 4);
    call("IDirectSoundBuffer::Unlock", 2, (uint32_t[]){ buf, 0 });
}
static void motor_gen(int16_t *s, int n) {
    for (int i = 0; i < n; i++) {
        float t = (float)i / 22050.0f;
        short v = (short)(3000.0f * sinf(2.0f * 3.14159f * 110.0f * t) +
                          1000.0f * sinf(2.0f * 3.14159f * 220.0f * t));
        s[2*i] = s[2*i+1] = v;
    }
}
static void flap_gen(int16_t *s, int n) {
    for (int i = 0; i < n; i++) {
        float t = (float)i / 22050.0f;
        float f = 200.0f + 800.0f * (t / 0.5f);
        short v = (short)(8000.0f * sinf(2.0f * 3.14159f * f * t) * (1.0f - t / 0.5f));
        s[2*i] = s[2*i+1] = v;
    }
}
static void crash_gen(int16_t *s, int n) {
    for (int i = 0; i < n; i++) {
        short v = (short)((rand() % 30000 - 15000) * (1.0f - (float)i / n));
        s[2*i] = s[2*i+1] = v;
    }
}
static void restart_gen(int16_t *s, int n) {
    for (int i = 0; i < n; i++) {
        float t = (float)i / 22050.0f;
        short v = (short)(6000.0f * sinf(2.0f * 3.14159f * 880.0f * t) * (1.0f - t / 0.5f));
        s[2*i] = s[2*i+1] = v;
    }
}
static void goal_gen(int16_t *s, int n) {
    for (int i = 0; i < n; i++) {
        float t = (float)i / 22050.0f;
        float f = 440.0f + 1320.0f * (t / 0.5f);
        short v = (short)(7000.0f * sinf(2.0f * 3.14159f * f * t) * (1.0f - t / 0.5f));
        s[2*i] = s[2*i+1] = v;
    }
}

/* ---- deterministic screenshot capture ----------------------------------- */
/* ROADS_SHOT names the directory, ROADS_CASES is "name/mask;scene:..." with a
 * 33-character 1/0 mask per case.  ROADS_NOSHAKE freezes the crash camera so
 * the shock-wave and the camera shake can be separated by a pixel test. */
typedef struct { char name[64]; char mask[FX_COUNT + 1]; int crash, noshake; } cap_t;
static cap_t caps[32];
static int ncaps, cap_i, cap_frame, capture_mode, cap_noshake;
static const char *shot_dir;
static uint32_t cap_base = 1000;

static void parse_cases(void) {
    const char *list = getenv("ROADS_CASES");
    shot_dir = getenv("ROADS_SHOT");
    if (!list || !shot_dir) return;
    char buf[2048];
    strncpy(buf, list, sizeof buf - 1); buf[sizeof buf - 1] = 0;
    char *save1 = NULL, *one = strtok_r(buf, ":", &save1);
    while (one && ncaps < (int)(sizeof caps / sizeof *caps)) {
        char *slash = strchr(one, '/'), *semi = strchr(one, ';');
        if (!slash || !semi || semi < slash) { one = strtok_r(NULL, ":", &save1); continue; }
        *slash = 0; *semi = 0;
        cap_t *c = &caps[ncaps];
        memset(c, 0, sizeof *c);
        strncpy(c->name, one, sizeof c->name - 1);
        strncpy(c->mask, slash + 1, FX_COUNT);
        c->mask[FX_COUNT] = 0;
        if (strstr(semi + 1, "crash")) c->crash = 1;
        if (strstr(semi + 1, "noshake")) c->noshake = 1;
        ncaps++;
        one = strtok_r(NULL, ":", &save1);
    }
    capture_mode = ncaps > 0;
    cap_noshake = getenv("ROADS_NOSHAKE") != NULL;
}

static void write_ppm(const char *name, const uint32_t *p) {
    char path[512];
    snprintf(path, sizeof path, "%s/%s.ppm", shot_dir, name);
    FILE *f = fopen(path, "wb");
    if (!f) { fprintf(stderr, "ROADS_SHOT: cannot write %s\n", path); return; }
    fprintf(f, "P6\n%d %d\n255\n", W, H);
    for (int i = 0; i < W * H; i++) {
        uint8_t b[3] = { (uint8_t)(p[i] >> 16), (uint8_t)(p[i] >> 8), (uint8_t)p[i] };
        fwrite(b, 1, 3, f);
    }
    fclose(f);
}

int main(void) {
    parse_cases();
    recomp_host_init();
    win32hle_register(win32hle_d3d9);
    win32hle_register(win32hle_dsound);
    win32hle_register(win32hle_d3dx9);
    win32hle_register(win32hle_d3d9);
    win32hle_register(win32hle_dsound);
    if (hle_d3d9_metal_enable() != 0) { fprintf(stderr, "Metal unavailable\n"); return 1; }
    uint32_t d3d9 = call("Direct3DCreate9", 1, (uint32_t[]){ 32 });
    D3DPRESENT_PARAMETERS *pp = (D3DPRESENT_PARAMETERS *)hle_alloc(sizeof(*pp));
    memset(pp, 0, sizeof(*pp));
    pp->BackBufferWidth = W; pp->BackBufferHeight = H;
    pp->BackBufferFormat = D3DFMT_A8R8G8B8; pp->BackBufferCount = 1; pp->Windowed = 1;
    pp->EnableAutoDepthStencil = 1; pp->AutoDepthStencilFormat = D3DFMT_D24S8;
    uint32_t *pd = (uint32_t *)hle_alloc(4); *pd = 0;
    call("IDirect3D9::CreateDevice", 7, (uint32_t[]){ d3d9, 0, D3DDEVTYPE_HAL, 0,
         D3DCREATE_HARDWARE_VERTEXPROCESSING, A(pp), A(pd) });
    if (!*pd) { fprintf(stderr, "CreateDevice failed\n"); return 1; }
    dev = *pd;
    uint32_t *pbb = (uint32_t *)hle_alloc(4), *pds = (uint32_t *)hle_alloc(4);
    call("IDirect3DDevice9::GetRenderTarget", 3, (uint32_t[]){ dev, 0, A(pbb) });
    call("IDirect3DDevice9::GetDepthStencilSurface", 2, (uint32_t[]){ dev, A(pds) });
    uint32_t bb = *pbb, ds = *pds;

    probe_effects();

    /* lighting + fog in a vertex shader: c0-3 clip matrix, c4 light direction,
     * c5 (fog end, 1/(end-start)), c6 fog colour, c7 (0, kd, ambient, 1) */
    uint32_t vs_lit = make_shader(
        "vs_2_0\ndcl_position v0\ndcl_normal v1\ndcl_color v2\n"
        "dp4 r0.x, v0, c0\ndp4 r0.y, v0, c1\ndp4 r0.z, v0, c2\ndp4 r0.w, v0, c3\nmov oPos, r0\n"
        "dp3 r1.x, v1, -c4\nmax r1.x, r1.x, c7.x\nmad r1.x, r1.x, c7.y, c7.z\n"
        "mul r3, v2, r1.x\nmov r3.w, v2.w\n"
        "add r2.x, c5.x, -r0.w\nmul r2.x, r2.x, c5.y\nmax r2.x, r2.x, c7.x\nmin r2.x, r2.x, c7.w\n"
        "sub r4, r3, c6\nmad oD0, r4, r2.x, c6\n", 0);
    uint32_t ps_col = make_shader("ps_2_0\ndcl v0\nmov oC0, v0\n", 1);
    uint32_t ps_bright = make_shader(
        "ps_2_0\ndcl t0.xy\ndcl_2d s0\ntexld r0, t0, s0\nsub r0, r0, c0\nmul_sat r0, r0, c1\nmov oC0, r0\n", 1);
    uint32_t ps_blur = make_shader(
        "ps_2_0\ndcl t0.xy\ndcl_2d s0\n"
        "add r1, t0, c2\nadd r2, t0, c3\nadd r3, t0, c4\nadd r4, t0, c5\n"
        "texld r1, r1, s0\ntexld r2, r2, s0\ntexld r3, r3, s0\ntexld r4, r4, s0\n"
        "add r0, r1, r2\nadd r0, r0, r3\nadd r0, r0, r4\nmul r0, r0, c6\nmov oC0, r0\n", 1);
    uint32_t ps_grade = make_shader(
        "ps_1_1\ntex t0\ntexreg2ar t1, t0\ntexreg2gb t2, t0\ntexreg2gb t3, t0\n"
        "add r0.rgb, t1, t3\nadd r0.rgb, r0, t2\n+mov r0.a, v0.a\n", 1);
    /* heat / shock-wave distortion: offset the screen UV by a per-frame vector */
    uint32_t ps_distort = make_shader(
        "ps_2_0\ndcl t0.xy\ndcl_2d s0\nadd r0.xy, t0, c1.xy\ntexld r0, r0, s0\nmov oC0, r0\n", 1);

    uint8_t decl[32] = { 0 };                    /* POSITION f3 @0, NORMAL f3 @12, COLOR @24 */
    decl[4] = 2; decl[6] = 0;
    decl[8 + 2] = 12; decl[8 + 4] = 2; decl[8 + 6] = 3;
    decl[16 + 2] = 24; decl[16 + 4] = 4; decl[16 + 6] = 10;
    decl[24] = 0xFF; decl[28] = 17;
    uint32_t *pdecl = (uint32_t *)hle_alloc(4); *pdecl = 0;
    call("IDirect3DDevice9::CreateVertexDeclaration", 3, (uint32_t[]){ dev, A(gcopy(decl, 32)), A(pdecl) });

    uint32_t scene_s, small_s, post_s;
    uint32_t scene_t = make_rt(W, H, &scene_s), small_t = make_rt(W / 4, H / 4, &small_s), post_t = make_rt(W, H, &post_s);
    uint32_t lut_r = make_lut(1, 16, curve_r), lut_g = make_lut(0, 8, curve_g), lut_b = make_lut(1, 0, curve_b);

    /* fixed-function material */
    D3DMATERIAL9 mat; memset(&mat, 0, sizeof mat);
    mat.Diffuse = mat.Ambient = (D3DCOLORVALUE){ 1, 1, 1, 1 };
    call("IDirect3DDevice9::SetMaterial", 2, (uint32_t[]){ dev, A(gcopy(&mat, sizeof mat)) });

    SDL_Window *win = NULL;
    SDL_Renderer *ren = NULL;
    SDL_Texture *tex = NULL;
    if (!capture_mode) {
        if (SDL_Init(SDL_INIT_VIDEO) != 0) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
        win = SDL_CreateWindow("A Game With Roads in the Sky (D3D9 HLE)", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                               W * 2, H * 2, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
        ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_PRESENTVSYNC);
        tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, W, H);
        SDL_RenderSetLogicalSize(ren, W, H);
    }
    static uint32_t px[W * H];
    void *gv = hle_alloc(sizeof g_v);
    g_quad = hle_alloc(4 * 28);

    /* ---- DirectSound: motor, flap, crash, restart, goal (programmatic) ---- */
    int sound_on = 1;
    uint32_t dsobj = 0, mot_buf = 0, flap_buf = 0, crash_buf = 0, restart_buf = 0, goal_buf = 0;
    uint32_t *a3 = (uint32_t *)hle_alloc(12);
    if (!capture_mode && call("DirectSoundCreate", 3, (uint32_t[]){ 0, A(a3), 0 }) == 0) dsobj = a3[0];
    g_dsobj = dsobj;
    if (dsobj) {
        mot_buf = mkbuf(44100); fill(mot_buf, motor_gen);
        flap_buf = mkbuf(44100); fill(flap_buf, flap_gen);
        crash_buf = mkbuf(44100); fill(crash_buf, crash_gen);
        restart_buf = mkbuf(44100); fill(restart_buf, restart_gen);
        goal_buf = mkbuf(44100); fill(goal_buf, goal_gen);
        call("IDirectSoundBuffer::Play", 4, (uint32_t[]){ mot_buf, 0, 0, 1 });
    }

    /* ROADS_EFFECTS: 33 chars of 1/0, the start state of each effect. */
    {
        const char *fx = getenv("ROADS_EFFECTS");
        if (fx && (int)strlen(fx) >= FX_COUNT)
            for (int i = 0; i < FX_COUNT; i++) roads_fx[i].enabled = fx[i] == '1';
    }

    /* Level selection: ROADS_LEVEL=2 starts directly in the harder level
     * (used for manual checks); the deterministic capture path always uses
     * level 1 so the pixel tests stay stable. */
    set_level(0);
    if (getenv("ROADS_LEVEL") && getenv("ROADS_LEVEL")[0] == '2') set_level(1);

    float ship_x = 0, ship_y = 0, vy = 0, z = 0;
    int on_ground = 1; /* single jump: only true while resting on a tile */
    int dead = 0, won = 0, running = 1;
    uint32_t cap_now = cap_base;
    uint32_t last = SDL_GetTicks(), fps_t = last, frames = 0;
    float fps = 0;
    uint32_t dead_since = 0, won_since = 0;
    int space_prev = 0, space_press = 0;
    typedef struct { float x, y, z, vx, vy, vz, life, size; } part_t;
    static part_t parts[256];
    int nparts = 0;
    float expl_x = 0, expl_y = 0, expl_z = 0;

    while (running) {
        uint32_t now;
        float dt;
        const Uint8 *k = NULL;
        if (capture_mode) {
            /* Fixed timestep and fixed game state: identical pixels on every
             * run, independent of windowing or audio timing.  The first frame
             * uses the base time; later captures advance cumulatively so crash
             * effects keep their relative timing across cases. */
            const cap_t *c = &caps[cap_i];
            uint32_t dt_ms = cap_frame ? 16u : 0u;
            if (cap_i + 1 < ncaps && caps[cap_i + 1].crash && !c->crash)
                dt_ms = 100u;
            cap_now += dt_ms;
            now = cap_now;
            cap_frame++;
            dt = (float)dt_ms / 1000.0f;
            for (int i = 0; i < FX_COUNT; i++) roads_fx[i].enabled = c->mask[i] == '1';
            set_level(0); /* captures always show level 1 for stable pixels */
            ship_x = 0; ship_y = 0; vy = 0; z = 16.5f * TILE_LEN;
            on_ground = 1;
            dead = c->crash; won = 0; nparts = 0;
            g_shake_x = g_shake_y = 0;
            if (dead) {
                dead_since = now - 100u;   /* flash and shock wave are active */
                expl_x = ship_x; expl_y = ship_y; expl_z = z;
                nparts = 128;
                for (int i = 0; i < nparts; i++) {
                    float a = (float)i * 13.0f * 3.14159f / 128.0f;
                    float sp = 8.0f + (float)(i % 20) * 0.5f;
                    parts[i].x = expl_x; parts[i].y = expl_y + 0.4f; parts[i].z = expl_z;
                    parts[i].vx = cosf(a) * sp; parts[i].vy = sinf(a) * sp; parts[i].vz = 0;
                    parts[i].life = 0.9f; parts[i].size = 2.0f + (float)(i % 8);
                }
                if (!c->noshake) {
                    g_shake_x = 0.20f * sinf((float)now * 0.09f);
                    g_shake_y = 0.20f * cosf((float)now * 0.11f);
                }
            }
        } else {
            SDL_Event e;
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_QUIT) running = 0;
                if (e.type != SDL_KEYDOWN) continue;
                if (e.key.keysym.sym == SDLK_ESCAPE) { running = 0; continue; }
                if (e.key.keysym.sym == SDLK_r) { ship_x = ship_y = vy = z = 0; on_ground = 1; dead = won = 0; nparts = 0; g_shake_x = g_shake_y = 0; continue; }
                if (e.key.keysym.sym == SDLK_t) { sound_on = !sound_on; hle_dsound_set_master(sound_on ? 1.0f : 0.0f); continue; }
                /* Level keys: 1/2 jump straight to a level, n advances after a win. */
                if (e.key.keysym.sym == SDLK_1) { set_level(0); ship_x = ship_y = vy = z = 0; on_ground = 1; dead = won = 0; nparts = 0; g_shake_x = g_shake_y = 0; continue; }
                if (e.key.keysym.sym == SDLK_2) { set_level(1); ship_x = ship_y = vy = z = 0; on_ground = 1; dead = won = 0; nparts = 0; g_shake_x = g_shake_y = 0; continue; }
                if (e.key.keysym.sym == SDLK_n && won) {
                    if (g_level == 0) set_level(1); else set_level(0);
                    ship_x = ship_y = vy = z = 0; on_ground = 1; dead = won = 0; nparts = 0;
                    g_shake_x = g_shake_y = 0;
                    if (sound_on && restart_buf) call("IDirectSoundBuffer::Play", 4, (uint32_t[]){ restart_buf, 0, 0, 0 });
                    continue;
                }
                for (int i = 0; i < FX_COUNT; i++)
                    if (roads_fx[i].key == e.key.keysym.sym) { roads_fx[i].enabled ^= 1; break; }
            }
            now = SDL_GetTicks();
            dt = (now - last) / 1000.0f; last = now;
            if (dt > 0.05f) dt = 0.05f;
            k = SDL_GetKeyboardState(NULL);
        }
        frames++;
        if (!capture_mode && now - fps_t >= 500) { fps = frames * 1000.0f / (now - fps_t); frames = 0; fps_t = now; }
        int space_now = k ? k[SDL_SCANCODE_SPACE] != 0 : 0;
        space_press = space_now && !space_prev;
        space_prev = space_now;

        /* ---- gameplay (not in deterministic capture mode) ----
         * Jump rule: a jump (Space) is only allowed while resting on the
         * ground or a raised platform.  Once airborne, further presses do
         * nothing until the ship lands again (no Flappy-Bird multi-jump). */
        if (!capture_mode && !dead && !won) {
            if (k[SDL_SCANCODE_LEFT]) ship_x -= 5 * dt;
            if (k[SDL_SCANCODE_RIGHT]) ship_x += 5 * dt;
            if (space_press && on_ground) { vy = 6.0f; on_ground = 0; if (sound_on && flap_buf) call("IDirectSoundBuffer::Play", 4, (uint32_t[]){ flap_buf, 0, 0, 0 }); }
            vy -= 24.0f * dt;
            ship_y += vy * dt;
            z += level_speed() * dt;
            int row = (int)floorf(z / TILE_LEN), lane = (int)floorf(ship_x + LANES * 0.5f);
            float ground = tile_top(tile_at(row, lane));
            if (ground < -50.0f) {
                on_ground = 0; /* over a gap: airborne by definition */
            } else if (ship_y < ground && ship_y > ground - 0.3f && vy <= 0) {
                ship_y = ground; vy = 0; on_ground = 1;
            } else if (ship_y <= ground + 0.02f && vy <= 0 && ship_y >= ground - 0.02f) {
                ship_y = ground; vy = 0; on_ground = 1;
            } else if (ship_y > ground + 0.02f) {
                on_ground = 0;
            }
            int nrow = (int)floorf((z + 0.4f) / TILE_LEN);
            if (tile_top(tile_at(nrow, lane)) > ship_y + 0.05f && nrow != row) { dead = 1; dead_since = now; expl_x = ship_x; expl_y = ship_y; expl_z = z; nparts = 0; if (sound_on && crash_buf) call("IDirectSoundBuffer::Play", 4, (uint32_t[]){ crash_buf, 0, 0, 0 }); }
            if (ship_y < -8) { dead = 1; dead_since = now; expl_x = ship_x; expl_y = ship_y; expl_z = z; nparts = 0; if (sound_on && crash_buf) call("IDirectSoundBuffer::Play", 4, (uint32_t[]){ crash_buf, 0, 0, 0 }); }
            if (row >= g_nrows + 2) {
                won = 1; won_since = now; nparts = 0;
                /* Celebration particles: golden fountain at the ship. */
                for (int i = 0; i < 128; i++) {
                    float a = (float)i * 13.0f * 3.14159f / 128.0f;
                    float sp = 5.0f + (float)(i % 16) * 0.5f;
                    parts[i].x = ship_x; parts[i].y = ship_y + 0.5f; parts[i].z = z + 0.6f;
                    parts[i].vx = cosf(a) * sp; parts[i].vy = 4.0f + (float)(i % 8); parts[i].vz = sinf(a) * sp * 0.3f;
                    parts[i].life = 1.5f; parts[i].size = 2.0f + (float)(i % 6);
                }
                nparts = 128;
                if (sound_on && goal_buf) call("IDirectSoundBuffer::Play", 4, (uint32_t[]){ goal_buf, 0, 0, 0 });
            }
        } else if (!capture_mode && won) {
            /* Goal celebration drifts on while the overlay fades in; Space
             * (after the same 0.3 s lock as a crash) advances: level 1 -> the
             * harder level 2, level 2 -> back to level 1. */
            for (int i = 0; i < nparts; i++) {
                part_t *p = &parts[i];
                p->x += p->vx * dt; p->y += p->vy * dt; p->z += p->vz * dt;
                p->vy -= 8.0f * dt;
                p->life -= dt * 0.5f;
                if (p->life < 0) p->life = 0;
            }
            g_shake_x = g_shake_y = 0;
            if (now - won_since >= 300 && space_press) {
                if (g_level == 0) set_level(1); else set_level(0);
                ship_x = ship_y = vy = z = 0; on_ground = 1; dead = won = 0; nparts = 0;
                g_shake_x = g_shake_y = 0;
                if (sound_on && restart_buf) call("IDirectSoundBuffer::Play", 4, (uint32_t[]){ restart_buf, 0, 0, 0 });
            }
        } else if (!capture_mode && dead) {
            if (nparts < 256 && (now - dead_since) < 500 && (nparts % 4) == 0) {
                for (int i = 0; i < 4 && nparts < 256; i++) {
                    float ang = (float)(nparts * 13) * 3.14159f / 128.0f;
                    float sp = 8.0f + (float)(nparts % 20) * 0.5f;
                    parts[nparts].x = expl_x; parts[nparts].y = expl_y; parts[nparts].z = expl_z;
                    parts[nparts].vx = cosf(ang) * sp; parts[nparts].vy = sinf(ang) * sp + 4.0f; parts[nparts].vz = 0;
                    parts[nparts].life = 1.0f; parts[nparts].size = 2.0f + (float)(nparts % 8);
                    nparts++;
                }
            }
            /* camera shake decays over 0.5 s */
            float se = (now - dead_since) / 500.0f; if (se > 1) se = 1;
            float amp = 0.25f * (1.0f - se);
            g_shake_x = amp * sinf((float)now * 0.09f);
            g_shake_y = amp * cosf((float)now * 0.11f);
            if (now - dead_since >= 300 && space_press) {
                ship_x = ship_y = vy = 0; z = 0; on_ground = 1; dead = 0; won = 0; nparts = 0;
                g_shake_x = g_shake_y = 0;
                if (sound_on && restart_buf) call("IDirectSoundBuffer::Play", 4, (uint32_t[]){ restart_buf, 0, 0, 0 });
            }
        }

        /* ---- geometry: Arkanoid blocks with visible gaps ----
         * Each road block stands slightly apart from its neighbours (wider
         * insets in x and z), so the track reads as separate bricks. The
         * bevel shading in box() adds the Arkanoid top-light look. */
        g_n = 0;
        int first = (int)floorf(z / TILE_LEN) - 2;
        for (int r = first; r < first + 60; r++)
            for (int l = 0; l < LANES; l++) {
                char t = tile_at(r, l);
                if (t == '.') continue;
                float x0 = l - LANES * 0.5f, z0 = r * TILE_LEN, top = tile_top(t);
                box(x0 + 0.07f, x0 + 0.93f, top - 0.35f, top, z0 + 0.10f, z0 + TILE_LEN - 0.10f, tile_color(t));
            }
        /* Level-end gate: a golden finish line with two posts and a beam at
         * the last row, so the end of the level is visible from far away. */
        {
            float gz0 = (float)g_nrows * TILE_LEN;
            float gx0 = -LANES * 0.5f, gx1 = LANES * 0.5f;
            box(gx0, gx1, -0.05f, 0.06f, gz0, gz0 + 0.4f, 0xFFFFD700u);
            box(gx0, gx0 + 0.3f, 0.0f, 3.0f, gz0, gz0 + 0.4f, 0xFFFFD700u);
            box(gx1 - 0.3f, gx1, 0.0f, 3.0f, gz0, gz0 + 0.4f, 0xFFFFD700u);
            box(gx0, gx1, 2.7f, 3.0f, gz0, gz0 + 0.4f, 0xFFFFD700u);
        }
        {
            float sx = ship_x, sy = ship_y + 0.15f, sz = z + 0.6f;
            uint32_t body = dead ? 0xFF802020u : 0xFFB0B0C8u;
            float l[4][3]  = { {sx-0.4f,sy,sz-0.5f}, {sx-0.1f,sy+0.25f,sz+0.6f}, {sx,sy+0.3f,sz-0.5f}, {sx,sy+0.3f,sz-0.5f} };
            float rgt[4][3]= { {sx,sy+0.3f,sz-0.5f}, {sx+0.1f,sy+0.25f,sz+0.6f}, {sx+0.4f,sy,sz-0.5f}, {sx+0.4f,sy,sz-0.5f} };
            float back[4][3]={ {sx-0.4f,sy,sz-0.5f}, {sx,sy+0.3f,sz-0.5f}, {sx+0.4f,sy,sz-0.5f}, {sx+0.4f,sy,sz-0.5f} };
            quad(l, body); quad(rgt, body); quad(back, 0xFFFF8030u);
        }

        float view[16], proj[16], clip[16], vt[16], pt[16];
        camera(ship_x * 0.6f, ship_y * 0.5f + 2.6f, z - 4.5f, view, proj);
        mul4(proj, view, clip);
        transpose(view, vt); transpose(proj, pt);

        int post = roads_fx[FX_BLOOM].enabled || roads_fx[FX_GRADE].enabled || (dead && roads_fx[FX_MOTIONHEAT].enabled);
        call("IDirect3DDevice9::BeginScene", 1, (uint32_t[]){ dev });
        set_rt(post ? scene_s : bb);
        set_ds(ds);
        call("IDirect3DDevice9::Clear", 7, (uint32_t[]){ dev, 0, 0, 3, FOG_COLOR, fbits(1.0f), 0 });
        rs(7, 1); rs(14, 1); rs(22, 1); rs(27, 0); rs(15, 0); rs(75, 0); /* 22 = CULLMODE, NONE = 1 (0 ist kein gueltiges D3DCULL) */
        for (uint32_t s = 0; s < 4; s++) settex(s, 0);

        if (roads_fx[FX_DIRLIGHT].enabled || roads_fx[FX_POINTLIGHT].enabled || roads_fx[FX_SPOTLIGHT].enabled || roads_fx[FX_MULTILIGHT].enabled) {
            float ident[16] = { 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1 };
            call("IDirect3DDevice9::SetTransform", 3, (uint32_t[]){ dev, 256, A(gcopy(ident, 64)) });
            call("IDirect3DDevice9::SetTransform", 3, (uint32_t[]){ dev, 2, A(gcopy(vt, 64)) });
            call("IDirect3DDevice9::SetTransform", 3, (uint32_t[]){ dev, 3, A(gcopy(pt, 64)) });
            shaders(0, 0);
            call("IDirect3DDevice9::SetFVF", 2, (uint32_t[]){ dev, 0x52 });
            rs(137, 1);
            rs(139, 0xFF595959u);
            rs(141, 1); rs(145, 1); rs(147, 1);
            apply_effect(FX_DIRLIGHT);
            if (roads_fx[FX_POINTLIGHT].enabled) apply_effect(FX_POINTLIGHT); else trycall("IDirect3DDevice9::LightEnable", 3, (uint32_t[]){dev,1,0});
            if (roads_fx[FX_SPOTLIGHT].enabled) apply_effect(FX_SPOTLIGHT); else trycall("IDirect3DDevice9::LightEnable", 3, (uint32_t[]){dev,2,0});
            rs(ROADS_RS_FOGENABLE, roads_fx[FX_VFOG].enabled || roads_fx[FX_PFOG].enabled || roads_fx[FX_RFOG].enabled);
            rs(ROADS_RS_FOGCOLOR, FOG_COLOR);
            if (roads_fx[FX_PFOG].enabled) { rs(ROADS_RS_FOGTABLEMODE, ROADS_D3DFOG_EXP); rs(ROADS_RS_FOGDENSITY, fbits(1.0f / (FOG_END - FOG_START))); rs(ROADS_RS_FOGSTART, fbits(FOG_START)); rs(ROADS_RS_FOGEND, fbits(FOG_END)); }
            else if (roads_fx[FX_RFOG].enabled) { rs(ROADS_RS_FOGTABLEMODE, ROADS_D3DFOG_LINEAR); rs(ROADS_RS_RANGEFOGENABLE, 1); }
            else { rs(ROADS_RS_FOGTABLEMODE, ROADS_D3DFOG_LINEAR); rs(ROADS_RS_FOGSTART, fbits(FOG_START)); rs(ROADS_RS_FOGEND, fbits(FOG_END)); }
        } else {
            rs(ROADS_RS_LIGHTING, 0); rs(ROADS_RS_FOGENABLE, 0);
            float c4[4] = { 0.4f, -0.8f, 0.45f, 0 };
            float c5[4] = { roads_fx[FX_VFOG].enabled ? FOG_END : 1e6f, roads_fx[FX_VFOG].enabled ? 1.0f / (FOG_END - FOG_START) : 1e-6f, 0, 0 };
            float c6[4] = { ((FOG_COLOR >> 16) & 255) / 255.0f, ((FOG_COLOR >> 8) & 255) / 255.0f, (FOG_COLOR & 255) / 255.0f, 1 };
            float c7[4] = { 0, 0.75f, 0.35f, 1 };
            vsconst(0, clip, 4); vsconst(4, c4, 1); vsconst(5, c5, 1); vsconst(6, c6, 1); vsconst(7, c7, 1);
            call("IDirect3DDevice9::SetVertexDeclaration", 2, (uint32_t[]){ dev, *pdecl });
            shaders(vs_lit, ps_col);
        }
        /* extra per-effect state (texture / blend / fill / mask / scissor) */
        if (roads_fx[FX_MULTITEX].enabled) { apply_effect(FX_MULTITEX); settex(1, lut_r); }
        if (roads_fx[FX_LIGHTMAP].enabled) { apply_effect(FX_LIGHTMAP); settex(1, lut_g); }
        if (roads_fx[FX_MIPANISO].enabled) apply_effect(FX_MIPANISO);
        if (roads_fx[FX_TEXTRANS].enabled) apply_effect(FX_TEXTRANS);
        if (roads_fx[FX_COLORMASK].enabled) apply_effect(FX_COLORMASK);
        if (roads_fx[FX_ALPHATEST].enabled) apply_effect(FX_ALPHATEST); else rs(15, 0);
        if (roads_fx[FX_FILLMODE].enabled) apply_effect(FX_FILLMODE);
        if (roads_fx[FX_ZBIAS].enabled) apply_effect(FX_ZBIAS);

        for (int at = 0; at < g_n; at += 3000) {
            int cnt = g_n - at < 3000 ? g_n - at : 3000;
            memcpy(gv, &g_v[at], (size_t)cnt * sizeof(vtx_t));
            call("IDirect3DDevice9::DrawPrimitiveUP", 5, (uint32_t[]){ dev, 4, (uint32_t)(cnt / 3), A(gv), sizeof(vtx_t) });
        }
        rs(ROADS_RS_LIGHTING, 0); rs(ROADS_RS_FOGENABLE, 0); rs(15, 0); rs(168, 0x0F); rs(17, 0); rs(4, 2);
        for (uint32_t s = 1; s < 4; s++) settex(s, 0);
        sts(0, 1, 2); sts(0, 2, 0);

        /* ship shadow (part of the reflection/stencil effect).
         * Hidden when there is no ground (gap) or when the ship itself is
         * below the road surface: the shadow would then float above the ship. */
        if (roads_fx[FX_STENCIL].enabled) {
            int lane = (int)floorf(ship_x + LANES * 0.5f), row = (int)floorf((z + 0.6f) / TILE_LEN);
            float gy = tile_top(tile_at(row, lane));
            if (gy > -50.0f && ship_y >= gy) {
                float h = ship_y - gy, a = 0.55f / (1.0f + h);
                uint32_t col = (uint32_t)(a * 255.0f) << 24;
                float sx = ship_x, sz = z + 0.6f, y = gy + 0.01f;
                vtx_t q[6] = { {sx-0.45f,y,sz-0.6f,0,1,0,col}, {sx-0.45f,y,sz+0.6f,0,1,0,col}, {sx+0.45f,y,sz+0.6f,0,1,0,col},
                               {sx-0.45f,y,sz-0.6f,0,1,0,col}, {sx+0.45f,y,sz+0.6f,0,1,0,col}, {sx+0.45f,y,sz-0.6f,0,1,0,col} };
                float c7[4] = { 0, 0, 1, 1 }, c5[4] = { 1e6f, 1e-6f, 0, 0 };
                float c4[4] = { 0, -1, 0, 0 };
                vsconst(0, clip, 4); vsconst(4, c4, 1); vsconst(5, c5, 1); vsconst(7, c7, 1);
                call("IDirect3DDevice9::SetVertexDeclaration", 2, (uint32_t[]){ dev, *pdecl });
                shaders(vs_lit, ps_col);
                rs(27, 1); rs(19, 5); rs(20, 6); rs(14, 0);
                memcpy(gv, q, sizeof q);
                call("IDirect3DDevice9::DrawPrimitiveUP", 5, (uint32_t[]){ dev, 4, 2, A(gv), sizeof(vtx_t) });
                rs(27, 0); rs(14, 1);
            }
        }

        /* ---- explosion: point sprites, additive glow, smoke, light flash ---- */
        if (dead && nparts > 0) {
            float el = 1.0f - (float)(now - dead_since) / 1500.0f;
            if (el < 0) el = 0;
            /* point-light flash at the crash for the first 200 ms */
            if (roads_fx[FX_POINTLIGHT].enabled && (now - dead_since) < 200) {
                D3DLIGHT9 l; memset(&l, 0, sizeof l);
                l.Type = D3DLIGHT_POINT; l.Diffuse = (D3DCOLORVALUE){1,0.7f,0.3f,1};
                l.Position = (D3DVECTOR){expl_x, expl_y + 1, expl_z}; l.Range = 60.0f; l.Attenuation0 = 1.0f;
                trycall("IDirect3DDevice9::SetLight", 3, (uint32_t[]){dev,1,A(gcopy(&l,sizeof l))});
                trycall("IDirect3DDevice9::LightEnable", 3, (uint32_t[]){dev,1,1});
            }
            /* smoke: a few large, dark, alpha-blended quads rising from the crash */
            if (roads_fx[FX_POINTSPRITE].enabled) {
                rs(27, 1); rs(19, 5); rs(20, 6); rs(14, 0);
                float c7[4] = { 0, 0, 1, 1 }, c5[4] = { 1e6f, 1e-6f, 0, 0 }, c4[4] = { 0, -1, 0, 0 };
                vsconst(0, clip, 4); vsconst(4, c4, 1); vsconst(5, c5, 1); vsconst(7, c7, 1);
                call("IDirect3DDevice9::SetVertexDeclaration", 2, (uint32_t[]){ dev, *pdecl });
                shaders(vs_lit, ps_col);
                for (int i = 0; i < 6; i++) {
                    float rise = (float)(now - dead_since) / 1000.0f * (1.0f + i * 0.3f);
                    float sz = 1.0f + rise * 1.5f + i * 0.4f;
                    uint32_t a = (uint32_t)(el * 90.0f); if (a > 90) a = 90;
                    uint32_t col = (a << 24) | 0x303030u;
                    float cx = expl_x + sinf(i * 1.7f) * 0.6f, cy = expl_y + rise, cz = expl_z;
                    vtx_t q[6] = { {cx-sz,cy,cz-sz,0,1,0,col}, {cx-sz,cy,cz+sz,0,1,0,col}, {cx+sz,cy,cz+sz,0,1,0,col},
                                   {cx-sz,cy,cz-sz,0,1,0,col}, {cx+sz,cy,cz+sz,0,1,0,col}, {cx+sz,cy,cz-sz,0,1,0,col} };
                    memcpy(gv, q, sizeof q);
                    call("IDirect3DDevice9::DrawPrimitiveUP", 5, (uint32_t[]){ dev, 4, 2, A(gv), sizeof(vtx_t) });
                }
                rs(27, 0); rs(14, 1);
            }
            /* glowing particles (additive point sprites) */
            rs(27, 1); rs(19, 1); rs(20, 2); rs(14, 0);
            call("IDirect3DDevice9::SetRenderState", 3, (uint32_t[]){ dev, 75, 1 });
            call("IDirect3DDevice9::SetRenderState", 3, (uint32_t[]){ dev, 76, 0 });
            float c7[4] = { 1, 1, 1, el };
            vsconst(7, c7, 1);
            call("IDirect3DDevice9::SetFVF", 2, (uint32_t[]){ dev, 0x144 });
            shaders(0, 0);
            for (int i = 0; i < nparts; i += 3000) {
                int cnt = nparts - i < 3000 ? nparts - i : 3000;
                float v[256][7];   /* a whole particle batch, not just four points */
                for (int j = 0; j < cnt; j++) {
                    part_t *p = &parts[i + j];
                    float t = 1.0f - p->life;
                    p->x += p->vx * dt; p->y += p->vy * dt; p->z += p->vz * dt;
                    p->vy -= 20.0f * dt;
                    p->life -= dt * 0.8f;
                    if (p->life < 0) p->life = 0;
                    float s = p->size * (1.0f - t) * el;
                    v[j][0] = p->x - 0.5f; v[j][1] = p->y - 0.5f; v[j][2] = 0; v[j][3] = 1;
                    uint32_t c = 0xFFFF0000u | (uint32_t)(255 * p->life * el) << 8 | (uint32_t)(255 * p->life * el);
                    memcpy(&v[j][4], &c, 4);
                    v[j][5] = 0; v[j][6] = 0;
                    (void)s;
                }
                memcpy(gv, v, (size_t)cnt * 28);
                call("IDirect3DDevice9::DrawPrimitiveUP", 5, (uint32_t[]){ dev, 5, (uint32_t)cnt, A(gv), 28 });
            }
            rs(27, 0); rs(14, 1);
            call("IDirect3DDevice9::SetRenderState", 3, (uint32_t[]){ dev, 75, 0 });
        }

        /* ---- goal celebration: golden fountain plus a fading overlay ---- */
        if (won && nparts > 0) {
            float el = 1.0f - (float)(now - won_since) / 3000.0f;
            if (el < 0) el = 0;
            rs(27, 1); rs(19, 1); rs(20, 2); rs(14, 0);
            call("IDirect3DDevice9::SetRenderState", 3, (uint32_t[]){ dev, 75, 1 });
            call("IDirect3DDevice9::SetRenderState", 3, (uint32_t[]){ dev, 76, 0 });
            float c7[4] = { 1, 1, 1, el };
            vsconst(7, c7, 1);
            call("IDirect3DDevice9::SetFVF", 2, (uint32_t[]){ dev, 0x144 });
            shaders(0, 0);
            for (int i = 0; i < nparts; i += 256) {
                int cnt = nparts - i < 256 ? nparts - i : 256;
                float v[256][7];
                for (int j = 0; j < cnt; j++) {
                    part_t *p = &parts[i + j];
                    v[j][0] = p->x - 0.5f; v[j][1] = p->y - 0.5f; v[j][2] = 0; v[j][3] = 1;
                    uint32_t g = (uint32_t)(200 * p->life * el + 55);
                    if (g > 255) g = 255;
                    uint32_t c = 0xFF000000u | (255u << 16) | (g << 8) | 0x20u;
                    memcpy(&v[j][4], &c, 4);
                    v[j][5] = 0; v[j][6] = 0;
                }
                memcpy(gv, v, (size_t)cnt * 28);
                call("IDirect3DDevice9::DrawPrimitiveUP", 5, (uint32_t[]){ dev, 5, (uint32_t)cnt, A(gv), 28 });
            }
            rs(27, 0); rs(14, 1);
            call("IDirect3DDevice9::SetRenderState", 3, (uint32_t[]){ dev, 75, 0 });
        }

        /* ---- post-processing ---- */
        rs(7, 0); rs(14, 0);
        for (uint32_t s = 0; s < 4; s++) { ss(s, 1, 3); ss(s, 2, 3); ss(s, 5, 2); ss(s, 6, 2); }
        /* The post/bloom passes below blit a texture with the fixed-function
         * pipeline (shaders(0,0)).  Stage 0 was left at SELECTARG1(DIFFUSE)
         * for the 3D geometry (line ~787); an FFP blit must select the texture
         * instead, otherwise it writes the full-white quad diffuse over the
         * frame.  (The old HLE clobbered D3DTA_DIFFUSE to TEXTURE and hid this;
         * the HLE is now spec-correct, so the blit must ask for TEXTURE.) */
        sts(0, 1, 2); sts(0, 2, 2);   /* COLOROP SELECTARG1, COLORARG1 TEXTURE */
        uint32_t graded_src = scene_t;
        if (post) {
            graded_src = scene_t;
            if (roads_fx[FX_BLOOM].enabled) {
                set_ds(0);
                set_rt(small_s);
                settex(0, scene_t);
                shaders(0, ps_bright);
                psconst(0, 0.8f, 0.8f, 0.8f, 0);
                psconst(1, 4.0f, 4.0f, 4.0f, 1);
                fullquad(W / 4, H / 4, 0xFFFFFFFFu);
                set_rt(post_s);
                settex(0, scene_t);
                shaders(0, 0);
                fullquad(W, H, 0xFFFFFFFFu);
                settex(0, small_t);
                shaders(0, ps_blur);
                float du = 1.5f / (W / 4), dv = 1.5f / (H / 4);
                psconst(2, -du, -dv, 0, 0); psconst(3, du, -dv, 0, 0); psconst(4, -du, dv, 0, 0); psconst(5, du, dv, 0, 0);
                psconst(6, 0.15f, 0.15f, 0.15f, 0.0f);
                rs(27, 1); rs(19, 2); rs(20, 2);
                fullquad(W, H, 0xFFFFFFFFu);
                rs(27, 0);
                graded_src = post_t;
            }
            /* heat / shock-wave distortion during the explosion */
            if (dead && roads_fx[FX_MOTIONHEAT].enabled) {
                float w = (now - dead_since) / 1000.0f;
                float amp = w < 0.6f ? 0.02f * (1.0f - w / 0.6f) : 0.0f;
                set_rt(post_s);
                settex(0, graded_src);
                shaders(0, ps_distort);
                psconst(1, amp * sinf(w * 40.0f), amp * cosf(w * 37.0f), 0, 0);
                fullquad(W, H, 0xFFFFFFFFu);
                graded_src = post_t;
            }
        }
        if (roads_fx[FX_GRADE].enabled) {
            set_ds(0);
            set_rt(bb);
            settex(0, graded_src); settex(1, lut_r); settex(2, lut_g); settex(3, lut_b);
            shaders(0, ps_grade);
            fullquad(W, H, 0xFFFFFFFFu);
            for (uint32_t s = 0; s < 4; s++) settex(s, 0);
        } else if (post) {
            /* no grade but a post target was used: blit it to the back buffer */
            set_ds(0);
            set_rt(bb);
            settex(0, graded_src);
            shaders(0, 0);
            fullquad(W, H, 0xFFFFFFFFu);
            settex(0, 0);
        }

        /* ---- HUD: effect state grid (no speed display: fixed speed) ---- */
        set_rt(bb);
        shaders(0, 0);
        settex(0, 0);
        /* The HUD rects are FFP draws coloured by the per-vertex diffuse, so
         * stage 0 must select DIFFUSE (the post-processing blits above left it
         * on TEXTURE).  No texture is bound, so selecting TEXTURE would sample
         * an unbound texture and the status colours would be lost. */
        sts(0, 1, 2); sts(0, 2, 0);   /* COLOROP SELECTARG1, COLORARG1 DIFFUSE */
        /* The HUD is screen-space UI: keep depth testing and blending
         * deterministic even when scene effects toggled them earlier. */
        rs(7, 0); rs(14, 0); rs(15, 0); rs(27, 0);
        rs(ROADS_RS_COLORWRITEENABLE, 0x0F);
        rs(ROADS_RS_FILLMODE, 2);
        rs(ROADS_RS_DITHERENABLE, 0);
        rs(ROADS_RS_FOGENABLE, 0);
        /* effect grid: 11 columns, colour = status, dimmed when toggled off */
        for (int i = 0; i < FX_COUNT; i++) {
            int col = i % 11, row = i / 11;
            float x0 = 16 + col * 16, y0 = 16 + row * 16;
            uint32_t c = roads_fx[i].status == FX_STATUS_OK ? 0xFF40E060u
                      : roads_fx[i].status == FX_STATUS_HLE_MISSING ? 0xFFE04030u : 0xFF808080u;
            if (!roads_fx[i].enabled) c = (c & 0x00FFFFFFu) | 0x40000000u;   /* dim */
            rect(x0, y0, x0 + 13, y0 + 13, c);
        }
        /* Low-alpha swatches: alpha test GREATER 0x80 discards alpha 0x40;
         * source-alpha blending halves an alpha 0x80 green over the dark
         * scene.  Both are real scene draws, not just HUD indicators. */
        if (roads_fx[FX_ALPHATEST].enabled) apply_effect(FX_ALPHATEST); else rs(15, 0);
        rect(20, 56, 48, 84, 0x4000FF00u);
        rs(15, 0);
        rs(27, roads_fx[FX_BLEND].enabled ? 1 : 0); rs(19, 5); rs(20, 6);
        rect(60, 56, 88, 84, 0x8000FF00u);
        rs(27, 0);
        /* Level indicator (top right): one gold tile for level 1, two for the
         * harder level 2, so the active level is always visible. */
        rect(600, 16, 613, 29, 0xFFFFD700u);
        rect(616, 16, 629, 29, g_level == 1 ? 0xFFFFD700u : 0xFF404040u);
        /* Goal overlay: fade the scene towards white and draw a golden
         * banner with a dark core.  Only in the live game (capture never
         * sets won), so the pixel tests stay deterministic. */
        if (won && !capture_mode) {
            float t = (float)(now - won_since) / 1200.0f;
            if (t > 1.0f) t = 1.0f;
            if (t > 0.0f) {
                rs(27, 1); rs(19, 5); rs(20, 6);
                rect(0, 0, W, H, ((uint32_t)(t * 110.0f) << 24) | 0xFFFFFFu);
                rs(27, 0);
            }
            uint32_t banner = (((now - won_since) / 400) % 2 == 0) ? 0xFFFFD700u : 0xFFFFEFA0u;
            rect(200, 200, 440, 280, banner);
            rect(210, 210, 430, 270, 0xFF101010u);
            rect(220, 232, 420, 248, 0xFFFFD700u);
        }
        rs(ROADS_RS_FOGENABLE, 0);
        call("IDirect3DDevice9::EndScene", 1, (uint32_t[]){ dev });
        set_ds(ds);
        hle_d3d9_metal_read_pixels(0, 0, W, H, px, W * 4);

        if (capture_mode) {
            write_ppm(caps[cap_i].name, px);
            if (++cap_i >= ncaps) running = 0;
        } else {
            SDL_UpdateTexture(tex, NULL, px, W * 4);
            SDL_RenderClear(ren);
            SDL_RenderCopy(ren, tex, NULL, NULL);
            SDL_RenderPresent(ren);
            int nok = 0, nhle = 0, nnb = 0;
            for (int i = 0; i < FX_COUNT; i++) {
                if (roads_fx[i].status == FX_STATUS_OK) nok++;
                else if (roads_fx[i].status == FX_STATUS_HLE_MISSING) nhle++;
                else nnb++;
            }
            char title[256];
            snprintf(title, sizeof title, "A Game With Roads in the Sky (D3D9 HLE) | Level %d | OK %d  HLE missing %d  n.b. %d %s",
                     g_level + 1, nok, nhle, nnb,
                     won ? (g_level == 0 ? "| GOAL! Space = Level 2" : "| GOAL! Space = Level 1") : dead ? "| CRASH! R" : "");
            SDL_SetWindowTitle(win, title);
        }
    }
    if (!capture_mode) SDL_Quit();
    return 0;
}