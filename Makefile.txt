all:
	gcc client_posix.c -o client_posix
	gcc server_posix.c -o server_posix

	gcc client_sysv.c -o client_sysv
	gcc server_sysv.c -o server_sysv

	gcc client_chat.c -o client_chat -lncurses -lpthread
	gcc server_chat.c -o server_chat
	touch chat.key
