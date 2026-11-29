#ifndef _STDDEF_H_
#define _STDDEF_H_

#define offsetof(type, member)	((size_t) &(((type *) 0)->member))

typedef unsigned int size_t;

#ifndef __cplusplus
typedef unsigned short wchar_t;
#endif

#ifndef NULL
#define NULL 0L
#endif

#endif
