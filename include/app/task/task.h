#ifndef APP_TASK_TASK_H
#define APP_TASK_TASK_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Task Task;

Task *getCurrentTask(void);
void waitFrame(void);

#ifdef __cplusplus
}
#endif

#endif
