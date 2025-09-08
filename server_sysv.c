#include <stdio.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <string.h>

#define MAX 10

struct mesg_buffer 
{
    long mesg_type;
    char mesg_text[100];
} message;

int main()
{
    key_t key;
    int msgid;

    key = ftok("sample", 65);

    msgid = msgget(key, 0666 | IPC_CREAT);

    message.mesg_type = 1;
    strcpy(message.mesg_text, "Hi!");
    msgsnd(msgid, &message, sizeof(message), 0);
    printf("Server: sent \"%s\"\n", message.mesg_text);

    msgrcv(msgid, &message, sizeof(message.mesg_text), 2, 0);
    printf("Server: got \"%s\"\n", message.mesg_text);

    msgctl(msgid, IPC_RMID, NULL);

    return 0;
}