#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <unistd.h>
#include <signal.h>

#define MAX_TEXT 100
#define MAX_NAME 32
#define MAX_CLIENTS 50

struct msgbuf 
{
    long mtype;
    pid_t sender;
    char name[MAX_NAME];
    char mtext[MAX_TEXT];
};

struct Client 
{
    pid_t pid;
    char name[MAX_NAME];
};

int msqid;
struct Client clients[MAX_CLIENTS];
int client_count = 0;

void cleanup(int signo) 
{
    msgctl(msqid, IPC_RMID, NULL);
    printf("\nServer stopped, queue removed.\n");
    exit(0);
}

void add_client(pid_t pid, const char *name) 
{
    for (int i = 0; i < client_count; i++) 
    {
        if (clients[i].pid == pid) return;
    }
    if (client_count < MAX_CLIENTS) 
    {
        clients[client_count].pid = pid;
        strncpy(clients[client_count].name, name, MAX_NAME);
        client_count++;
    }
}

void remove_client(pid_t pid) 
{
    for (int i = 0; i < client_count; i++) 
    {
        if (clients[i].pid == pid) 
        {
            for (int j = i; j < client_count - 1; j++) 
            {
                clients[j] = clients[j + 1];
            }
            client_count--;
            return;
        }
    }
}

int main() 
{
    key_t key = ftok("chat.key", 99);
    msqid = msgget(key, IPC_CREAT | 0666);
    if (msqid < 0) 
    {
        perror("msgget");
        exit(1);
    }

    signal(SIGINT, cleanup);

    printf("Server started. Waiting for clients...\n");

    struct msgbuf msg;
    while (1) 
    {
        if (msgrcv(msqid, &msg, sizeof(msg) - sizeof(long), 1, 0) < 0) 
        {
            perror("msgrcv");
            exit(1);
        }

        if (strcmp(msg.mtext, "JOIN") == 0) 
        {
            printf("Server: %s joined (pid=%d)\n", msg.name, msg.sender);

            for (int i = 0; i < client_count; i++) 
            {
                struct msgbuf existing;
                existing.mtype = msg.sender;
                existing.sender = clients[i].pid;
                strncpy(existing.name, clients[i].name, MAX_NAME);
                strcpy(existing.mtext, "JOIN");
                msgsnd(msqid, &existing, sizeof(existing) - sizeof(long), 0);
            }

            add_client(msg.sender, msg.name);
        } 
        else if (strcmp(msg.mtext, "LEAVE") == 0) 
        {
            printf("Server: %s left (pid=%d)\n", msg.name, msg.sender);
            remove_client(msg.sender);
        } 
        else 
        {
            printf("Server: [%s]: %s\n", msg.name, msg.mtext);
        }

        for (int i = 0; i < client_count; i++) {
            struct msgbuf out = msg;
            out.mtype = clients[i].pid;
            msgsnd(msqid, &out, sizeof(out) - sizeof(long), 0);
        }
    }
}
