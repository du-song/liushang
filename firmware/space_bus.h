// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
// The FM-1 and every WASM host include the same SiZhu mixer.
static void ls_fx_apply(const LS_Bus *s){
    for(int t=0;t<4;t++){
        trk[t].p[P_REV]=s->rev[t];
        trk[t].p[P_DLY]=s->dly[t];
    }
    rev_sweep(s->size,&song.g[G_RTYPE],&song.g[G_RSIZE],&song.g[G_RDAMP]);
    song.g[G_BPM]=s->bpm;
    song.g[G_DTIME]=s->div;
    song.g[G_DMIX]=s->mix;
    song.g[G_DFDBK]=s->feedback;
    perf_shim=s->shim;
}
