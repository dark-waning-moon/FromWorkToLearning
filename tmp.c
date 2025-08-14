#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdarg.h>

#define ERROR(format, ...) printf("[%s][%d] error: " format, __func__, __LINE__, ##__VA_ARGS__)

int main(){


    char xxx[] = "Transport: RTP/AVP;unicast;client_port=54492-54493\r\n\r\n"; 
					
	int clientRtpPort;
	int clientRtcpPort;

    printf("%s\n", xxx);
	sscanf(xxx, "Transport: RTP/AVP;unicast;client_port=%d-%d\r\n",	\
		&clientRtpPort, &clientRtcpPort);

	printf("%d-%d\n", clientRtpPort, clientRtcpPort);
	
	ERROR("hhhhhh\n");
    ERROR("Value: %d\n", 42);

    int fd = open("log/xxx", O_RDWR | O_CREAT);
    if(fd < 0)
    {
    	ERROR("file created/opened failed \n");
    }else
    {
    	ERROR("file created/opened successed \n");
    }
	return 0;
}