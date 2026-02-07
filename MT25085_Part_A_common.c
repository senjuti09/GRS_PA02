#include "MT25085_Part_A_common.h"

volatile sig_atomic_t __running_flag = 1;

Message *create_message(size_t size)
{
    Message *message = (Message *)malloc(sizeof(Message));

    if (!message)
    {
        perror("[!] Failed to allocate memory for message structure!");

        return NULL;
    }

    message->__field_size = size / NUM_STRING_FIELDS;

    if (message->__field_size == 0)
        message->__field_size = 1;

    message->__field_1 = (char *)malloc(message->__field_size);
    message->__field_2 = (char *)malloc(message->__field_size);
    message->__field_3 = (char *)malloc(message->__field_size);
    message->__field_4 = (char *)malloc(message->__field_size);
    message->__field_5 = (char *)malloc(message->__field_size);
    message->__field_6 = (char *)malloc(message->__field_size);
    message->__field_7 = (char *)malloc(message->__field_size);
    message->__field_8 = (char *)malloc(message->__field_size);

    if (!message->__field_1 || !message->__field_2 || !message->__field_3 || !message->__field_4 || !message->__field_5 || !message->__field_6 || !message->__field_7 || !message->__field_8)
    {
        perror("[!] Failed to allocate memory for message fields!");

        free_message(message);

        return NULL;
    }

    memset(message->__field_1, 'A', message->__field_size);
    memset(message->__field_2, 'B', message->__field_size);
    memset(message->__field_3, 'C', message->__field_size);
    memset(message->__field_4, 'D', message->__field_size);
    memset(message->__field_5, 'E', message->__field_size);
    memset(message->__field_6, 'F', message->__field_size);
    memset(message->__field_7, 'G', message->__field_size);
    memset(message->__field_8, 'H', message->__field_size);

    return message;
}

Message *create_message_with_text(const char *text, size_t size)
{
    Message *message = (Message *)malloc(sizeof(Message));

    if (!message)
    {
        perror("[!] Failed to allocate memory for message structure!");

        return NULL;
    }

    message->__field_size = size / NUM_STRING_FIELDS;

    if (message->__field_size == 0)
        message->__field_size = 1;

    message->__field_1 = (char *)malloc(message->__field_size);
    message->__field_2 = (char *)malloc(message->__field_size);
    message->__field_3 = (char *)malloc(message->__field_size);
    message->__field_4 = (char *)malloc(message->__field_size);
    message->__field_5 = (char *)malloc(message->__field_size);
    message->__field_6 = (char *)malloc(message->__field_size);
    message->__field_7 = (char *)malloc(message->__field_size);
    message->__field_8 = (char *)malloc(message->__field_size);

    if (!message->__field_1 || !message->__field_2 || !message->__field_3 || !message->__field_4 || !message->__field_5 || !message->__field_6 || !message->__field_7 || !message->__field_8)
    {
        perror("[!] Failed to allocate memory for message fields!");

        free_message(message);

        return NULL;
    }

    size_t text_field_length = strlen(text);

    char *fields[] = {
        message->__field_1, message->__field_2,
        message->__field_3, message->__field_4,
        message->__field_5, message->__field_6,
        message->__field_7, message->__field_8};

    for (int i = 0; i < NUM_STRING_FIELDS; ++i)
        for (size_t j = 0; j < message->__field_size; ++j)
            fields[i][j] = text[j % text_field_length];

    return message;
}

