#ifndef WIN32HLE_DSOUND3D_H
#define WIN32HLE_DSOUND3D_H
/* DirectSound 3D math (dsound3d.c): the pure functions that turn a
 * listener's and a sound source's parameters into an attenuation (dB)
 * and a stereo pan, as the DirectSound 3D documentation describes.
 * dsound.c's mixer uses them; dsound3d_selftest checks them against
 * worked numbers. */

/* DS3D_DISTANCEMODE_* (a listener property) */
enum {
    DS3DDIST_RELATIVE = 0x00000001,  /* none inside min, fixed past max */
    DS3DDIST_ABSOLUTE = 0x00000002,  /* -20 dB per decade from 1 unit */
    DS3DDIST_INVOLUTE = 0x00000004,  /* -20 dB per decade from the min */
};
/* DS3DMODE_* (a buffer property) */
enum {
    DS3DMODE_NORMAL = 0,             /* relative to the listener's position */
    DS3DMODE_HEADRELATIVE = 1,       /* relative to the listener's head */
    DS3DMODE_DISABLE = 2,            /* no 3D at all: full volume, no pan */
};

/* How far the source is from the listener (in listener units). In
 * head-relative mode the listener is at the origin by definition. */
float ds3d_distance(const float lpos[3], const float bpos[3], int headrelative);
/* The attenuation in dB (<= 0) for a sound at distance d. */
float ds3d_attenuation_db(float d, float mind, float maxd, float rolloff, int distance_mode);
/* The side the sound is on, from the listener's view: -1 dead left,
 * +1 dead right, 0 in front (or behind). DirectSound is left-handed:
 * x = right, y = up, z = front. */
float ds3d_pan(const float lpos[3], const float lfront[3], const float ltop[3],
              const float bpos[3], int headrelative);
/* The stereo gains (0..1) for a panned mono source. */
void ds3d_stereo(float pan, float *l, float *r);
/* The whole 3D mix of one buffer in one call. */
void ds3d_compute(const float lpos[3], const float lfront[3], const float ltop[3],
                 float rolloff, int distance_mode,
                 const float bpos[3], float mind, float maxd, int mode3d,
                 float *gain_db, float *pan);
#endif
