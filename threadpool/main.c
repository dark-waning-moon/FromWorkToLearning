#include<unistd.h>
#include<stdlib.h>
#include<stdint.h>
#include"pthreadpool.h"

//任务函数
void *display(void *num)
{
    printf("receive num: %lu\n", (uintptr_t)num);
    sleep(1);
    return 0;
}

//主函数
int main(int argc, char* argv[])
{
    //初始化线程池指针
    pthreadpool *pool = (pthreadpool *)malloc(sizeof(pthreadpool));
    if(pool == NULL)
    {
        printf("[%d]pool malloc fail\n",__LINE__);
        return -1;
    }
    printf("argv[1]%d: argv[2]%d\n", atoi(argv[1]),atoi(argv[2]));//atoi转换为整型
    pthreadpool_init(pool, atoi(argv[1]), atoi(argv[2]));

    //循环添加任务
    int ret = -1;
    for(uintptr_t i = 0; i < atoi(argv[2]); i++)
    {
        //初始化任务节点
        task_t *task = (task_t *)malloc(sizeof(task_t));
        if(task == NULL)
        {
            printf("[%d]task malloc fail\n",__LINE__);
            return -1;
        }
        task->pthread_handle = display;
        task->next = NULL;
        //char *tmp = NULL;
        //snprintf(tmp, sizeof(tmp), "%d", i);
        task->arg = (void*)i; 

        //若任务队列也已满，新的添加任务将被等待
        ret = add_task(pool, task);   
        while(ret != 0)
        {
            sleep(3);
            ret = add_task(pool, task);
        }
    }

    //任务执行完进行线程池的销毁
    sleep(10);
    pool_destroy(pool);
    return 0;
} 