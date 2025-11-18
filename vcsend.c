/* This code is derived from the CMPS 376 networking code by Marc Thomas
 *
 * The purpose of this code is to create a very simple Internet client which
 * reads data from the keyboard and passes it to vcrec over a socket. 
 *
 * Command line usage:
 *   $ vcsend <hostname> <portnumber>
 *
 *   hostname must be the name or IP address of vcrec, e.g. sleipnir
 *   portnumber must be the port than vcrec printed out
 *
 * TCP/IP socket functions used by this program:
 * 
 *   socket()        Create a byte stream for sending/receiving data
 *   connect()       Send a connection request to the server
 *   send()          Send data to the server
 *   recv()          Receive data from the server
 *   close()         Close the socket
 *
 * Connection process:
 *
 * vcsend                      vcrec
 * -------------------------   ------------------------- 
 *  
 * socket() (client socket)    socket() (listen socket)
 *                             bind()
 *                             getsockname()
 *                             listen()
 * connect() --------------->  accept() (creates 2nd data socket)
 *
 * (data exchange phase can be response-driven but if more
 *  than one descriptor must be managed use of select() is
 *  strongly recommended)
 * 
 * send() --------------------> recv()
 * recv() <-------------------- send()
 * 
 * close() (client socket)     close() (both data and listen socket)
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>      /* for gethostname() */
#include <arpa/inet.h>   /* for IP address structures and functions */
#include <netdb.h>       /* for gethostbyname() */
#include <sys/select.h>

int main(int argc, char *argv[], char *envp[])
{
	int	msgsock;  /* The data socket for the client */
	struct	sockaddr_in	name;
	struct	hostent	*hp;  /* Used to resolve hostname to IP address */
	char	buf[2048];
	int ret;

  /* We must give the hostname and portnumber on the command line. This
   * checks that the user has typed both. */
	if (argc < 3)
    {
		printf("usage: vcsend <hostname> <portnumber> \n");
		return -1;
	}

  /* Since we are allowing a domain name as the hostname, we must call
   * gethostbyname() to convert the hostname into an IP address. */
	hp = gethostbyname(argv[1]);
	if (hp == NULL)
	{
		printf("sender: gethostbyname() failed.\n");
        return -1;
	}
	printf("\nsender: hostname has been resolved.\n");

  /* Copy the resolved IP address over into the name structure along with 
   * the portnumber given on the command line */
  memcpy((char *)&name.sin_addr, (char *)hp->h_addr, hp->h_length);
	name.sin_family = AF_INET;
	name.sin_port = htons((short)atoi(argv[2]));	


  /* Allocate the data socket and attempt to connect to vcrec. Exit the 
   * program if either socket() or connect() fails. */
	msgsock = socket(AF_INET, SOCK_STREAM, 0);
	if (msgsock < 0)
	{
		perror("sender: socket() failed. ");
		return -1;
	}

	ret = connect(msgsock, (struct sockaddr *)&name, sizeof name);
	if (ret != 0)
	{
		perror("sender: connect() failed. ");
		return -1;
	}

    printf("sender: connection established.\n");

    fd_set readfds;
    int maxfd = (msgsock > STDIN_FILENO ? msgsock : STDIN_FILENO);

    while (1) 
    {
        FD_ZERO(&readfds);
        FD_SET(STDIN_FILENO, &readfds);
        FD_SET(msgsock, &readfds);

        printf("You (sender): ");
        fflush(stdout);

        if (select(maxfd + 1, &readfds, NULL, NULL, NULL) < 0) 
        {
            perror("sender: select() error");
            break;
        }

        if (FD_ISSET(STDIN_FILENO, &readfds)) 
        {
            bzero(buf, sizeof(buf));
            fgets(buf, sizeof(buf), stdin);
            buf[strcspn(buf, "\n")] = 0;

            if (strcmp(buf, ".") == 0) 
            {
                printf("sender: termination requested\n");
                break;
            }
            send(msgsock, buf, strlen(buf), 0);
        }

        if (FD_ISSET(msgsock, &readfds)) 
        {
            bzero(buf, sizeof buf);
            ret = recv(msgsock, buf, sizeof(buf), 0);
            if (ret <= 0)
            {
                printf("\nsender: connection closed by receiver\n");
                break;
            }
            printf("\nReceived from receiver: %s\n", buf);
        }
    }

    close(msgsock);
    return (0);
}  /* end of main */

