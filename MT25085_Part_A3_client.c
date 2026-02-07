#include "MT25085_Part_A_common.h"

Stats __global_stats = {0};

int process_zerocopy_notifications(int __socket_fd)
{
    int __count = 0;
    char __control[100];
    struct msghdr __msg = {0};
    struct iovec __iov = {0};

    __msg.msg_control = __control;
    __msg.msg_controllen = sizeof(__control);
    __msg.msg_iov = &__iov;
    __msg.msg_iovlen = 1;

    while (1)
    {
        ssize_t __ret = recvmsg(__socket_fd, &__msg, MSG_ERRQUEUE | MSG_DONTWAIT);
        if (__ret < 0)
        {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
                break;
            if (errno != EINTR)
                perror("[!] recvmsg MSG_ERRQUEUE failed");
            break;
        }

        struct cmsghdr *__cm;
        for (__cm = CMSG_FIRSTHDR(&__msg); __cm; __cm = CMSG_NXTHDR(&__msg, __cm))
        {
            if (__cm->cmsg_level == SOL_IP && __cm->cmsg_type == IP_RECVERR)
            {
                struct sock_extended_err *__serr;
                __serr = (struct sock_extended_err *)CMSG_DATA(__cm);

                if (__serr->ee_errno == 0 && __serr->ee_origin == SO_EE_ORIGIN_ZEROCOPY)
                    __count++;
            }
        }
    }

    return __count;
}

void *client_thread_function(void *args)
{
    Client_Thread_Argument *__thread_args = (Client_Thread_Argument *)args;
    int __thread_id = __thread_args->__thread_id;
    size_t __message_size = __thread_args->__message_size;
    int __duration = __thread_args->__duration;

    printf("[*] Client Thread %d --> Starting - \n", __thread_id);

    int __socket_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (__socket_fd < 0)
    {
        perror("[!] Failed to create socket");
        return NULL;
    }

    set_socket_options(__socket_fd);

    int __zerocopy = 1;
    if (setsockopt(__socket_fd, SOL_SOCKET, SO_ZEROCOPY, &__zerocopy, sizeof(__zerocopy)) < 0)
        perror("[!] Failed to enable SO_ZEROCOPY, continuing anyway");

    struct sockaddr_in __server_address = {0};
    __server_address.sin_family = AF_INET;
    __server_address.sin_port = htons(__thread_args->__port);

    int __inet_pton_result = inet_pton(AF_INET, __thread_args->__server_ip, &__server_address.sin_addr);

    if (__inet_pton_result <= 0)
    {
        perror("[!] Invalid server IP address");
        close(__socket_fd);
        return NULL;
    }

    if (connect(__socket_fd, (struct sockaddr *)&__server_address, sizeof(__server_address)) < 0)
    {
        perror("[!] Failed to connect to server");
        close(__socket_fd);
        return NULL;
    }

    printf("[*] Client Thread %d --> Connected to server at %s:%d\n", __thread_id, __thread_args->__server_ip, __thread_args->__port);

    size_t __buffer_size = __message_size + sizeof(size_t) + 1024;
    char *__send_buffer = NULL;
    char *__receiver_buffer = NULL;

    if (posix_memalign((void **)&__send_buffer, sysconf(_SC_PAGESIZE), __buffer_size) != 0 || posix_memalign((void **)&__receiver_buffer, sysconf(_SC_PAGESIZE), __buffer_size) != 0)
    {
        perror("[!] Memory allocation failed for buffers");
        close(__socket_fd);
        return NULL;
    }

    mlock(__send_buffer, __buffer_size);

    Message *__message = NULL;

    if (__thread_args->__user_text)
    {
        __message = create_message_with_text(__thread_args->__user_text, __message_size);

        if (__message && __thread_args->__verbose && __thread_id == 1)
            print_message(__message, "A3 Client Message Content");
    }
    else
        __message = create_message(__message_size);

    if (!__message)
    {
        perror("[!] Failed to create message");
        munlock(__send_buffer, __buffer_size);
        free(__send_buffer);
        free(__receiver_buffer);
        close(__socket_fd);
        return NULL;
    }

    size_t __serialized_size = serialize_message(__send_buffer, __buffer_size, __message);

    struct iovec __iov;
    __iov.iov_base = __send_buffer;
    __iov.iov_len = __serialized_size;

    struct msghdr __message_hdr = {0};
    __message_hdr.msg_iov = &__iov;
    __message_hdr.msg_iovlen = 1;

    struct timespec __start_time, __current_time;
    clock_gettime(CLOCK_MONOTONIC, &__start_time);

    unsigned long long __local_sent_bytes = 0;
    unsigned long long __local_received_bytes = 0;
    unsigned long long __local_sent_messages = 0;
    unsigned long __pending_sends = 0;

    while (__running_flag)
    {
        clock_gettime(CLOCK_MONOTONIC, &__current_time);
        double __elapsed_time = get_time_difference(__start_time, __current_time);

        if (__elapsed_time >= __duration)
            break;

        ssize_t __bytes_sent = sendmsg(__socket_fd, &__message_hdr, MSG_ZEROCOPY);
        if (__bytes_sent < 0)
        {
            if (errno != EINTR && errno != EPIPE)
                perror("[!] sendmsg failed!");
            break;
        }

        __local_sent_bytes += __bytes_sent;
        __pending_sends++;

        ssize_t __bytes_received = recv(__socket_fd, __receiver_buffer, __buffer_size, 0);
        if (__bytes_received <= 0)
        {
            if (errno != EINTR && errno != EPIPE)
                perror("[!] recv failed!");
            break;
        }

        __local_received_bytes += __bytes_received;
        ++__local_sent_messages;

        if (__pending_sends % 1000 == 0)
        {
            int __completed = process_zerocopy_notifications(__socket_fd);
            if (__completed > 0)
                __pending_sends -= __completed;
        }
    }

    int __wait_iterations = 0;
    int __max_wait = 100;
    while (__pending_sends > 0 && __wait_iterations < __max_wait)
    {
        int __completed = process_zerocopy_notifications(__socket_fd);
        if (__completed > 0)
            __pending_sends -= __completed;
        else
        {
            usleep(10000);
            __wait_iterations++;
        }
    }

    if (__pending_sends > 0 && __wait_iterations >= __max_wait)
        printf("[*] Client Thread %d --> Warning: %lu pending sends timed out (MSG_ZEROCOPY may not be supported)\n", __thread_id, __pending_sends);

    atomic_fetch_add(&__global_stats.__bytes_sent, __local_sent_bytes);
    atomic_fetch_add(&__global_stats.__bytes_received, __local_received_bytes);
    atomic_fetch_add(&__global_stats.__messages_sent, __local_sent_messages);
    atomic_fetch_add(&__global_stats.__messages_received, __local_sent_messages);

    printf("[*] Client Thread %d --> Finished - Sent: %llu bytes, Received: %llu bytes, Messages Sent: %llu\n", __thread_id, __local_sent_bytes, __local_received_bytes, __local_sent_messages);

    free_message(__message);
    munlock(__send_buffer, __buffer_size);
    free(__send_buffer);
    free(__receiver_buffer);
    close(__socket_fd);

    return NULL;
}

