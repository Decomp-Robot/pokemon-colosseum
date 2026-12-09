#ifndef APP_MENU_DBGMENU_H
#define APP_MENU_DBGMENU_H

#include "app/pokemon/battleDisk.h"
#include "pokemon/types.h"

enum DbgMenuCallbackResult {
    DBG_MENU_CALLBACK_DISABLED = -1,
    DBG_MENU_CALLBACK_COMPLETE = 1
};

typedef enum CameraEditorMenuChoice {
    CAMERA_EDITOR_MENU_FOLLOW,
    CAMERA_EDITOR_MENU_ROTATE,
    CAMERA_EDITOR_MENU_MOVE,
} CameraEditorMenuChoice;

struct MenuWindow;
struct Pokemon;

#ifdef __cplusplus
extern "C" {
#endif

void dbgMenuClose(void);
int dbgMenuEditPokemon(struct Pokemon *pokemon, u8 updateTrainerData, u8 *appearanceChanged,
                       u8 *attributesChanged, u8 *abilityChanged, u8 *heldItemChanged);
u8 dbgTriggerIsEnabled(void);

char *dbgMenuFightGetPokemonName(u32 index);
char *dbgMenuFightGetMoveName(u32 index);
char *dbgMenuFightGetControllerName(u32 selection);
char *dbgMenuFightGetTrainerDeckName(u32 index);
char *dbgMenuFightGetBattleStyleName(u32 index);
char *dbgMenuFightGetBattleTypeName(u32 index);
char *dbgMenuFightGetBattleFieldName(u32 index);
char *_dbgMenuFightGetFightTrainerAiAddsubValueDataIdSub(u32 index);

int dbgMenuFightEditSelectedPokemon(u16 index);
int dbgMenuFightEditTrainerAiData(u16 aiId);
int dbgMenuFightEditAiCombo(void);
int dbgMenuFightEditAiItem(void);
int dbgMenuFightEditAiMoveChoice(void);
int dbgMenuFightEditAiTargetChoice(void);
int dbgMenuFightEditAiSwitchIn(void);
int dbgMenuFightEditAiSwitchOut(void);
void dbgMenuFightEditDiskValue(u16 index, BattleDiskValue valueId, int value, int max, int min);
int dbgMenuFightEditMove(u16 moveId);

int dbgMenuCameraReset(void);
int dbgMenuCameraToggleInfo(void);
int dbgMenuCameraSetMode(struct MenuWindow *window, CameraEditorMenuChoice choice);

int dbgMenuFightTestTrainerSecondLossMessage(void);
int dbgMenuFightTestTrainerLossMessage(void);
int dbgMenuFightTestTrainerWinMessage(void);
int dbgMenuFightTestTrainerIntroMessage(void);
int dbgMenuFightSelectDialogueTrainer(void);
int dbgMenuFightEditBattleSetup(u16 index);
void dbmMenuFightButtonNormal(struct MenuWindow *window);
int dbgMenuFightForceTimeOut(void);
int dbgMenuFightForceLoss(void);
int dbgMenuFightForceWin(void);
int dbgMenuFightEditPartyPokemon5(void);
int dbgMenuFightEditPartyPokemon4(void);
int dbgMenuFightEditPartyPokemon3(void);
int dbgMenuFightEditPartyPokemon2(void);
int dbgMenuFightEditPartyPokemon1(void);
int dbgMenuFightEditPartyPokemon0(void);
int _dbgMenuFightFightPokemonSelectSub(BattleDiskPokemon *pokemon);
int dbgMenuFightFightPokemonSelectCallback(void);
int dbgMenuFightFightTrainerAiAddsubEditValue(void);
int dbgMenuFightSelectTrainer1(void);
int dbgMenuFightSelectTrainer0(void);
int dbgMenuFightSelectEnemySide(void);
int dbgMenuFightSelectPlayerSide(void);
int dbgMenuFightWeatherMenuEnabled(void);
int dbgMenuFightMoveEdit(void);

#ifdef __cplusplus
}
#endif

#endif
