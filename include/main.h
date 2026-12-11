#ifndef MAIN_H
#define MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum LanguageKind {
    LANGUAGE_KIND_JAPANESE,
    LANGUAGE_KIND_ENGLISH,
    LANGUAGE_KIND_UNK2
} LanguageKind;

typedef enum TargetKind {
    TARGET_KIND_UNK1 = 1,
    TARGET_KIND_UNK2,
    TARGET_KIND_UNK3,
    TARGET_KIND_UNK4,
    TARGET_KIND_UNK5,
    TARGET_KIND_RETAIL
} TargetKind;

LanguageKind getLanguageKind(void);
TargetKind getTargetKind(void);

#ifdef __cplusplus
}
#endif

#endif
