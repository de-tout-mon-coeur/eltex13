#include <stdio.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <string.h>

struct mesg_buffer {
    long mesg_type;
    char mesg_text[100];
} message;

int main()
{
    key_t key;
    int msgid;

    key = ftok("sample", 65);

    msgid = msgget(key, 0666 | IPC_CREAT);

    msgrcv(msgid, &message, sizeof(message), 1, 0);
    printf("Client: got \"%s\"\n", message.mesg_text);

    message.mesg_type = 2;
    strcpy(message.mesg_text, "Hello!");
    msgsnd(msgid, &message, sizeof(message.mesg_text), 0);
    printf("Client: sent \"%s\"\n", message.mesg_text);

    return 0;
}