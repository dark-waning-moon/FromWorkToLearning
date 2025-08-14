#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <stdint.h>
#include "pthreadpool.h"

int pthreadpool_init(pthreadpool *pool, int max_thread_num, int max_queue_size)
{   
    //传入参数合法性判断
    if(pool == NULL || max_thread_num < 1 || max_queue_size < 0)
    {
        printf("[%d]params illegal\n",__LINE__);
        return -1;
    }

    //结构体属性赋值
    int ret = 0;    
    pool->destroy_flag = 0;
    pool->max_thread_num = max_thread_num;
    pool->idle_thread_num = max_thread_num;
    pool->max_queue_size = max_queue_size;
    pool->idle_queue_num = max_queue_size;
    pool->queue_head = NULL;
    pool->queue_tail = NULL;

    //初始化互斥锁与条件变量
    ret = pthread_mutex_init(&pool->mutex,NULL);
    if(ret != 0)
    {
        printf("[%d]pthread_mutex_init fail\n",__LINE__);
        return -1;
    }
    ret = pthread_cond_init(&pool->cond,NULL);
    if(ret != 0)
    {
        printf("[%d]pthread_cond_init fail\n",__LINE__);
        return -1;
    }

    //线程创建
    pool->thread_id = (pthread_t *)malloc(sizeof(pthread_t)*max_thread_num);
    if(pool->thread_id == NULL)
    {
        printf("[%d]malloc fail\n", __LINE__);
        return -1;
    }

    for(int i = 0; i < max_thread_num; i++)
    {
        ret = pthread_create(&pool->thread_id[i], NULL, &pool_routine, pool);
        if(ret != 0)
        {
            printf("[%d]pthread_create fail\n", __LINE__);
            return -1;
        }
    }

    printf("pthreadpool_init success\n");
    return ret;
}

int add_task(pthreadpool *pool, task_t *task)
{
    //上锁，并检查当前队列是否有空位
    pthread_mutex_lock(&pool->mutex);
    if(pool->idle_queue_num == 0)
    {
        printf("[%d]no idle_queue_num\n",__LINE__);
        pthread_mutex_unlock(&pool->mutex);
        return -1;
    }
    printf("add_task start\n");

    //入队操作，入队完后解锁
    if(pool->queue_head == NULL)
    {
        pool->queue_head = task;
        pool->queue_tail = task;
        pool->idle_queue_num--;
    }
    else
    {
        pool->queue_tail->next = task;//此处顺序不能反，必须先改变next指向
        pool->queue_tail = task;
        pool->idle_queue_num--;
    }
    pthread_mutex_unlock(&pool->mutex);

    //遍历当前队列，打印存储参数
    task_t *tmp = pool->queue_head;
    while(tmp != NULL)
    {
        printf("tmp->arg:%lu\n", (uintptr_t)tmp->arg); 
        tmp = tmp->next;
    }
    tmp = NULL;

    //发送信号唤醒线程开始工作
    printf("pthread_cond_signal start\n");
    pthread_cond_signal(&pool->cond);
    return 0;
}

void *pool_routine(void *pool_ptr)
{
    printf("pool_routine start\n");
    //pthread_detach(pthread_self());   //线程分离，让系统自动回收线程资源,不可与pthread_join同时使用
    pthreadpool *pool = (pthreadpool *)pool_ptr;
    while(1)
    {
        //线程等待与循环退出判断
        pthread_mutex_lock(&pool->mutex);
        while((pool->queue_head == NULL) && (!pool->destroy_flag))//任务队列为空且线程池摧毁标志为0
        {
            pthread_cond_wait(&pool->cond, &pool->mutex);
        }
        pthread_t tmpid = pthread_self();
        printf("pthread_cond_wait[%ld] wake\n", tmpid);
        if(pool->destroy_flag)
        {
            pthread_mutex_unlock(&pool->mutex);
            printf("pthread_cond_wait[%ld] over\n", tmpid);
            break;
        }

        //更新队列和线程池标志，取出头节点任务
        pool->idle_queue_num++;
        pool->idle_thread_num--;
        task_t *task_start = pool->queue_head;
        pool->queue_head = pool->queue_head->next;
        printf("task_start\n");
        pthread_mutex_unlock(&pool->mutex);

        //任务执行
        if((*(task_start->pthread_handle))(task_start->arg) < 0)
        {
            printf("[%d]pthread_handle fail\n",__LINE__);
        }

        //释放完成任务的节点
        pthread_mutex_lock(&pool->mutex);
        pool->idle_thread_num++;
        free(task_start);
        task_start = NULL;
        pthread_mutex_unlock(&pool->mutex);
    }
    pthread_exit(NULL);
}

int pool_destroy(pthreadpool *pool)
{
    //改变线程池摧毁标志，发送广播信号唤醒所有线程
    printf("pool_destroy start\n");
    if(pool->destroy_flag)//
    {
        return -1;
    }
    pool->destroy_flag = 1;
    pthread_cond_broadcast(&pool->cond);

    //任务队列释放
    task_t *task_end = NULL;
    while(pool->queue_head != NULL)
    {
        task_end = pool->queue_head;
        pool->queue_head = pool->queue_head->next;
        free(task_end);
    }
    task_end = NULL;

    //线程资源回收与销毁
    for(int i = 0; i < pool->max_thread_num; i++)
    {
        pthread_join(pool->thread_id[i], NULL); 
    }
    pthread_mutex_destroy(&pool->mutex);
    pthread_cond_destroy(&pool->cond);
    free(pool);
    pool = NULL;

    return 0;
}




