int main(int argc, char *argv[])
{
    char *__server_ip = "127.0.0.1";
    int __port = PORT;
    int __num_threads = NUM_THREADS;
    int __duration = TIMEOUT;
    int __verbose = 0;

    char *__user_text = NULL;
    size_t __message_size = MESSAGE_SIZE;

    if (argc > 1)
        __server_ip = argv[1];
    if (argc > 2)
        __port = atoi(argv[2]);
    if (argc > 3)
        __message_size = atoi(argv[3]);
    if (argc > 4)
        __num_threads = atoi(argv[4]);
    if (argc > 5)
        __duration = atoi(argv[5]);
    if (argc > 6)
        __user_text = argv[6];
    if (argc > 7)
        __verbose = atoi(argv[7]);

    printf("[*] Zero-Copy Client --> \n");
    printf("--> Server IP    : %s\n", __server_ip);
    printf("--> Message Size : %zu bytes\n", __message_size);
    printf("--> Duration     : %d seconds\n", __duration);
    printf("--> Threads      : %d\n", __num_threads);
    if (__user_text)
        printf("--> User Text    : %s\n", __user_text);
    if (__verbose)
        printf("--> Verbose Mode : Enabled\n");

    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    signal(SIGPIPE, SIG_IGN);

    clock_gettime(CLOCK_MONOTONIC, &__global_stats.__start_time);

    pthread_t *__threads = (pthread_t *)malloc(sizeof(pthread_t) * __num_threads);
    Client_Thread_Argument *__thread_args = (Client_Thread_Argument *)malloc(sizeof(Client_Thread_Argument) * __num_threads);

    if (!__threads || !__thread_args)
    {
        perror("[!] Memory allocation failed for threads or thread arguments");
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < __num_threads; ++i)
    {
        __thread_args[i].__thread_id = i + 1;
        __thread_args[i].__port = __port;
        __thread_args[i].__duration = __duration;
        __thread_args[i].__verbose = __verbose;
        __thread_args[i].__server_ip = __server_ip;
        __thread_args[i].__user_text = __user_text;
        __thread_args[i].__message_size = __message_size;
        __thread_args[i].__stats = &__global_stats;

        if (pthread_create(&__threads[i], NULL, client_thread_function, &__thread_args[i]) != 0)
        {
            perror("[!] Failed to create thread");
            exit(EXIT_FAILURE);
        }
    }

    for (int i = 0; i < __num_threads; ++i)
        pthread_join(__threads[i], NULL);

    clock_gettime(CLOCK_MONOTONIC, &__global_stats.__end_time);

    print_statistics(&__global_stats, "Zero-Copy Client Statistics");

    free(__threads);
    free(__thread_args);

    return 0;
}
