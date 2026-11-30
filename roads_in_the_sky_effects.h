/* Shared effect registry and defining-call probes for
 * "A Game With Roads in the Sky".
 *
 * The game and the pixel test include this file.  roads_fx[] is the ONE
 * registry: name, key, on/off state, classification and HRESULT.  Both sides
 * classify an effect with roads_probe_effect(), so the HUD, ROADS_EFFECTS,
 * ROADS_SHOT captures and the report cannot drift apart.
 *
 * Public D3D9/D3DX9 documentation only; no game content. */
#ifndef ROADS_IN_THE_SKY_EFFECTS_H
#define ROADS_IN_THE_SKY_EFFECTS_H

#include <stdint.h>
#include <string.h>

enum {
    FX_DIRLIGHT = 0,   /* Directional light, material, specular (fixed function) */
    FX_POINTLIGHT,     /* Point light */
    FX_SPOTLIGHT,      /* Spot light */
    FX_MULTILIGHT,     /* Several lights at once */
    FX_PERPIXEL,       /* Per-pixel lighting (ps_2_0) */
    FX_VFOG,           /* Vertex fog, linear */
    FX_PFOG,           /* Pixel fog, exp/exp2 */
    FX_RFOG,           /* Range fog */
    FX_MULTITEX,       /* Multiple texture stages (D3DTOP) */
    FX_LIGHTMAP,       /* Lightmap / detail texture (second stage) */
    FX_MIPANISO,       /* Mipmaps, trilinear / anisotropic filtering */
    FX_TEXTRANS,       /* Texture transform animation (D3DTTFF) */
    FX_CUBEENV,        /* Cube environment mapping */
    FX_VOLUME,         /* Volume texture */
    FX_PROJ,           /* Projective texture */
    FX_SRGBDXT,        /* sRGB / DXT texture formats */
    FX_RELIEF,         /* Normal / parallax / bump environment mapping */
    FX_BLEND,          /* All D3DBLEND / D3DBLENDOP modes */
    FX_ALPHATEST,      /* Alpha test */
    FX_COLORMASK,      /* Colour write mask + dithering */
    FX_FILLMODE,       /* Fill mode + flat / Gouraud shading */
    FX_STENCIL,        /* Reflection / stencil shadow volume / shadow map */
    FX_ZBIAS,          /* Z bias, scissor, user clip planes */
    FX_POINTSPRITE,    /* Point sprites / particles */
    FX_INSTANCING,     /* Instancing (SetStreamSourceFreq), streams, skinning */
    FX_VTEXMORPH,      /* Vertex texture fetch, morphing */
    FX_BLOOM,          /* Bloom over a render target */
    FX_GRADE,          /* Colour grading (ps_1_1 lookup tables) */
    FX_HDRBLUR,        /* HDR float target, tone mapping, blur, depth of field */
    FX_MOTIONHEAT,     /* Motion blur, heat distortion, edge filter */
    FX_MSAAQUERY,      /* Occlusion query / MSAA / multiple render targets */
    FX_DXFXSPRITE,     /* ID3DXEffect techniques/passes, ID3DXSprite/Font HUD */
    FX_SHADERVER,      /* Shaders vs/ps 1.1, 2.0 and 3.0 */
    FX_COUNT
};

#define FX_STATUS_OK          0
#define FX_STATUS_HLE_MISSING 1
#define FX_STATUS_NOT_BUILT   2

typedef struct {
    const char *name;      /* HUD name and report row */
    char key;              /* unique toggle key */
    int enabled;           /* ROADS_EFFECTS / toggle state */
    int status;            /* FX_STATUS_* */
    uint32_t hresult;      /* HRESULT of the defining call (0 when OK) */
} fx_meta_t;

