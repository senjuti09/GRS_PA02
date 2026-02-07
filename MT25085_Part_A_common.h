#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>
#include <errno.h>
#include <sys/time.h>
#include <signal.h>
#include <stdatomic.h>
#include <sys/types.h>
#include <netinet/tcp.h>
#include <linux/errqueue.h>

#define PORT 8888
#define MESSAGE_SIZE 1024
#define NUM_THREADS 4
#define TIMEOUT 10
#define BACKLOG 128
#define NUM_STRING_FIELDS 8
#define FIELD_SIZE_RATIO 8

typedef struct
{
    char *__field_1;
    char *__field_2;
    char *__field_3;
    char *__field_4;
    char *__field_5;
    char *__field_6;
    char *__field_7;
    char *__field_8;

    size_t __field_size;

} Message;

typedef struct
{
    atomic_ullong __bytes_sent;
    atomic_ullong __bytes_received;
    atomic_ullong __messages_sent;
    atomic_ullong __messages_received;

    struct timespec __start_time;
    struct timespec __end_time;

} Stats;

typedef struct
{
    int __thread_id;
    int __port;
    int __duration;
    int __verbose;

    char *__server_ip;
    char *__user_text;
    size_t __message_size;
    Stats *__stats;
} Client_Thread_Argument;

typedef struct
{
    int __client_fd;
    int __thread_id;

    size_t __message_size;
    Stats *__stats;
} Server_Thread_Argument;

Message *create_message(size_t size);
Message *create_message_with_text(const char *text, size_t size);
Message *deserialize_message(char *buffer, size_t buffer_size);

void free_message(Message *message);
void print_message(Message *message, const char *prefix);
void print_statistics(Stats *stats, const char *label);
void set_socket_options(int socket_fd);
void signal_handler(int signal_no);

size_t serialize_message(char *buffer, size_t buffer_size, Message *message);

double get_time_difference(struct timespec start_time, struct timespec end_time);

extern volatile sig_atomic_t __running_flag;

#endif /* COMMON_H */