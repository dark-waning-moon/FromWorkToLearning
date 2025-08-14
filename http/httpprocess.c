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
#include <sys/stat.h>
#include <fcntl.h>

#define WWWROOT "/media/sangfor/vdb/tmp/http/"

char *http_parse(char * buff)
{
    char *remain_buf = NULL;
    char *method = strtok_r(buff, " ", &remain_buf);
    if(method == NULL)
    {
        printf("[%d]strtok_r fail\n",__LINE__);
        return NULL;
    }

    printf("[%d]request method: %s\n", __LINE__, method);
    char *http_url= strtok_r(NULL, " ", &remain_buf);
    if(http_url == NULL)
    {
        printf("[%d]strtok_r fail\n",__LINE__);
        return NULL;
    }
    
    printf("[%d]request http_url:%s\n", __LINE__, http_url);
    if(strstr(http_url, "index.html") != NULL)
    {
        return "index.html";
    }
    memset(remain_buf, 0, sizeof(remain_buf));
    char * tmp_buf = strtok_r(http_url, "'\'", &remain_buf);
    while(tmp_buf)
    {
        tmp_buf = strtok_r(NULL, "'\'", &remain_buf);
    }
    printf("[%d]request http_file:%s\n", __LINE__, remain_buf);
    return remain_buf;
}

int  send_httpfile(int clientfd, char* filename)
{
    printf("send_httpfile start\n");
    size_t required_size = strlen(WWWROOT) + strlen(filename) + 1;
    char *web_path = (char *)malloc(required_size);
    if(web_path == NULL)
    {
        printf("[%d]malloc fail\n", __LINE__);
        free(web_path);
        web_path = NULL;
        return -1;
    }
    strcat(web_path, WWWROOT); 
    strcat(web_path, filename); 
    printf("open web_path[%s] start\n", web_path);
    int web_fd = open(web_path, O_RDONLY);
    if(web_fd < 0)
    {
        printf("requested file not found\n");
        if(strcmp(filename, "404.html") != 0)
        {
            if(send_httpfile(clientfd, "404.html") < 0)
            {
                printf("[%d]send 404 fail\n", __LINE__);
                goto FAIL;
            }
        }
        else 
            goto FAIL;
        goto FAIL;
    }

    printf("lseek web_fd start\n");
    int len = lseek(web_fd, 0, SEEK_END);
    lseek(web_fd, 0, SEEK_SET);
    char respond_head[1024];

    if(strcmp(filename, "404.html") != 0)
    {
        sprintf(respond_head, \
            "HTTP/1.1 200 OK\r\n"\
            "Server: xkxy\r\n"\
            "Content-Length: %d\r\n\r\n", len);
        printf("%s\n", respond_head);
    }
    else
    {
        sprintf(respond_head, \
            "HTTP/1.1 404 Not Found\r\n"\
            "Server: xkxy\r\n"\
            "Connection: keep-alive\r\n"\
            "Content-Length: %d\r\n\r\n", len);
        printf("%s\n", respond_head);
    }

    if(send(clientfd, respond_head, strlen(respond_head), 0) < 0)
    {
        printf("[%d]send fail\n", __LINE__);
        goto FAIL;
    }

    int num = 1;
    char data[1024];
    memset(data, 0, sizeof(data));
    while(1)
    {
        printf("data read start\n");
        num = read(web_fd, data, 1024);
        if(num == 0)
        {
            printf("[%d]data send over\n", __LINE__);
            break;
        }
        else if(num < 0)
        {
            printf("[%d]data read fail\n", __LINE__);
            goto FAIL;
        }
        if(send(clientfd, data, num, 0) < 0)
        {
            printf("[%d]send fail\n", __LINE__);
            goto FAIL;
        }
    }
    free(web_path);
    web_path = NULL;
    close(web_fd);
    return 0;
FAIL:
    free(web_path);
    web_path = NULL;
    close(web_fd);
    return -1;
}

int http_interaction(int mess_c)
{
    struct sockaddr_in client_addr;
    socklen_t size = sizeof(client_addr);//经量使用相同格式
    printf("mess_c:%d\n",mess_c);
    int new_clientfd = accept(mess_c, (struct sockaddr *)&client_addr, &size);
    if(new_clientfd < 0)
    {
        printf("[%d]accept fail\n",__LINE__);
        return -1;
    }
    printf("accept success[%s:%d]\n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
    int on = 1;
    if(setsockopt(new_clientfd, SOL_SOCKET, SO_KEEPALIVE, (void *)&on, sizeof (on)) < 0)
    {
        printf("[%d]setsockopt fail\n",__LINE__);
        return -1;
    } 
    
    char buffer[1024];
    memset(buffer, 0, sizeof(buffer));
    printf("recv start\n");
    int len = recv(new_clientfd, buffer, sizeof(buffer), 0);
    if(len < 0)
    {
        printf("[%d]recv fail\n",__LINE__);
        return -1;
    }

    printf("recv:\n%s\n", buffer);
    char *filename = http_parse(buffer);
    if(filename == NULL)
    {
        printf("[%d]http_parse fail\n",__LINE__);
        if(send_httpfile(new_clientfd, "404.html") < 0)
        {
            printf("[%d]send 404 fail\n", __LINE__);
            return -1;
        }
        return -1;
    }

    if(send_httpfile(new_clientfd, filename) < 0)
    {
        printf("[%d]send_httpfile fail[%s]\n",__LINE__, filename);
        return -1;
    }

    printf("http_interaction over!!!\n");
    return 0;

}






































