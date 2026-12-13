#pragma once

int sound_init(void);   // 1 = ready, 0 = no DSP (firmware dump missing)
int sound_ready(void);
void sound_exit(void);
void sound_boot_chime(void);
void sound_click(void);
void sound_swipe(void);
void sound_warn(void);
