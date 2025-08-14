#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include "pthreadpool.h"
#include "httpprocess.h"


int pthreadpool_init(pthreadpool *pool, int max_thread_num, int max_queue_size)
{   
    if(pool == NULL || max_thread_num < 1 || max_queue_size < 0)
    {
        printf("[%d]params illegal\n",__LINE__);
        return -1;
    }

    int ret = 0;    
    pool->destroy_flag = 0;
    pool->max_thread_num = max_thread_num;
    pool->idle_thread_num = max_thread_num;
    pool->max_queue_size = max_queue_size;
    pool->idle_queue_num = max_queue_size;
    pool->queue_head = NULL;
    pool->queue_tail = NULL;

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

int add_task(pthreadpool *pool, message_t *task)
{
    static int one = 1;
    pthread_mutex_lock(&pool->mutex);
    if(pool->idle_queue_num == 0 || pool->idle_thread_num == 0)
    {
        printf("[%d]no idle_queue_num[%d] or no idle_thread_num[%d]\n", __LINE__, pool->idle_queue_num, pool->idle_thread_num);
        pthread_mutex_unlock(&pool->mutex);
        return -1;
    }
    printf("add_task start\n");
    if(pool->queue_head == NULL)
    {
        pool->queue_head = task;
        pool->queue_tail = task;
        pool->queue_tail->next = NULL;
        pool->idle_queue_num--;
    }
    else
    {
        pool->queue_tail->next = task;
        pool->queue_tail = task;
        pool->queue_tail->next = NULL;
        pool->idle_queue_num--;
    }

    pthread_mutex_unlock(&pool->mutex);
    message_t *tmp = pool->queue_head;
    while(tmp != NULL)
    {
        printf("tmp->arg:%d\n",tmp->content);
        tmp = tmp->next;
    }
    printf("pthread_cond_signal start\n");
    pthread_cond_signal(&pool->cond);
    return 0;
}

void *pool_routine(void *pool_ptr)
{
    printf("pool_routine start\n");
    //pthread_detach(pthread_self());
    pthreadpool *pool = (pthreadpool *)pool_ptr;
    while(1)
    {
        pthread_mutex_lock(&pool->mutex);
        while((pool->queue_head == NULL) && (!pool->destroy_flag))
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

        pool->idle_queue_num++;
        pool->idle_thread_num--;
        message_t *task_start = pool->queue_head;
        printf("task_start\n");
        printf("[1]task_start->content:%d\n",task_start->content);
        pthread_mutex_unlock(&pool->mutex);

        if(http_interaction(task_start->content) < 0)
        {
            for(int i = 2; i > 0; i--)
            {
                printf("reaction!!![%d]\n",i);
                if(http_interaction(task_start->content) == 0)
                {
                    break;
                }
            }
        }

        pthread_mutex_lock(&pool->mutex);
        if(pool->queue_head->next != NULL)
        {
            printf("pool->queue_head = pool->queue_head->next\n");
            pool->queue_head = pool->queue_head->next;
        }
        else
        {
            printf("pool->queue_head = NULL\n");
            pool->queue_head = NULL;
        }
        pool->idle_thread_num++;
        free(task_start);
        task_start = NULL;
        pthread_mutex_unlock(&pool->mutex);
    }
    pthread_exit(NULL);
}

int pool_destroy(pthreadpool *pool)
{
    printf("pool_destroy start\n");
    if(pool->destroy_flag)//
    {
        return -1;
    }
    pool->destroy_flag = 1;
    pthread_cond_broadcast(&pool->cond);

    message_t *task_end = NULL;
    while(pool->queue_head != NULL)
    {
        task_end = pool->queue_head;
        pool->queue_head = pool->queue_head->next;
        free(task_end);
    }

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




