Message *deserialize_message(char *buffer, size_t buffer_size)
{
    size_t offset = 0;
    size_t field_size;

    if (buffer_size < sizeof(size_t))
    {
        perror("[!] Buffer too small to contain message size!");

        return NULL;
    }

    memcpy(&field_size, buffer + offset, sizeof(size_t));
    offset += sizeof(size_t);

    Message *message = (Message *)malloc(sizeof(Message));

    if (!message)
    {
        perror("[!] Failed to allocate memory for message structure!");

        return NULL;
    }

    message->__field_size = field_size;

    message->__field_1 = (char *)malloc(message->__field_size);
    message->__field_2 = (char *)malloc(message->__field_size);
    message->__field_3 = (char *)malloc(message->__field_size);
    message->__field_4 = (char *)malloc(message->__field_size);
    message->__field_5 = (char *)malloc(message->__field_size);
    message->__field_6 = (char *)malloc(message->__field_size);
    message->__field_7 = (char *)malloc(message->__field_size);
    message->__field_8 = (char *)malloc(message->__field_size);

    if (!message->__field_1 || !message->__field_2 || !message->__field_3 || !message->__field_4 || !message->__field_5 || !message->__field_6 || !message->__field_7 || !message->__field_8)
    {
        perror("[!] Failed to allocate memory for message fields!");

        free_message(message);

        return NULL;
    }

    if (offset + field_size <= buffer_size)
    {
        memcpy(message->__field_1, buffer + offset, field_size);
        offset += field_size;
    }
    if (offset + field_size <= buffer_size)
    {
        memcpy(message->__field_2, buffer + offset, field_size);
        offset += field_size;
    }
    if (offset + field_size <= buffer_size)
    {
        memcpy(message->__field_3, buffer + offset, field_size);
        offset += field_size;
    }
    if (offset + field_size <= buffer_size)
    {
        memcpy(message->__field_4, buffer + offset, field_size);
        offset += field_size;
    }
    if (offset + field_size <= buffer_size)
    {
        memcpy(message->__field_5, buffer + offset, field_size);
        offset += field_size;
    }
    if (offset + field_size <= buffer_size)
    {
        memcpy(message->__field_6, buffer + offset, field_size);
        offset += field_size;
    }
    if (offset + field_size <= buffer_size)
    {
        memcpy(message->__field_7, buffer + offset, field_size);
        offset += field_size;
    }
    if (offset + field_size <= buffer_size)
    {
        memcpy(message->__field_8, buffer + offset, field_size);
        offset += field_size;
    }

    return message;
}

void free_message(Message *message)
{
    if (message)
    {
        free(message->__field_1);
        free(message->__field_2);
        free(message->__field_3);
        free(message->__field_4);
        free(message->__field_5);
        free(message->__field_6);
        free(message->__field_7);
        free(message->__field_8);

        free(message);
    }
}

void print_message(Message *message, const char *prefix)
{
    if (!message)
        return;

    size_t display_length = message->__field_size < 50 ? message->__field_size : 50;

    printf("%s Message (field_size = %zu) : \n", prefix, message->__field_size);
    printf("--> Field 1 : ");
    for (size_t i = 0; i < display_length; ++i)
        printf("%c", message->__field_1[i]);

    if (message->__field_size > 50)
        printf("___");

    printf("\n");

    printf("--> Field 2 : ");
    for (size_t i = 0; i < display_length; ++i)
        printf("%c", message->__field_2[i]);
    if (message->__field_size > 50)
        printf("___");
    printf("\n");

    printf("--> Field 3 : ");
    for (size_t i = 0; i < display_length; ++i)
        printf("%c", message->__field_3[i]);
    if (message->__field_size > 50)
        printf("___");
    printf("\n");

    printf("--> Field 4 : ");
    for (size_t i = 0; i < display_length; ++i)
        printf("%c", message->__field_4[i]);
    if (message->__field_size > 50)
        printf("___");
    printf("\n");

    printf("--> Field 5, 6, 7, 8 are similar and not displayed for brevity.\n");
}

