#ifndef __D_SOUND_H
#define __D_SOUND_H

void sound_fiq_enable(u16 *eHRPWM, u32 req, u32 ticks);
int sound_fiq_disable(void);
u32 sound_fiq_write(s32 vol, s16 *buffer, u32 cnt);
void fiq_acquire(void);
void fiq_release(void);
#endif
