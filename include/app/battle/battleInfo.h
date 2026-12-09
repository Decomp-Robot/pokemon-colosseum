#ifndef APP_BATTLE_BATTLEINFO_H
#define APP_BATTLE_BATTLEINFO_H

#include "pokemon/types.h"

typedef enum BattleInfoTrainerSlot {
    BATTLE_INFO_TRAINER_1,
    BATTLE_INFO_TRAINER_2,
    BATTLE_INFO_TRAINER_3,
    BATTLE_INFO_TRAINER_4,
    BATTLE_INFO_TRAINER_COUNT,
} BattleInfoTrainerSlot;

typedef enum BattleController {
    BATTLE_CONTROLLER_NONE,
    BATTLE_CONTROLLER_PAD_1,
    BATTLE_CONTROLLER_PAD_2,
    BATTLE_CONTROLLER_PAD_3,
    BATTLE_CONTROLLER_PAD_4,
    BATTLE_CONTROLLER_COUNT,
} BattleController;

typedef struct BattleInfoTrainer {
    u16 deckId;
    BattleController controller;
} BattleInfoTrainer;

typedef struct BattleInfo {
    u8 type;
    u8 style;
    u16 unk_02;
    u16 field;
    u8 unk_06[6];
    u32 bgmId;
    u8 unk_10[8];
    BattleInfoTrainer trainers[BATTLE_INFO_TRAINER_COUNT];
} BattleInfo;

#ifdef __cplusplus
extern "C" {
#endif

extern u32 *battleStyleCount;
extern u32 *battleTypeCount;
extern u32 *battleInfoCount;

BattleInfo *battleInfoGet(u16 battleId);
int battleInfoGetField(const BattleInfo *battleInfo);
u8 battleInfoGetStyle(const BattleInfo *battleInfo);
u8 battleInfoGetType(const BattleInfo *battleInfo);
void battleInfoSetField(BattleInfo *battleInfo, u16 field);
void battleInfoSetStyle(BattleInfo *battleInfo, u8 style);
void battleInfoSetType(BattleInfo *battleInfo, u8 type);
void battleInfoSetTrainerController(BattleInfo *battleInfo, u8 slot, BattleController controller);
void battleInfoSetTrainerDeckId(BattleInfo *battleInfo, u8 slot, u16 deckId);
BattleController battleInfoGetTrainerController(const BattleInfo *battleInfo, u8 slot);
int battleInfoGetTrainerDeckId(const BattleInfo *battleInfo, u8 slot);

#ifdef __cplusplus
}
#endif

#endif
