/*
 * dsound3d.c - DirectSound 3D math, as pure functions.
 *
 * The documentation (DirectSound 3D Audio) describes three distance
 * modes for a listener:
 *
 *   RELATIVE - a source inside its minimum distance is not attenuated,
 *     a source beyond its maximum distance is attenuated by a fixed
 *     amount, and between the two the attenuation grows smoothly. The
 *     listener's roll-off factor scales the rate.
 *   ABSOLUTE - the attenuation grows with the absolute distance, at
 *     -20 dB per decade (amplitude proportional to 1/d), 0 dB at 1 unit.
 *   INVOLUTE - like ABSOLUTE, but the decade reference is the source's
 *     minimum distance: 0 dB there.
 *
 * Panning is geometric: DirectSound's coordinate system is left-handed
 * (x = right, y = up, z = front), so the listener's right axis is
 * top x front, and a source's side is the cosine of its angle from
 * that axis. A source dead centre is full on both channels; one at the
 * side keeps a whisper (0.3) on the far channel.
 */
#include <math.h>
#include "dsound3d.h"

float ds3d_distance(const float lpos[3], const float bpos[3], int headrelative) {
    float d[3];
    for (int k = 0; k < 3; k++)
        d[k] = headrelative ? bpos[k] : bpos[k] - lpos[k];
    return sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
}

float ds3d_attenuation_db(float d, float mind, float maxd, float rolloff, int distance_mode) {
    if (mind <= 0) mind = 1;
    if (maxd <= mind) maxd = mind * 10;
    if (rolloff < 0) rolloff = 0;
    float gain;
    switch (distance_mode) {
    case DS3DDIST_ABSOLUTE:
        gain = d > 1 ? 1 / d : 1;
        break;
    case DS3DDIST_INVOLUTE:
        gain = d > mind ? mind / d : 1;
        break;
    case DS3DDIST_RELATIVE:
    default:
        /* inverse roll-off from the minimum distance, scaled by the
         * roll-off factor, held at the maximum distance's amount */
        {
            float dd = d < mind ? mind : d > maxd ? maxd : d;
            gain = mind / (mind + rolloff * (dd - mind));
        }
        break;
    }
    float db = 20 * log10f(gain);
    return db < 0 ? db : 0;
}

float ds3d_pan(const float lpos[3], const float lfront[3], const float ltop[3],
              const float bpos[3], int headrelative) {
    float rel[3], d, right[3], rn, side;
    for (int k = 0; k < 3; k++)
        rel[k] = headrelative ? bpos[k] : bpos[k] - lpos[k];
    d = sqrtf(rel[0] * rel[0] + rel[1] * rel[1] + rel[2] * rel[2]);
    if (d < 1e-6f) return 0;
    right[0] = ltop[1] * lfront[2] - ltop[2] * lfront[1];
    right[1] = ltop[2] * lfront[0] - ltop[0] * lfront[2];
    right[2] = ltop[0] * lfront[1] - ltop[1] * lfront[0];
    rn = sqrtf(right[0] * right[0] + right[1] * right[1] + right[2] * right[2]);
    if (rn < 1e-6f) return 0;
    side = (rel[0] * right[0] + rel[1] * right[1] + rel[2] * right[2]) / (d * rn);
    return side;
}

void ds3d_stereo(float pan, float *l, float *r) {
    *l = pan > 0 ? 1.0f - 0.7f * pan : 1.0f;
    *r = pan < 0 ? 1.0f + 0.7f * pan : 1.0f;
}

void ds3d_compute(const float lpos[3], const float lfront[3], const float ltop[3],
                 float rolloff, int distance_mode,
                 const float bpos[3], float mind, float maxd, int mode3d,
                 float *gain_db, float *pan) {
    if (mode3d == DS3DMODE_DISABLE) {
        *gain_db = 0;
        *pan = 0;
        return;
    }
    int hr = mode3d == DS3DMODE_HEADRELATIVE;
    *gain_db = ds3d_attenuation_db(ds3d_distance(lpos, bpos, hr), mind, maxd, rolloff, distance_mode);
    *pan = ds3d_pan(lpos, lfront, ltop, bpos, hr);
}
