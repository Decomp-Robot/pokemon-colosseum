#ifndef APP_WAZASEQUENCE_MODELSEQUENCE_H
#define APP_WAZASEQUENCE_MODELSEQUENCE_H

#include "app/sound/sound.h"

struct ModelSequenceSoundState {
    SoundId bgmId;
    SoundId seId;
    u32 bgmVolume;
    u32 seVolume;
};

class ModelSequence {
public:
    static void Unload(u8 *savedSound);
};

#endif
