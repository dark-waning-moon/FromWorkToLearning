#include <stdio.h>

char *http_parse(char * buff);

int  send_httpfile(int clientfd, char* filename);

int http_interaction(int mess_c);