#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/select.h>

//data type 
typedef struct s_client
{
	int id;
	char msg [4097];
}t_client;

//global vars

t_client clients [1024];
char buffRead[4097], buffWrite[5000];
int max_fd = 0, next_id = 0;
fd_set active_fds, red_fds, write_fds;

//helpers

void exitError(char *str)
{
	write(2, str, strlen(str));
	exit(1);
}

void sendMsg(int sender_fd)
{
	for(int fd = 0;fd <= max_fd;fd++)
		if(FDISSET(fd, &write_fds) && fd != sender_fd)
			send(fd, buffWrite, strlen(buffWrite), 0);
}

int main(int ac, char **av)
{
	//init and socket creation
	if(ac != 2)
		exitError("Wrong number of arguments\n");

	int sockfd = socket(AF_INET, SOCK_STREAM,0);
}