#include <sys/select.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>
#include "pthreadpool.h"
#include "httpprocess.h"

#define SERVER_PORT 88
#define LISTEN_BACKLOG 8

int socket_init(int *server_fd)
{

    *server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if(*server_fd < 0)
    {
        printf("[%d]socket fail\n", __LINE__);
        return -1;
    }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;
    if(bind(*server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)//指针储存目标指向的地址，&server_addr等于指针，struct sockaddr *为强转
    {
        printf("[%d]bind fail\n", __LINE__);
        close(*server_fd);
        return -1;
    }

    if(listen(*server_fd, LISTEN_BACKLOG) < 0)
    {
        printf("[%d]listen fail\n", __LINE__);
        close(*server_fd);
        return -1;
    }
    printf("socket_init success[%s:%d]\n", inet_ntoa(server_addr.sin_addr), ntohs(server_addr.sin_port));
    return 0;
}

int main()
{
    signal(SIGPIPE, SIG_IGN);//忽视SIGPIPE信号，这样向已关闭的管道or套接字写入数据时，write 或 send 函数会返回 -1, 防止程序因 SIGPIPE 而意外退出
    int *server_fd = (int *)malloc(sizeof(int));
    if(server_fd == NULL)
    {
        printf("[%d]server_fd malloc fail\n",__LINE__);
        return -1;
    }

    if(socket_init(server_fd) < 0)
    {
        printf("[%d]socket_init fail\n",__LINE__);
        return -1;       
    }

    pthreadpool *pool = (pthreadpool *)malloc(sizeof(pthreadpool));
    if(pool == NULL)
    {
        printf("[%d]pool malloc fail\n",__LINE__);
        return -1;
    }
    pthreadpool_init(pool, 2, 5);

    fd_set readfds;
    struct timeval timeout;

    while(1)
    {
        timeout.tv_sec = 100;
        timeout.tv_usec = 500;
        FD_ZERO(&readfds);
        FD_SET(*server_fd, &readfds);
        int maxfdp = *server_fd + 1;
        switch(select(maxfdp, &readfds, NULL, NULL, &timeout))
        {
            case -1: 
                printf("[%d]select fail return -1\n",__LINE__);
                exit(-1);
                break;
            case 0:
                printf("[%d]select timeout return 0\n",__LINE__);
                break;
            default:
                if(FD_ISSET(*server_fd, &readfds))
                {
                    message_t *msg = malloc(sizeof(message_t));//此处不建议使用非指针结构体变量（栈上变量），调用结束后会被自动销毁导致链表节点循环错乱
                    memset(msg, 0, sizeof(message_t));
                    msg->content = *server_fd;
                    msg->next = NULL;
                    int ret = add_task(pool, msg);   
                    while(ret != 0)
                    {
                        sleep(3);
                        ret = add_task(pool, msg);
                    }
                    msg = NULL;
                }
            sleep(3);
        }
    }
    free(pool);
    free(server_fd);
    return 0;
}


