#ifndef FT_AUDIO3D_H
#define FT_AUDIO3D_H

enum {
    FT_SFX_PLACE  = 1,
    FT_SFX_REMOVE = 2,
    FT_SFX_CLICK  = 3
};

void ft_audio_init(int enable_audio);
void ft_audio_shutdown(void);
void ft_audio_sfx(int kind);
void ft_audio_set_muted(int muted);

#endif
