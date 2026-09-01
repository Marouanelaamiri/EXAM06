#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/select.h>

// data struct
typedef struct s_client
{
	int id;
	char msg[5000];
}t_client;

// global vars
t_client clients[1024];
char buffRead[5000], buffWrite[6000];
int max_fd = 0, next_id = 0;
fd_set active_fds, read_fds, write_fds;
// helpers
void exitError(char *str)
{
	write(2, str, strlen(str));
	exit(1);
}
void sendMsg(int sender_fd)
{
	for (int fd = 0; fd <= max_fd; fd++)
		if (FD_ISSET(fd, &write_fds) && fd != sender_fd)
			send(fd, buffWrite, strlen(buffWrite), 0);
}
int main(int ac, char **av)
{
	// init socket max_fd FDZERO FDSET
	if (ac != 2)
		exitError("Fatal error\n");
	int sockfd = socket(AF_INET, SOCK_STREAM, 0); //have
	if (sockfd == -1)
		exitError("Fatal error\n");
	max_fd = sockfd;
	FD_ZERO(&active_fds);
	FD_SET(sockfd, &active_fds);
	// bind and listen
	struct sockaddr_in sadd;
	memset(&sadd, 0, sizeof(sadd));
	sadd.sin_family = AF_INET; //have
	sadd.sin_addr.s_addr = htonl(2130706433);//have
	sadd.sin_port = htons(atoi(av[1])); //have
	if ((bind(sockfd, (const struct sockaddr *)&sadd, sizeof(sadd))) != 0)//have
		exitError("Fatal error\n");
	if (listen(sockfd, 10) != 0)//have
		exitError("Fatal error\n");

	// loop while(1) select
	while (1)
	{
		read_fds = write_fds = active_fds;
		if (select(max_fd + 1, &read_fds, &write_fds, NULL, NULL) < 0)
			continue;
		// accept client
		for (int fd = 0; fd <= max_fd; fd++)
		{
			if (FD_ISSET(fd, &read_fds) && fd == sockfd)
			{
				int cl_sock = accept(sockfd, NULL, NULL);
				if (cl_sock > max_fd)
					max_fd = cl_sock;
				clients[cl_sock].id = next_id++;
				bzero(clients[cl_sock].msg, sizeof(clients[cl_sock].msg));
				FD_SET(cl_sock, &active_fds);
				sprintf(buffWrite, "server: cient %d just arrived\n", clients[cl_sock].id);
				sendMsg(cl_sock);
				break;
			}
			// recv sprintf sendmsg FDCLR close break
			else if (FD_ISSET(fd, &read_fds))
			{
				int read_byts = recv(fd, buffRead, sizeof(buffRead) - 1, 0);
				if (read_byts <= 0)
				{
					sprintf(buffWrite, "server: cient %d just left\n", clients[fd].id);
					sendMsg(fd);
					FD_CLR(fd, &active_fds);
					close(fd);
					break;
				}
				// brodcast clents sprintf sendmsg bzero j-1
				else 
				{
					buffRead[read_byts] = '\0';
					for(int i = 0, j = strlen(clients[fd].msg); i < read_byts && (size_t)j < sizeof(clients[fd].msg)-1;i++,j++)
					{
						clients[fd].msg[j] = buffRead[i];
						if(clients[fd].msg[j] == '\n')
						{
							clients[fd].msg[j] = '\0';
							sprintf(buffWrite, "client %d: %s\n", clients[fd].id, clients[fd].msg);
							sendMsg(fd);
							bzero(clients[fd].msg, sizeof(clients[fd].msg));
							j = -1;
						}
					}
				}
			}
		}
	}
}
