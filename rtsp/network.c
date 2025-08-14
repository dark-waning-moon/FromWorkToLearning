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
#include <network.h>

int rtp_rtcp_socket_init(int port)
{
    int server_rtp_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if(server_rtp_fd < 0)
    {
        ERROR("rtp/rtcp socket fail\n");
        return -1;
    }

    int on = 1;
    if(setsockopt(server_rtp_fd, SOL_SOCKET, SO_REUSEADDR, (const char *)&on, sizeof(on)) < 0)
    {
        ERROR("rtp/rtcp setsockopt fail\n");
        return -1;
    }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));   
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(port);
    if (bind(server_rtp_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        ERROR("rtp/rtcp bind fail\n");
        return -1;
    }

    INFO("rtp_rtcp_socket_init success, socketfd:%d, ip:%s, port:%d\n", server_rtp_fd, inet_ntoa(server_addr.sin_addr), ntohs(server_addr.sin_port));
    return server_rtp_fd;
}

int rtsp_soket_init()
{
    int server_rtsp_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_rtsp_fd < 0)
    {
        ERROR("rtsp socket fail\n");
        return -1;
    }

    int on = 1;
    if(setsockopt(server_rtsp_fd, SOL_SOCKET, SO_REUSEADDR, (const char *)&on, sizeof(on)) < 0)
    {
        ERROR("rtsp setsockopt fail\n");
        return -1;
    }

    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(SERVER_RTSP_PORT);
    if(bind(server_rtsp_fd, (struct sockaddr *)&address, sizeof(struct sockaddr)) < 0)
    {
        ERROR("rtsp bind fail\n");
        return -1;
    }

    if(listen(server_rtsp_fd, MAX_LISTEN_NUM) < 0)
    {
        ERROR("rtsp listen fail\n");
        return -1;
    }

    INFO("rtsp_soket_init success, socketfd:%d, ip:%s, port:%d\n", server_rtsp_fd, inet_ntoa(address.sin_addr), ntohs(address.sin_port));
    return server_rtsp_fd;
}

//传递的buff不能为常量，否则直接段错误
Client_Rtsp_Message parse_rtsp(char *buff)
{
    char *first_line;
    char *remain_line;
    char *CSeq;
    Client_Rtsp_Message client_msg;

    INFO("strtok_r start\n");
    first_line = strtok_r(buff, "\r\n", &remain_line);//remain_line必须为指针类型
    INFO("strtok_r end\n");
    sscanf(first_line, "%s %s %s\r\n", client_msg.method, client_msg.url, client_msg.version);
    CSeq = strstr(remain_line, "CSeq:");
    sscanf(CSeq, "CSeq: %d\r\n", &client_msg.cseq);

    if(!strcmp(client_msg.method, "SETUP"))
    {
        char *Transport; 
        Transport = strstr(remain_line, "Transport:");
        sscanf(Transport, "Transport: RTP/AVP/UDP;unicast;client_port=%d-%d\r\n", &client_msg.client_rtp_port, &client_msg.client_rtcp_port);
    }

    INFO("parse_rtsp success, method:%s, url:%s, version:%s, CSeq:%d, client_rtp_port:%d, client_rtcp_port:%d\n",     \
    client_msg.method, client_msg.url, client_msg.version, client_msg.cseq, client_msg.client_rtp_port, client_msg.client_rtcp_port);
    return client_msg;
}

int rtsp_respond_send(char *buff, int client_fd)
{
    if(send(client_fd, buff, strlen(buff)) < 0)
    {
        ERROR("rtsp_respond fail\n");
        close(client_fd);
        return -1;
    }
    else
    {
        INFO("rtsp_respond success:\n%s", buff);
        return 0;
    }
}

