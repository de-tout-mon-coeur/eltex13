#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <unistd.h>
#include <pthread.h>
#include <ncurses.h>

#define MAX_TEXT 100
#define MAX_NAME 32
#define MAX_USERS 20

struct msgbuf 
{
    long mtype;
    pid_t sender;
    char name[MAX_NAME];
    char mtext[MAX_TEXT];
};

int msqid;
pid_t myid;
char myname[MAX_NAME];

WINDOW *chatbox, *chatlog;
WINDOW *userbox, *userlist;
WINDOW *inputbox, *inputline;

char users[MAX_USERS][MAX_NAME];
int user_count = 0;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

void draw_users() 
{
    werase(userlist);
    pthread_mutex_lock(&lock);
    for (int i = 0; i < user_count; i++) 
    {
        mvwprintw(userlist, i, 0, "%s", users[i]);
    }
    pthread_mutex_unlock(&lock);
    wrefresh(userlist);
}

void add_user(const char *name) 
{
    pthread_mutex_lock(&lock);
    for (int i = 0; i < user_count; i++) 
    {
        if (strcmp(users[i], name) == 0) 
        {
            pthread_mutex_unlock(&lock);
            return;
        }
    }
    if (user_count < MAX_USERS) 
    {
        strncpy(users[user_count++], name, MAX_NAME);
    }
    pthread_mutex_unlock(&lock);
    draw_users();
}

void remove_user(const char *name) 
{
    pthread_mutex_lock(&lock);
    for (int i = 0; i < user_count; i++) 
    {
        if (strcmp(users[i], name) == 0) 
        {
            for (int j = i; j < user_count - 1; j++) 
            {
                strcpy(users[j], users[j + 1]);
            }
            user_count--;
            break;
        }
    }
    pthread_mutex_unlock(&lock);
    draw_users();
}

void *receiver(void *arg) 
{
    struct msgbuf msg;
    while (1) {
        if (msgrcv(msqid, &msg, sizeof(msg) - sizeof(long), myid, 0) < 0) 
        {
            endwin();
            perror("msgrcv");
            exit(1);
        }

        if (strcmp(msg.mtext, "JOIN") == 0) 
        {
            add_user(msg.name);
            wprintw(chatlog, "[system]: %s joined\n", msg.name);
        } 
        else if (strcmp(msg.mtext, "LEAVE") == 0) {
            remove_user(msg.name);
            wprintw(chatlog, "[system]: %s left\n", msg.name);
        } 
        else 
        {
            wprintw(chatlog, "[%s]: %s\n", msg.name, msg.mtext);
        }
        wrefresh(chatlog);
    }
    return NULL;
}

int main() 
{
    key_t key = ftok("chat.key", 99);
    msqid = msgget(key, 0666);
    if (msqid < 0) {
        perror("msgget");
        exit(1);
    }

    myid = getpid();
    printf("Enter your name: ");
    fflush(stdout);
    fgets(myname, MAX_NAME, stdin);
    myname[strcspn(myname, "\n")] = 0;

    initscr();
    cbreak();
    noecho();
    curs_set(1);

    int chat_h = LINES - 3;
    int chat_w = COLS * 3 / 4;
    int user_w = COLS - chat_w;

    chatbox = newwin(chat_h, chat_w, 0, 0);
    box(chatbox, 0, 0);
    wrefresh(chatbox);

    userbox = newwin(chat_h, user_w, 0, chat_w);
    box(userbox, 0, 0);
    wrefresh(userbox);

    inputbox = newwin(3, COLS, LINES - 3, 0);
    box(inputbox, 0, 0);
    wrefresh(inputbox);

    chatlog = derwin(chatbox, chat_h - 2, chat_w - 2, 1, 1);
    scrollok(chatlog, TRUE);

    userlist = derwin(userbox, chat_h - 2, user_w - 2, 1, 1);

    inputline = derwin(inputbox, 1, COLS - 4, 1, 2);

    struct msgbuf join;
    join.mtype = 1;
    join.sender = myid;
    strncpy(join.name, myname, MAX_NAME);
    strcpy(join.mtext, "JOIN");
    msgsnd(msqid, &join, sizeof(join) - sizeof(long), 0);

    add_user(myname);

    pthread_t tid;
    pthread_create(&tid, NULL, receiver, NULL);
    pthread_detach(tid);

    struct msgbuf msg;
    msg.mtype = 1;
    msg.sender = myid;
    strncpy(msg.name, myname, MAX_NAME);

    char input[MAX_TEXT];
    while (1) 
    {
        werase(inputline);
        wmove(inputline, 0, 0);
        wrefresh(inputline);

        echo();
        wgetnstr(inputline, input, MAX_TEXT);
        noecho();

        if (strcmp(input, "/quit") == 0) 
        {
            struct msgbuf leave;
            leave.mtype = 1;
            leave.sender = myid;
            strncpy(leave.name, myname, MAX_NAME);
            strcpy(leave.mtext, "LEAVE");
            msgsnd(msqid, &leave, sizeof(leave) - sizeof(long), 0);
            break;
        }

        strncpy(msg.mtext, input, MAX_TEXT);
        msgsnd(msqid, &msg, sizeof(msg) - sizeof(long), 0);
    }

    endwin();
    return 0;
}
