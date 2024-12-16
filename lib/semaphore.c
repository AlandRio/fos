// User-level Semaphore

#include "inc/lib.h"

struct semaphore create_semaphore(char *semaphoreName, uint32 value)
{
    //TODO: [PROJECT'24.MS3 - #02] [2] USER-LEVEL SEMAPHORE - create_semaphore
    //COMMENT THE FOLLOWING LINE BEFORE START CODING
    //panic("create_semaphore is not implemented yet");
    //Your Code is Here...

    struct __semdata* data = smalloc(semaphoreName, sizeof(struct __semdata*), 1);
    data->count = value;
    strcpy(data->name, semaphoreName);
    data->lock = 0;
    sys_init_queue(&(data->queue));
    struct semaphore sema;
    sema.semdata = data;
    return sema;
}
struct semaphore get_semaphore(int32 ownerEnvID, char* semaphoreName)
{
    //TODO: [PROJECT'24.MS3 - #03] [2] USER-LEVEL SEMAPHORE - get_semaphore
    //COMMENT THE FOLLOWING LINE BEFORE START CODING
    //panic("get_semaphore is not implemented yet");
    //Your Code is Here...
    struct __semdata* data = sget(ownerEnvID, semaphoreName);
    struct semaphore sema;
    sema.semdata = data;
    return sema;
}

void wait_semaphore(struct semaphore sem)
{
    //TODO: [PROJECT'24.MS3 - #04] [2] USER-LEVEL SEMAPHORE - wait_semaphore
    //COMMENT THE FOLLOWING LINE BEFORE START CODING
    //panic("wait_semaphore is not implemented yet");
    //Your Code is Here...
    while(xchg(&sem.semdata->lock, 1) != 0);
    sys_wait_semaphore(&sem);
}

void signal_semaphore(struct semaphore sem)
{
    //TODO: [PROJECT'24.MS3 - #05] [2] USER-LEVEL SEMAPHORE - signal_semaphore
    //COMMENT THE FOLLOWING LINE BEFORE START CODING
    //panic("signal_semaphore is not implemented yet");
    //Your Code is Here...
    while(xchg(&sem.semdata->lock, 1) != 0);
    sys_signal_semaphore(&sem);
}

int semaphore_count(struct semaphore sem)
{
    return sem.semdata->count;
}
