#include <stdio.h>
#include <pthread.h>

//任务队列节点
typedef struct task_t
{
    void *(*pthread_handle)(void *);    //函数指针，用于执行特定任务
    void *arg;  //传递给pthread_handle的参数
    struct task_t *next; //指向下一个节点
}task_t;

//线程池
typedef struct 
{
    pthread_t *thread_id; //线程id
    task_t *queue_head; //任务队列头指针
    task_t *queue_tail; //任务队列尾指针

    int max_thread_num; //线程池拥有的最大线程数(保持固定)
    int idle_thread_num; //未执行任务的空闲线程数
    int destroy_flag;   //线程池摧毁标志
    int max_queue_size; //任务队列容纳的最大队列数
    int idle_queue_num; //空闲的队列数

    pthread_mutex_t mutex;  //互斥锁
    pthread_cond_t cond;    //条件变量
}pthreadpool;

//函数接口

//线程池初始化
int pthreadpool_init(pthreadpool *pool, int max_thread_num, int max_queue_size);

//添加任务到任务队列
int add_task(pthreadpool *pool, task_t *task);

//线程池循环执行任务
void *pool_routine(void *pool_ptr);

//线程池摧毁
int pool_destroy(pthreadpool *pool);























