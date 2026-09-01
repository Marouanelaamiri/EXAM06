// 8 todo
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/select.h>

typedef struct s_client
{
	int id;
	char msg[5000];
} t_client;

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
		exitError("Wrong number of arguments");
	int sockfd = socket(AF_INET, SOCK_STREAM, 0); // have
	if (sockfd == -1)
		exitError("Fatal error\n");
	max_fd = sockfd;
	FD_ZERO(&active_fds);
	FD_SET(sockfd, &active_fds);

	// bind and listen
	struct sockaddr_in sadd = {0};
	sadd.sin_addr.s_addr = htonl(2130706433);							   // have
	sadd.sin_family = AF_INET;											   // have
	sadd.sin_port = htons(atoi(av[1]));									   // have
	if ((bind(sockfd, (const struct sockaddr *)&sadd, sizeof(sadd))) != 0) // have
		exitError("Fatal error\n");
	if (listen(sockfd, 10) != 0) // have
		exitError("Fatal error\n");

	// loop while(1) select
	while (1)
	{
		read_fds = write_fds = active_fds;							   // setting the read and write fd sets to the active fd set so we can use select to check for activity on those fds
		if (select(max_fd + 1, &read_fds, &write_fds, NULL, NULL) < 0) // using select to check for activity on the fds in the read and write fd sets
			continue;												   // if select returns a negative value, there was an error, so we continue to the next iteration of the loop

		// accept new connection
		for (int fd = 0; fd <= max_fd; fd++) // looping thru the fds and checking if any of them are set in the read fd set, if they are, we check if they are the server socket, if they are, we accept the new connection and add it to the active fd set
		{
			if (!FD_ISSET(fd, &read_fds))
				continue; // skip inactive descriptors early to avoid unnecessary processing

			if (fd == sockfd)							  // if the fd is set in the read fd set and it is the server socket, we accept the new connection
			{											  // this check is necessary because we want to accept new connections only on the server socket, not on any of the client sockets
														  // if we accept a new connection on a client socket, we would be trying to accept a connection on a socket that is already connected, which would result in an error
				int cl_sock = accept(sockfd, NULL, NULL); // create new socket for the client
				if (cl_sock == -1)
					exitError("Fatal error\n");
				if (cl_sock > max_fd)												   // if the new client socket is greater than the current max_fd, update max_fd
					max_fd = cl_sock;												   // so we can add it to the active_fds set and use it in select
				clients[cl_sock].id = next_id++;									   // setting up the new client id = 1
				bzero(clients[cl_sock].msg, sizeof(clients[cl_sock].msg));			   // setting up the new client message buffer to 0
				FD_SET(cl_sock, &active_fds);										   // adding the new client socket to the active fd set so we can use it in select
				sprintf(buffWrite, "New client connected: %d\n", clients[cl_sock].id); // printing the new client id to the console
				sendMsg(cl_sock);													   // sending the new client message to all other clients
				break;																   // break out of the for loop so we can go back to the while loop and check for activity on the fds again
			}
			// recv sprintf sendmsg FDCLR close break
			// this step checks if the fd is set in the read fd set and it is not the server socket, we receive the message from the client, format it, send it to all other clients, clear the fd from the active fd set, close the socket, and break out of the for loop so we can go back to the while loop and check for activity on the fds again
			else
			{
				int read_byts = recv(fd, buffRead, sizeof(buffRead) - 1, 0); // receive the message from the client - 1 is for the null terminator
				if (read_byts <= 0)											 // if the client has disconnected or there was an error receiving the message, we clear the fd from the active fd set, close the socket, and break out of the for loop so we can go back to the while loop and check for activity on the fds again
				{
					sprintf(buffWrite, "Client %d disconnected\n", clients[fd].id);
					sendMsg(fd);
					FD_CLR(fd, &active_fds);
					close(fd);
					break;
				}
				// if the client has sent a message, we format it and send it to all other clients
				buffRead[read_byts] = '\0';
				for (int i = 0, j = strlen(clients[fd].msg); i < read_byts; i++, j++)
				{									  // loop through the message and add it to the client's message buffer
					clients[fd].msg[j] = buffRead[i]; // add the character to the client's message buffer
					if (clients[fd].msg[j] == '\n')
					{ // if we reach the end of the message, we format it and send it to all other clients, and clear the client's message buffer
						clients[fd].msg[j] = '\0';
						sprintf(buffWrite, "Client %d: %s\n", clients[fd].id, clients[fd].msg);
						sendMsg(fd);
						bzero(clients[fd].msg, sizeof(clients[fd].msg));
						j = -1; // reset j to -1 so that when it is incremented at the end of the loop, it will be 0 and we can start adding characters to the client's message buffer from the beginning
					}
				}
			}
		}
	}
}