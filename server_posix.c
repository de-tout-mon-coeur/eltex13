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
    struct mq_attr attr;
    attr.mq_flags = 0;
    attr.mq_maxmsg = 10;
    attr.mq_msgsize = MAX_MSG;
    attr.mq_curmsgs = 0;
    const char *msg = "Hi!";

    mqd_t q_server = mq_open(SERVER_QUEUE, O_CREAT | O_WRONLY, 0666, &attr);
    if (q_server == (mqd_t) - 1) 
    { 
        perror("mq_open server"); 
        exit(1); 
    }

    mqd_t q_client = mq_open(CLIENT_QUEUE, O_CREAT | O_RDONLY, 0666, &attr);
    if (q_client == (mqd_t) - 1) 
    { 
        perror("mq_open client"); 
        mq_unlink(SERVER_QUEUE); 
        exit(1); 
    }

    if (mq_send(q_server, msg, strlen(msg) + 1, 0) == -1) 
    {
        perror("mq_send"); 
        exit(1);
    }
    printf("Server: sent \"%s\"\n", msg);

    char buf[MAX_MSG];
    if (mq_receive(q_client, buf, sizeof(buf), NULL) == -1) 
    {
        perror("mq_receive"); 
        exit(1);
    }
    printf("Server: got \"%s\"\n", buf);

    mq_close(q_server);
    mq_close(q_client);
    mq_unlink(SERVER_QUEUE);
    mq_unlink(CLIENT_QUEUE);
    return 0;
}
