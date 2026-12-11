#include "app/wazaSequence/modelSequence.h"

static const int MODEL_SEQUENCE_FADE_TIME = 50;
static const u8 MODEL_SEQUENCE_RESUME_VOLUME = 0xff;

void ModelSequence::Unload(u8 *savedSound)
{
    const ModelSequenceSoundState *saved = reinterpret_cast<const ModelSequenceSoundState *>(savedSound);

    const SoundId bgmId = saved->bgmId;
    if (bgmId != static_cast<u32>(SOUND_NONE)) {
        soundPlayBGM(bgmId, MODEL_SEQUENCE_FADE_TIME, MODEL_SEQUENCE_RESUME_VOLUME);
    }

    const SoundId seId = saved->seId;
    if (seId != static_cast<u32>(SOUND_NONE)) {
        soundPlaySE(seId, MODEL_SEQUENCE_FADE_TIME, MODEL_SEQUENCE_RESUME_VOLUME);
    }
}
