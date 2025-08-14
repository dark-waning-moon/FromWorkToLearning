#include <stdio.h>
#include <pthread.h>

//任务队列节点
typedef struct message_t
{
    int content;
    struct message_t *next;
}message_t;

typedef struct 
{
    pthread_t *thread_id;
    message_t *queue_head;
    message_t *queue_tail;

    int max_thread_num;
    int idle_thread_num;
    int destroy_flag;
    int max_queue_size;
    int idle_queue_num;

    pthread_mutex_t mutex;
    pthread_cond_t cond;
}pthreadpool;

int pthreadpool_init(pthreadpool *pool, int max_thread_num, int max_queue_size);

int add_task(pthreadpool *pool, message_t *task);

void *pool_routine(void *pool_ptr);

int pool_destroy(pthreadpool *pool);























