#ifndef _MSL_ANSI_FP_H_
#define _MSL_ANSI_FP_H_

#define SIGDIGLEN 36

typedef struct decimal {
    char sign;
    char unused;
    short exp;
    struct {
        unsigned char length;
        unsigned char text[SIGDIGLEN];
        unsigned char unused;
    } sig;
} decimal;

typedef struct decform {
    char style;
    char unused;
    short digits;
} decform;

#ifdef __cplusplus
extern "C" {
#endif

void __num2dec(const decform *form, double x, decimal *d);

#ifdef __cplusplus
}
#endif

#endif
