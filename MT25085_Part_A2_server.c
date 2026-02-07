#include "MT25085_Part_A_common.h"

Stats __global_stats = {0};

void *server_thread_function(void *args)
{
    Server_Thread_Argument *__thread_arg = (Server_Thread_Argument *)args;
    int __client_fd = __thread_arg->__client_fd;
    int __thread_id = __thread_arg->__thread_id;
    size_t __message_size = __thread_arg->__message_size;

    printf("[*] Server Thread %d --> Handling client connection (FD : %d)\n", __thread_id, __client_fd);

    size_t __buffer_size = __message_size + sizeof(size_t) + 1024;
    char *__send_buffer = NULL;
    char *__received_buffer = NULL;

    if (posix_memalign((void **)&__send_buffer, sysconf(_SC_PAGESIZE), __buffer_size) != 0 || posix_memalign((void **)&__received_buffer, sysconf(_SC_PAGESIZE), __buffer_size) != 0)
    {
        perror("[!] Failed to allocate memory for buffers!");
        close(__client_fd);
        free(__thread_arg);
        return NULL;
    }

    Message *__message = create_message(__message_size);

    if (!__message)
    {
        perror("[!] Failed to create message structure!");
        free(__send_buffer);
        free(__received_buffer);
        close(__client_fd);
        free(__thread_arg);
        return NULL;
    }

    size_t __serialized_size = serialize_message(__send_buffer, __buffer_size, __message);

    printf("[*] Server Thread %d --> Serialized message size: %zu bytes\n", __thread_id, __serialized_size);

    struct iovec __iov;
    __iov.iov_base = __send_buffer;
    __iov.iov_len = __serialized_size;

    struct msghdr __message_hdr = {0};
    __message_hdr.msg_iov = &__iov;
    __message_hdr.msg_iovlen = 1;

    while (__running_flag)
    {
        ssize_t __received = recv(__client_fd, __send_buffer, __serialized_size, 0);

        if (__received <= 0)
        {
            if (__received < 0 && errno != EINTR)
                perror("[!] Error receiving data from client!");
            break;
        }

        atomic_fetch_add(&__global_stats.__bytes_received, __received);
        atomic_fetch_add(&__global_stats.__messages_received, 1);

        ssize_t __sent = sendmsg(__client_fd, &__message_hdr, 0);

        if (__sent < 0)
        {
            if (errno != EINTR && errno != EPIPE)
                perror("[!] Error sending data to client!");

            break;
        }

        atomic_fetch_add(&__global_stats.__bytes_sent, __sent);
        atomic_fetch_add(&__global_stats.__messages_sent, 1);
    }

    printf("[*] Server Thread %d --> Closing client connection (FD : %d)\n", __thread_id, __client_fd);

    free_message(__message);
    free(__send_buffer);
    free(__received_buffer);
    close(__client_fd);
    free(__thread_arg);

    return NULL;
}

int main(int argc, char *argv[])
{
    int __port = PORT;
    size_t __message_size = MESSAGE_SIZE;

    if (argc > 1)
        __port = atoi(argv[1]);
    if (argc > 2)
        __message_size = atoi(argv[2]);

    printf("[*] One-Copy Server -->\n");
    printf("--> Port         : %d\n", __port);
    printf("--> Message Size : %zu bytes\n", __message_size);
    printf("==> One copy occurs : \n");
    printf("    1. Direct kernel-to-kernel transfer using sendmsg/recvmsg\n");

    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    signal(SIGPIPE, signal_handler);

    int __server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (__server_fd < 0)
    {
        perror("[!] Failed to create socket!");
        return EXIT_FAILURE;
    }

    set_socket_options(__server_fd);

    struct timeval __time_val;

    __time_val.tv_sec = 1;
    __time_val.tv_usec = 0;

    int __result = setsockopt(__server_fd, SOL_SOCKET, SO_RCVTIMEO, &__time_val, sizeof(__time_val));

    if (__result < 0)
    {
        perror("[!] Failed to set socket receive timeout!");
        close(__server_fd);
        return EXIT_FAILURE;
    }

    struct sockaddr_in __server_address = {0};
    __server_address.sin_family = AF_INET;
    __server_address.sin_addr.s_addr = INADDR_ANY;
    __server_address.sin_port = htons(__port);

    int __bind_result = bind(__server_fd, (struct sockaddr *)&__server_address, sizeof(__server_address));

    if (__bind_result < 0)
    {
        perror("[!] Failed to bind socket!");
        close(__server_fd);
        exit(EXIT_FAILURE);
    }

    if (listen(__server_fd, BACKLOG) < 0)
    {
        perror("[!] Failed to listen on socket!");
        close(__server_fd);
        exit(EXIT_FAILURE);
    }

    printf("[*] Server is listening on port %d -\n", __port);
    clock_gettime(CLOCK_MONOTONIC, &__global_stats.__start_time);

    int __thread_count = 0;

    while (__running_flag)
    {
        struct sockaddr_in __client_address;
        socklen_t __client_address_length = sizeof(__client_address);

        int __client_fd = accept(__server_fd, (struct sockaddr *)&__client_address, &__client_address_length);

        if (__client_fd < 0)
        {
            if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)
            {
                if (!__running_flag)
                {
                    printf("\n[*] Server is shutting down!\n");
                    break;
                }
                continue;
            }
            else
                perror("[!] Failed to accept client connection!");

            continue;
        }

        printf("[*] Accepted connection from client %s:%d (FD : %d)\n", inet_ntoa(__client_address.sin_addr), ntohs(__client_address.sin_port), __client_fd);

        set_socket_options(__client_fd);

        Server_Thread_Argument *__thread_arg = (Server_Thread_Argument *)malloc(sizeof(Server_Thread_Argument));

        if (!__thread_arg)
        {
            fprintf(stderr, "\n[!] Memory allocation failed for thread argument!\n");
            close(__client_fd);
            continue;
        }

        __thread_arg->__client_fd = __client_fd;
        __thread_arg->__thread_id = ++__thread_count;
        __thread_arg->__message_size = __message_size;
        __thread_arg->__stats = &__global_stats;

        pthread_t __thread_id;

        if (pthread_create(&__thread_id, NULL, server_thread_function, __thread_arg) != 0)
        {
            perror("[!] Failed to create thread for client connection!");
            free(__thread_arg);
            close(__client_fd);
            continue;
        }

        pthread_detach(__thread_id);
    }

    clock_gettime(CLOCK_MONOTONIC, &__global_stats.__end_time);

    print_statistics(&__global_stats, "One-Copy Server Statistics");

    close(__server_fd);
    printf("[*] Server has shut down completely!\n");

    return 0;
}