/* The single registry.  Initial status is NOT_BUILT until probed. */
static fx_meta_t roads_fx[FX_COUNT] = {
    { "Directional light",      '1', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Point light",            '2', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Spot light",             '3', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Multiple lights",        '4', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Per-pixel lighting",     '5', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Vertex fog (linear)",    '6', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Pixel fog (exp/exp2)",   '7', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Range fog",              '8', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Multi-texture stages",   '9', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Lightmap / detail",      '0', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Mipmaps / anisotropic",  'a', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Texture transform",      'b', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Cube environment map",   'c', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Volume texture",         'd', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Projective texture",     'e', 1, FX_STATUS_NOT_BUILT, 0 },
    { "sRGB / DXT formats",     'f', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Relief / bump mapping",  'g', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Blend / blend-op modes", 'h', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Alpha test",             'i', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Colour mask / dither",   'j', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Fill mode / flat shade", 'k', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Reflection / stencil",   'l', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Z bias / scissor/clip",  'm', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Point sprites",          'n', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Instancing / skinning",  'o', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Vertex texture / morph", 'p', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Bloom",                  'q', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Colour grading",         'w', 1, FX_STATUS_NOT_BUILT, 0 },
    { "HDR / blur / DoF",       's', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Motion blur / heat",     'u', 1, FX_STATUS_NOT_BUILT, 0 },
    { "MSAA / MRT / query",     'v', 1, FX_STATUS_NOT_BUILT, 0 },
    { "D3DXEffect / sprite",    'x', 1, FX_STATUS_NOT_BUILT, 0 },
    { "Shader versions",        'y', 1, FX_STATUS_NOT_BUILT, 0 },
};

/* Public render-state / texture-stage values used by the probes. */
#define ROADS_RS_FOGENABLE        28u
#define ROADS_RS_FOGCOLOR         34u
#define ROADS_RS_FOGTABLEMODE     35u
#define ROADS_RS_FOGSTART         36u
#define ROADS_RS_FOGEND           37u
#define ROADS_RS_FOGDENSITY       38u
#define ROADS_RS_RANGEFOGENABLE   48u
#define ROADS_RS_LIGHTING        137u
#define ROADS_RS_AMBIENT         139u
#define ROADS_RS_ALPHATESTENABLE  15u
#define ROADS_RS_ALPHAREF         24u
#define ROADS_RS_ALPHAFUNC        25u
#define ROADS_RS_SRCBLEND         19u
#define ROADS_RS_DESTBLEND        20u
#define ROADS_RS_BLENDOP         171u
#define ROADS_RS_ALPHABLENDENABLE 27u
#define ROADS_RS_STENCILENABLE    52u
#define ROADS_RS_FILLMODE          4u
#define ROADS_RS_SHADEMODE         5u
#define ROADS_RS_COLORWRITEENABLE 168u
#define ROADS_RS_DITHERENABLE     17u
#define ROADS_RS_POINTSPRITEENABLE 75u
#define ROADS_RS_POINTSCALEENABLE 76u
#define ROADS_RS_DEPTHBIAS       195u
#define ROADS_RS_SCISSORTESTENABLE 174u
#define ROADS_RS_SEPARATEALPHABLENDENABLE 206u
#define ROADS_RS_SRCBLENDALPHA   207u
#define ROADS_RS_DESTBLENDALPHA  208u
#define ROADS_TSS_COLOROP          1u
#define ROADS_TSS_COLORARG1        2u
#define ROADS_TSS_COLORARG2        3u
#define ROADS_TSS_BUMPENVMAT00     7u
#define ROADS_TSS_BUMPENVMAT01     8u
#define ROADS_TSS_BUMPENVMAT10     9u
#define ROADS_TSS_BUMPENVMAT11    10u
#define ROADS_TSS_TEXCOORDINDEX   11u
#define ROADS_TSS_TEXTURETRANSFORMFLAGS 24u
#define ROADS_SAMP_MAGFILTER       5u
#define ROADS_SAMP_MINFILTER       6u
#define ROADS_SAMP_MIPFILTER       7u
#define ROADS_SAMP_MAXANISOTROPY   9u
#define ROADS_TTFF_COUNT2          2u
#define ROADS_TTFF_PROJECTED     256u
#define ROADS_D3DFOG_LINEAR        3u
#define ROADS_D3DFOG_EXP           1u
#define ROADS_D3DCMP_GREATER       5u
#define ROADS_D3DBLENDOP_ADD       1u
#define ROADS_D3DBLEND_ZERO        1u
#define ROADS_D3DBLEND_ONE         2u
#define ROADS_D3DBLEND_SRCALPHA    5u
#define ROADS_D3DBLEND_INVSRCALPHA 6u
#define ROADS_D3DBLENDOP_SUBTRACT  2u
#define ROADS_D3DQUERY_OCCLUSION   9u
#define ROADS_D3DUSAGE_RENDERTARGET 1u
#define ROADS_D3DFMT_A8R8G8B8     21u
#define ROADS_D3DFMT_DXT1         D3D_FOURCC('D','X','T','1')
#define ROADS_D3DFMT_FLOAT16      113u
#define ROADS_D3DPOOL_DEFAULT      0u
#define ROADS_D3DPOOL_MANAGED      1u

/* Minimal valid shader tokens (public vs_3_0 / ps_2_0 opcode encoding). */
#define ROADS_REG(t,n) ((((uint32_t)(t)&7u)<<28u)|((((uint32_t)(t)>>3u)&3u)<<11u)|(uint32_t)(n))
#define ROADS_DST(t,n) (0x80000000u|ROADS_REG(t,n)|(0xFu<<16u))
#define ROADS_SRC(t,n) (ROADS_REG(t,n)|(0xE4u<<16u))
#define ROADS_END      0x0000FFFFu
static const uint32_t roads_ps20[] = {
    0xFFFF0200u,
    0x05000051u, 0xA00F0000u, 0x00000000u, 0x3F800000u, 0x00000000u, 0x3F800000u,
    0x02000001u, ROADS_DST(8,0), ROADS_SRC(2,0), ROADS_END
};
static const uint32_t roads_vs30[] = {
    0xFFFE0300u,
    0x0200001Fu, 0x80000000u, 0x900F0000u,
    0x02000001u, ROADS_DST(8,0), ROADS_SRC(0,0), ROADS_END
};

typedef void *(*roads_copy_fn)(const void *src, size_t n);

/* Bit pattern of a float without pulling in math.h in the shared header. */
static uint32_t fbits8(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }

/* Honest resolver: a missing export is an HRESULT, never a null dereference. */
static uint32_t roads_call(const char *name, int argc, const uint32_t *args) {
    uint32_t h = hle_resolve(name);
    if (!h) return 0xFFFFFFFFu;
    return hle_call_guest(h, argc, args);
}
static uint32_t *roads_out(void) {
    uint32_t *p = (uint32_t *)hle_alloc(4);
    if (p) *p = 0;
    return p;
}
static uint32_t roads_rs(uint32_t dev, uint32_t state, uint32_t value) {
    return roads_call("IDirect3DDevice9::SetRenderState", 3, (uint32_t[]){ dev, state, value });
}
static uint32_t roads_sts(uint32_t dev, uint32_t stage, uint32_t type, uint32_t value) {
    return roads_call("IDirect3DDevice9::SetTextureStageState", 4, (uint32_t[]){ dev, stage, type, value });
}
static uint32_t roads_ss(uint32_t dev, uint32_t stage, uint32_t type, uint32_t value) {
    return roads_call("IDirect3DDevice9::SetSamplerState", 4, (uint32_t[]){ dev, stage, type, value });
}
static uint32_t roads_draw_empty(uint32_t dev) {
    /* DrawPrimitiveUP checks blocked states before it checks prim_count, so a
     * zero-primitive draw is a real probe of "can this state be rendered?". */
    return roads_call("IDirect3DDevice9::DrawPrimitiveUP", 5,
                      (uint32_t[]){ dev, 5, 0, 0, 28 });
}
static void roads_lights(uint32_t dev, roads_copy_fn copy, uint32_t type, uint32_t idx,
                         float r, float g, float b) {
    D3DLIGHT9 l;
    memset(&l, 0, sizeof l);
    l.Type = (D3DLIGHTTYPE)type;
    l.Diffuse = (D3DCOLORVALUE){ r, g, b, 1 };
    if (type == D3DLIGHT_DIRECTIONAL) l.Direction = (D3DVECTOR){ 0.4f, -0.8f, 0.45f };
    else l.Position = (D3DVECTOR){ 0, 3, -2 };
    if (type == D3DLIGHT_SPOT) {
        l.Direction = (D3DVECTOR){ 0, -1, 1 };
        l.Range = 60.0f; l.Theta = 0.6f; l.Phi = 0.9f; l.Falloff = 1.0f;
    } else l.Range = 40.0f;
    l.Attenuation0 = 1.0f;
    roads_call("IDirect3DDevice9::SetLight", 3, (uint32_t[]){ dev, idx, hle_va(copy(&l, sizeof l)) });
    roads_call("IDirect3DDevice9::LightEnable", 3, (uint32_t[]){ dev, idx, 1 });
}

/* The defining API sequence of one effect.  No generic state and no hardcoded
 * 0/1 is used as a success code: the return value of the defining D3D9 call is
 * the HRESULT, and a missing export is 0xFFFFFFFFu. */
static uint32_t roads_probe_effect(int idx, uint32_t dev, roads_copy_fn copy) {
    uint32_t hr = 0, *p;
    float f;
    switch (idx) {
    case FX_DIRLIGHT: {
        D3DMATERIAL9 m; memset(&m, 0, sizeof m);
        m.Diffuse = m.Ambient = (D3DCOLORVALUE){ 1, 1, 1, 1 };
        roads_lights(dev, copy, D3DLIGHT_DIRECTIONAL, 0, 0.75f, 0.75f, 0.75f);
        hr = roads_call("IDirect3DDevice9::SetMaterial", 2, (uint32_t[]){ dev, hle_va(copy(&m, sizeof m)) });
        break; }
    case FX_POINTLIGHT:
        roads_lights(dev, copy, D3DLIGHT_POINT, 1, 1.0f, 0.6f, 0.3f);
        hr = roads_call("IDirect3DDevice9::GetLight", 3, (uint32_t[]){ dev, 1, hle_va(copy(&hr, 4)) });
        break;
    case FX_SPOTLIGHT:
        roads_lights(dev, copy, D3DLIGHT_SPOT, 2, 0.8f, 0.8f, 1.0f);
        hr = roads_call("IDirect3DDevice9::GetLight", 3, (uint32_t[]){ dev, 2, hle_va(copy(&hr, 4)) });
        break;
    case FX_MULTILIGHT:
        roads_lights(dev, copy, D3DLIGHT_DIRECTIONAL, 0, 0.6f, 0.6f, 0.6f);
        roads_lights(dev, copy, D3DLIGHT_POINT, 1, 0.4f, 0.4f, 0.8f);
        roads_lights(dev, copy, D3DLIGHT_SPOT, 2, 0.4f, 0.8f, 0.4f);
        hr = roads_call("IDirect3DDevice9::LightEnable", 3, (uint32_t[]){ dev, 2, 1 });
        break;
    case FX_PERPIXEL:
        p = roads_out();
        hr = roads_call("IDirect3DDevice9::CreatePixelShader", 3,
                        (uint32_t[]){ dev, hle_va(copy(roads_ps20, sizeof roads_ps20)), hle_va(p) });
        if (hr == 0 && !*p) hr = D3DERR_INVALIDCALL;
        break;
    case FX_VFOG:
        f = 8.0f; hr  = roads_rs(dev, ROADS_RS_FOGCOLOR, 0xFF0A0C24u);
        hr |= roads_rs(dev, ROADS_RS_FOGTABLEMODE, ROADS_D3DFOG_LINEAR);
        hr |= roads_rs(dev, ROADS_RS_FOGSTART, fbits8(f));
        f = 55.0f; hr |= roads_rs(dev, ROADS_RS_FOGEND, fbits8(f));
        hr |= roads_rs(dev, ROADS_RS_FOGENABLE, 1);
        break;
    case FX_PFOG:
        hr  = roads_rs(dev, ROADS_RS_FOGTABLEMODE, ROADS_D3DFOG_EXP);
        f = 0.5f; hr |= roads_rs(dev, ROADS_RS_FOGDENSITY, fbits8(f));
        hr |= roads_rs(dev, ROADS_RS_FOGENABLE, 1);
        break;
    case FX_RFOG:
        hr  = roads_rs(dev, ROADS_RS_RANGEFOGENABLE, 1);
        hr |= roads_rs(dev, ROADS_RS_FOGENABLE, 1);
        break;
    case FX_MULTITEX:
        hr  = roads_sts(dev, 0, ROADS_TSS_COLOROP, 1);  /* SELECTARG1 */
        hr |= roads_sts(dev, 1, ROADS_TSS_COLOROP, 2);  /* MODULATE */
        hr |= roads_sts(dev, 1, ROADS_TSS_COLORARG1, 0); /* TEXTURE */
        hr |= roads_sts(dev, 1, ROADS_TSS_COLORARG2, 0);
        break;
    case FX_LIGHTMAP:
        hr  = roads_sts(dev, 1, ROADS_TSS_COLOROP, 2);
        hr |= roads_sts(dev, 1, ROADS_TSS_COLORARG1, 2); /* CURRENT */
        hr |= roads_sts(dev, 1, ROADS_TSS_COLORARG2, 0); /* TEXTURE */
        break;
    case FX_MIPANISO:
        hr  = roads_ss(dev, 0, ROADS_SAMP_MIPFILTER, 3);      /* LINEAR */
        hr |= roads_ss(dev, 0, ROADS_SAMP_MAXANISOTROPY, 4);
        hr |= roads_ss(dev, 0, ROADS_SAMP_MAGFILTER, 3);
        hr |= roads_ss(dev, 0, ROADS_SAMP_MINFILTER, 3);
        break;
    case FX_TEXTRANS:
        hr  = roads_sts(dev, 0, ROADS_TSS_TEXTURETRANSFORMFLAGS, ROADS_TTFF_COUNT2);
        break;
    case FX_CUBEENV:
        p = roads_out();
        hr = roads_call("IDirect3DDevice9::CreateCubeTexture", 8,
                        (uint32_t[]){ dev, 16, 1, 0, ROADS_D3DFMT_A8R8G8B8,
                                      ROADS_D3DPOOL_MANAGED, hle_va(p), 0 });
        if (hr == 0 && !*p) hr = D3DERR_INVALIDCALL;
        break;
    case FX_VOLUME:
        p = roads_out();
        hr = roads_call("IDirect3DDevice9::CreateVolumeTexture", 10,
                        (uint32_t[]){ dev, 8, 8, 8, 1, 0, ROADS_D3DFMT_A8R8G8B8,
                                      ROADS_D3DPOOL_MANAGED, hle_va(p), 0 });
        if (hr == 0 && !*p) hr = D3DERR_INVALIDCALL;
        break;
    case FX_PROJ:
        hr = roads_sts(dev, 0, ROADS_TSS_TEXTURETRANSFORMFLAGS,
                       ROADS_TTFF_COUNT2 | ROADS_TTFF_PROJECTED);
        break;
    case FX_SRGBDXT:
        p = roads_out();
        hr = roads_call("IDirect3DDevice9::CreateTexture", 9,
                        (uint32_t[]){ dev, 4, 4, 1, 0, ROADS_D3DFMT_DXT1,
                                      ROADS_D3DPOOL_MANAGED, hle_va(p), 0 });
        if (hr == 0 && !*p) hr = D3DERR_INVALIDCALL;
        break;
    case FX_RELIEF:
        f = 0.01f;
        hr  = roads_sts(dev, 0, ROADS_TSS_BUMPENVMAT00, fbits8(f));
        f = 0.0f;
        hr |= roads_sts(dev, 0, ROADS_TSS_BUMPENVMAT01, fbits8(f));
        hr |= roads_sts(dev, 0, ROADS_TSS_BUMPENVMAT10, fbits8(f));
        f = 0.01f;
        hr |= roads_sts(dev, 0, ROADS_TSS_BUMPENVMAT11, fbits8(f));
        break;
    case FX_BLEND:
        /* The API accepts the states; separate alpha factors that differ from
         * the colour factors cannot be rendered.  DrawPrimitiveUP reports the
         * honest NOTAVAILABLE for that request. */
        hr  = roads_rs(dev, ROADS_RS_ALPHABLENDENABLE, 1);
        hr |= roads_rs(dev, ROADS_RS_SRCBLEND, ROADS_D3DBLEND_SRCALPHA);
        hr |= roads_rs(dev, ROADS_RS_DESTBLEND, ROADS_D3DBLEND_INVSRCALPHA);
        hr |= roads_rs(dev, ROADS_RS_BLENDOP, ROADS_D3DBLENDOP_SUBTRACT);
        hr |= roads_draw_empty(dev);
        roads_rs(dev, ROADS_RS_BLENDOP, ROADS_D3DBLENDOP_ADD);
        hr |= roads_rs(dev, ROADS_RS_ALPHABLENDENABLE, 0);
        break;
    case FX_ALPHATEST:
        hr  = roads_rs(dev, ROADS_RS_ALPHAREF, 0x80);
        hr |= roads_rs(dev, ROADS_RS_ALPHAFUNC, ROADS_D3DCMP_GREATER);
        hr |= roads_rs(dev, ROADS_RS_ALPHATESTENABLE, 1);
        break;
    case FX_COLORMASK:
        hr  = roads_rs(dev, ROADS_RS_COLORWRITEENABLE, 0x0F);
        hr |= roads_rs(dev, ROADS_RS_DITHERENABLE, 1);
        break;
    case FX_FILLMODE:
        hr  = roads_rs(dev, ROADS_RS_FILLMODE, 2);   /* SOLID */
        hr |= roads_rs(dev, ROADS_RS_SHADEMODE, 1);  /* GOURAUD */
        break;
    case FX_STENCIL:
        /* ValidateDevice is the public way to ask whether the current
         * blend/stencil state can be done in hardware. */
        p = roads_out(); *p = 0;
        hr  = roads_rs(dev, ROADS_RS_STENCILENABLE, 1);
        hr |= roads_call("IDirect3DDevice9::ValidateDevice", 2, (uint32_t[]){ dev, hle_va(p) });
        roads_rs(dev, ROADS_RS_STENCILENABLE, 0);
        break;
    case FX_ZBIAS:
        /* DrawPrimitiveUP checks the same valid-state gate as DrawPrimitive;
         * a depth-bias request therefore fails here before zero primitives. */
        hr  = roads_rs(dev, ROADS_RS_DEPTHBIAS, 4);
        hr |= roads_draw_empty(dev);
        roads_rs(dev, ROADS_RS_DEPTHBIAS, 0);
        break;
    case FX_POINTSPRITE:
        hr  = roads_rs(dev, ROADS_RS_POINTSPRITEENABLE, 1);
        hr |= roads_rs(dev, ROADS_RS_POINTSCALEENABLE, 0);
        break;
    case FX_INSTANCING:
        /* D3DSTREAMSOURCE_INSTANCEDATA | divisor 1, stream 1. */
        hr = roads_call("IDirect3DDevice9::SetStreamSourceFreq", 3,
                        (uint32_t[]){ dev, 1, 0x80000001u });
        break;
    case FX_VTEXMORPH:
        p = roads_out();
        hr = roads_call("IDirect3DDevice9::CreateVertexShader", 3,
                        (uint32_t[]){ dev, hle_va(copy(roads_vs30, sizeof roads_vs30)), hle_va(p) });
        if (hr == 0 && !*p) hr = D3DERR_INVALIDCALL;
        hr |= roads_call("IDirect3DDevice9::SetTexture", 3, (uint32_t[]){ dev, 0, 0 });
        break;
    case FX_BLOOM:
        p = roads_out();
        hr = roads_call("IDirect3DDevice9::CreateTexture", 9,
                        (uint32_t[]){ dev, 64, 64, 1, ROADS_D3DUSAGE_RENDERTARGET,
                                      ROADS_D3DFMT_A8R8G8B8, ROADS_D3DPOOL_DEFAULT,
                                      hle_va(p), 0 });
        if (hr == 0 && !*p) hr = D3DERR_INVALIDCALL;
        break;
    case FX_GRADE:
        p = roads_out();
        hr = roads_call("IDirect3DDevice9::CreateTexture", 9,
                        (uint32_t[]){ dev, 1, 256, 1, 0, ROADS_D3DFMT_A8R8G8B8,
                                      ROADS_D3DPOOL_MANAGED, hle_va(p), 0 });
        if (hr == 0 && !*p) hr = D3DERR_INVALIDCALL;
        hr |= roads_call("IDirect3DDevice9::SetPixelShader", 2, (uint32_t[]){ dev, 0 });
        break;
    case FX_HDRBLUR:
        p = roads_out();
        hr = roads_call("IDirect3DDevice9::CreateTexture", 9,
                        (uint32_t[]){ dev, 64, 64, 1, ROADS_D3DUSAGE_RENDERTARGET,
                                      ROADS_D3DFMT_FLOAT16, ROADS_D3DPOOL_DEFAULT,
                                      hle_va(p), 0 });
        if (hr == 0 && !*p) hr = D3DERR_INVALIDCALL;
        break;
    case FX_MOTIONHEAT:
        p = roads_out();
        hr = roads_call("IDirect3DDevice9::GetRenderTarget", 3, (uint32_t[]){ dev, 0, hle_va(p) });
        if (hr == 0 && !*p) hr = D3DERR_INVALIDCALL;
        hr |= roads_call("IDirect3DDevice9::CreatePixelShader", 3,
                         (uint32_t[]){ dev, hle_va(copy(roads_ps20, sizeof roads_ps20)), hle_va(p) });
        break;
    case FX_MSAAQUERY:
        p = roads_out();
        hr = roads_call("IDirect3DDevice9::CreateQuery", 3,
                        (uint32_t[]){ dev, ROADS_D3DQUERY_OCCLUSION, hle_va(p) });
        if (hr == 0 && !*p) hr = D3DERR_INVALIDCALL;
        break;
    case FX_DXFXSPRITE:
        p = roads_out();
        hr = roads_call("D3DXCreateSprite", 2, (uint32_t[]){ dev, hle_va(p) });
        if (hr == 0 && !*p) hr = D3DERR_INVALIDCALL;
        break;
    case FX_SHADERVER:
        p = roads_out();
        hr = roads_call("IDirect3DDevice9::CreateVertexShader", 3,
                        (uint32_t[]){ dev, hle_va(copy(roads_vs30, sizeof roads_vs30)), hle_va(p) });
        if (hr == 0 && !*p) hr = D3DERR_INVALIDCALL;
        p = roads_out();
        hr |= roads_call("IDirect3DDevice9::CreatePixelShader", 3,
                         (uint32_t[]){ dev, hle_va(copy(roads_ps20, sizeof roads_ps20)), hle_va(p) });
        if (hr == 0 && !*p) hr = D3DERR_INVALIDCALL;
        break;
    default:
        hr = D3DERR_NOTAVAILABLE;   /* an unregistered effect is never OK */
        break;
    }
    return hr;
}

/* Classification is the ONLY place that maps HRESULT to status. */
static void roads_classify(int idx, uint32_t hr) {
    roads_fx[idx].hresult = hr;
    roads_fx[idx].status = hr == 0 ? FX_STATUS_OK : FX_STATUS_HLE_MISSING;
}
static int roads_status_matches(int status, uint32_t hr) {
    if (status == FX_STATUS_OK) return hr == 0;
    if (status == FX_STATUS_HLE_MISSING) return hr != 0;
    return 0;   /* NOT_BUILT is not a valid result of a probe */
}

#endif /* ROADS_IN_THE_SKY_EFFECTS_H */