void print_statistics(Stats *stats, const char *label)
{
    double duration = get_time_difference(stats->__start_time, stats->__end_time);

    unsigned long long __bytes_sent = atomic_load(&stats->__bytes_sent);
    unsigned long long __bytes_received = atomic_load(&stats->__bytes_received);
    unsigned long long __messages_sent = atomic_load(&stats->__messages_sent);
    unsigned long long __messages_received = atomic_load(&stats->__messages_received);

    double __throughput_sent = (__bytes_sent * 8.0) / (duration * 1e9);
    double __throughput_received = (__bytes_received * 8.0) / (duration * 1e9);

    printf("\n[%s] Statistics:\n", label);
    printf("--> Total Duration          : %.3f seconds\n", duration);
    printf("--> Total Bytes Sent        : %llu bytes\n", __bytes_sent);
    printf("--> Total Bytes Received    : %llu bytes\n", __bytes_received);
    printf("--> Total Messages Sent     : %llu\n", __messages_sent);
    printf("--> Total Messages Received : %llu\n", __messages_received);
    printf("--> Throughput (Sent)       : %.2f Gbps\n", __throughput_sent);
    printf("--> Throughput (Received)   : %.2f Gbps\n", __throughput_received);

    if (__messages_sent > 0)
        printf("--> Average Latency         : %.2f microseconds\n", (duration * 1e6) / __messages_sent);
}

void set_socket_options(int socket_fd)
{
    int option_socket = 1;

    if (setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR, &option_socket, sizeof(option_socket)) < 0)
        perror("[!] Failed to set SO_REUSEADDR socket option!");

#ifdef SO_REUSEPORT
    if (setsockopt(socket_fd, SOL_SOCKET, SO_REUSEPORT, &option_socket, sizeof(option_socket)) < 0)
        perror("[!] Failed to set SO_REUSEPORT socket option!");
#endif

    int buffer_size = 1024 * 1024;

    if (setsockopt(socket_fd, SOL_SOCKET, SO_SNDBUF, &buffer_size, sizeof(buffer_size)) < 0)
        perror("[!] Failed to set SO_SNDBUF socket option!");

    if (setsockopt(socket_fd, SOL_SOCKET, SO_RCVBUF, &buffer_size, sizeof(buffer_size)) < 0)
        perror("[!] Failed to set SO_RCVBUF socket option!");

    if (setsockopt(socket_fd, IPPROTO_TCP, TCP_NODELAY, &option_socket, sizeof(option_socket)) < 0)
        perror("[!] Failed to set TCP_NODELAY socket option!");
}

void signal_handler(int signal_no)
{
    if (signal_no == SIGINT || signal_no == SIGTERM)
        __running_flag = 0;
}

size_t serialize_message(char *buffer, size_t buffer_size, Message *message)
{
    size_t offset = 0;
    size_t field_size = message->__field_size;

    if (offset + sizeof(size_t) <= buffer_size)
    {
        memcpy(buffer + offset, &field_size, sizeof(size_t));
        offset += sizeof(size_t);
    }

    if (offset + field_size <= buffer_size)
    {
        memcpy(buffer + offset, message->__field_1, field_size);
        offset += field_size;
    }
    if (offset + field_size <= buffer_size)
    {
        memcpy(buffer + offset, message->__field_2, field_size);
        offset += field_size;
    }
    if (offset + field_size <= buffer_size)
    {
        memcpy(buffer + offset, message->__field_3, field_size);
        offset += field_size;
    }
    if (offset + field_size <= buffer_size)
    {
        memcpy(buffer + offset, message->__field_4, field_size);
        offset += field_size;
    }
    if (offset + field_size <= buffer_size)
    {
        memcpy(buffer + offset, message->__field_5, field_size);
        offset += field_size;
    }
    if (offset + field_size <= buffer_size)
    {
        memcpy(buffer + offset, message->__field_6, field_size);
        offset += field_size;
    }
    if (offset + field_size <= buffer_size)
    {
        memcpy(buffer + offset, message->__field_7, field_size);
        offset += field_size;
    }
    if (offset + field_size <= buffer_size)
    {
        memcpy(buffer + offset, message->__field_8, field_size);
        offset += field_size;
    }

    return offset;
}

double get_time_difference(struct timespec start_time, struct timespec end_time)
{
    double start_in_seconds = start_time.tv_sec + start_time.tv_nsec / 1e9;
    double end_in_seconds = end_time.tv_sec + end_time.tv_nsec / 1e9;

    return end_in_seconds - start_in_seconds;
}
