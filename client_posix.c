#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mqueue.h>
#include <fcntl.h>
#include <sys/stat.h>

#define SERVER_QUEUE "/server"
#define CLIENT_QUEUE "/client"
#define MAX_MSG 256

int main() 
{
    mqd_t q_server = mq_open(SERVER_QUEUE, O_RDONLY);
    if (q_server == (mqd_t) - 1) 
    { 
        perror("mq_open server"); 
        exit(1); 
    }

    mqd_t q_client = mq_open(CLIENT_QUEUE, O_WRONLY);
    if (q_client == (mqd_t) - 1) 
    { 
        perror("mq_open client"); 
        exit(1); 
    }

    char buf[MAX_MSG];
    if (mq_receive(q_server, buf, sizeof(buf), NULL) == -1) 
    {
        perror("mq_receive"); 
        exit(1);
    }
    printf("Client: got \"%s\"\n", buf);

    const char *reply = "Hello!";
    if (mq_send(q_client, reply, strlen(reply) + 1, 0) == -1) 
    {
        perror("mq_send"); 
        exit(1);
    }
    printf("Client: sent \"%s\"\n", reply);

    mq_close(q_server);
    mq_close(q_client);
    return 0;
}
