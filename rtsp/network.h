#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdarg.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>

#define SERVER_RTSP_PORT 8554
#define SERVER_RTP_PORT 8556
#define SERVER_RTCP_PORT 8557
#define MAX_LISTEN_NUM 8
#define MAX_RECV_SIZE 1024

#define ERROR(format, ...) printf("[%s][%d] error: " format, __func__, __LINE__, ##__VA_ARGS__)
#define INFO(format, ...) printf("[%s][%d] info: " format, __func__, __LINE__, ##__VA_ARGS__)

typedef struct {
    char method[20];
    char url [100];
    char version[20];
    int cseq;
    int client_rtp_port;
    int client_rtcp_port;
}Client_Rtsp_Message;






