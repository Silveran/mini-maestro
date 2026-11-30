/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
/* Two otherwise unlisted sectors between factory USRFLASH and USR. */
#define FAV_A 0xEE000u
#define FAV_B 0xEF000u
#define FL_RANGE_OK(off,n) (FL_IN(off,n,FL_OTA_LO,FL_OTA_HI) || FL_IN(off,n,FAV_A,FAV_B+4096u))
#include "fm1_flash_map.h"
_Static_assert(FL_WIN_SAFE(FAV_A,FAV_B+4096u) && FAV_A>=FL_SMP_HI && FAV_B+4096u<=FL_USRRES_LO,"favorite sector bounds");
