// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Song Du
#pragma once
// The main loop validates a take. Only the audio callback changes voices.
static LS_Take ls_incoming;
static volatile uint8_t ls_received,ls_temporary;
static void ls_play_received(void){
    ls_wake();
    ls_change(ls_incoming);
    ls.random=ls_incoming.seed;
    ls.v.page=L_NORMAL;
    ls.v.pick=ls.v.confirm=ls.v.toast=ls.hasPrev=0;
    ls.v.play=1;
    ls_temporary=1;
    ls_received=0;
}