int rtsp_respond(Client_Rtsp_Message client_msg, int client_fd)
{
    char buff[1024];
    char sdp[1024];
    char localip[100];
    sscanf(client_msg.url, "rtsp://%[^/]/", localip);
    if(!strcmp(client_msg.method, "OPTIONS"))
    {
        memset(buff, 0, sizeof(buff));
        sprintf(buff, 
            "RTSP/1.0 200 OK\r\n"
            "CSeq: %d\r\n"
            "Public: OPTIONS, DESCRIBE, SETUP, PLAY\r\n\r\n", client_msg.cseq);
    }
    else if(!strcmp(client_msg.method, "DESCRIBE"))
    {
        memset(buff, 0, sizeof(buff));
        memset(sdp, 0, sizeof(sdp));
        sprintf(sdp, 
            "v=0\r\n"
            "o=- 9%ld 1 IN IP4 %s\r\n"
            "t=0 0\r\n"
            "a=control:*\r\n"
            "m=video 0 RTP/AVP/UDP 96\r\n"
            "a=rtpmap:96 H264/90000\r\n"
            "a=control:track0\r\n", time(NULL), localip);

        sprintf(buff,
            "RTSP/1.0 200 OK\r\n"
            "CSeq: %d\r\n"
            "Content-Base: %s\r\n"
            "Content-type: applocation/sdp\r\n"
            "Content-length: %d\r\n\r\n"
            "%s", client_msg.cseq, client_msg, strlen(sdp), sdp);
    }
    else if(!strcmp(client_msg.method, "SETUP"))
    {
        memset(buff, 0, sizeof(buff));
        sprintf(buff,
            "RTSP/1.0 200 OK\r\n"
            "CSeq: %d\r\n"
            "Transport: RTP/AVP;unicast;client_port=%d-%d;server_port=%d-%d\r\n"
            "Session: 1603833125\r\n\r\n", client_msg.cseq, client_msg.client_rtp_port, client_msg.client_rtcp_port, SERVER_RTP_PORT, SERVER_RTCP_PORT);
    }
    else if(!strcmp(client_msg.method, "PLAY"))
    {
        memset(buff, 0, sizeof(buff));
        sprintf(buff,
            "RTSP/1.0 200 OK\r\n"
            "CSeq: %d\r\n"
            "Range: npt=0.000-\r\n"
            "Session: 1603833125; timeout=60\r\n\r\n", cseq)
    }
    else
    {
        close(client_fd);
        return -1;
    }
    return rtsp_respond_send(buff, client_fd);
}

int main()
{
    INFO("rtsp_soket_init start \n");
    int server_rtsp_fd = rtsp_soket_init();
    INFO("rtp_rtcp_socket_init start \n");
    int server_rtp_fd = rtp_rtcp_socket_init(SERVER_RTP_PORT);
    INFO("rtp_rtcp_socket_init start \n");
    int server_rtcp_fd = rtp_rtcp_socket_init(SERVER_RTCP_PORT);
    INFO("parse_rtsp start \n");

    fd_set readfds;
    struct timeval timeout;
    while(1)
    {
        timeout.tv_sec = 100;
        timeout.tv_usec = 500;
        FD_ZERO(&readfds);
        FD_SET(*server_rtsp_fd, &readfds);
        int maxfdp = *server_rtsp_fd + 1;
        switch(select(maxfdp, &readfds, NULL, NULL, &timeout))
        {
            case -1: 
                ERROR("[%d]select fail return -1\n",__LINE__);
                exit(-1);
                break;
            case 0:
                ERROR("[%d]select timeout return 0\n",__LINE__);
                break;
            default:
                if(FD_ISSET(*server_rtsp_fd, &readfds))
                {
                    int client_fd = accept(sockfd, (struct sockaddr *)&addr, &len);
                    if(client_fd < 0)
                    {
                        ERROR("accept fail\n");
                        exit(-1);
                    }
                    char recv_str[MAX_RECV_SIZE];
                    if(recv(clientfd, recv_str, MAX_RECV_SIZE, 0) < 0)
                    {
                        ERROR("recv fail\n");
                        exit(-1);
                    }
                    Client_Rtsp_Message client_msg = parse_rtsp(recv_str);
                    rtsp_respond(client_msg, client_fd);
                    close(client_fd);
                }
        }
        sleep(3);
    }
    close(server_rtp_fd);
    close(server_rtcp_fd);
    close(server_rtsp_fd);
    return 0;
}
































