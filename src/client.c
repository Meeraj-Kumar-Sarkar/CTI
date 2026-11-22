#include "client.h"
#include "net.h"
#include "colors.h"
#include "commands.h"
#include "history.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    net_socket_t sock;
    FILE *history_fp;
    net_mutex_t io_mutex;
    volatile int running;
} ClientState;

static void print_prompt(void)
{
    printf(BLUE "You > " RESET);
    fflush(stdout);
}

static NET_THREAD_RET recv_thread(void *arg)
{
    ClientState *st = (ClientState *)arg;
    NetLineReader reader;
    net_reader_init(&reader, st->sock);

    char line[1024];
    while (st->running)
    {
        int len = net_recv_line(&reader, line, sizeof(line));
        if (len < 0)
        {
            if (st->running)
            {
                st->running = 0;
                net_mutex_lock(&st->io_mutex);
                printf("\r\033[K" RED "* Disconnected from server. Press Enter to exit.\n" RESET);
                fflush(stdout);
                net_mutex_unlock(&st->io_mutex);
            }
            break;
        }

        if (len == 0)
        {
            continue;
        }

        net_mutex_lock(&st->io_mutex);
        printf("\r\033[K");
        if (line[0] == '*')
        {
            printf(YELLOW "%s\n" RESET, line);
        }
        else if (strstr(line, "[PM ") != NULL)
        {
            printf(MAGENTA "%s\n" RESET, line);
        }
        else
        {
            printf(CYAN "%s\n" RESET, line);
        }

        saveHistoryLine(st->history_fp, line);
        print_prompt();
        net_mutex_unlock(&st->io_mutex);
    }

    NET_THREAD_RETURN;
}

static int run_client_session(net_socket_t sock, const char *target_label, const char *username)
{
    char nick_cmd[128];
    snprintf(nick_cmd, sizeof(nick_cmd), "NICK %s", username);
    if (net_send_line(sock, nick_cmd) != 0)
    {
        fprintf(stderr, RED "Failed to send handshake to server.\n" RESET);
        net_close(sock);
        net_cleanup();
        return 1;
    }

    ClientState st;
    st.sock = sock;
    st.history_fp = initializeHistory();
    st.running = 1;
    net_mutex_init(&st.io_mutex);

    banner();
    printf(GREEN "Connected to %s as %s\n\n" RESET, target_label, username);

    net_thread_t rthread;
    if (net_thread_create(&rthread, recv_thread, &st) != 0)
    {
        fprintf(stderr, RED "Failed to start receiver thread.\n" RESET);
        if (st.history_fp != NULL)
        {
            fclose(st.history_fp);
        }
        net_mutex_destroy(&st.io_mutex);
        net_close(sock);
        net_cleanup();
        return 1;
    }

    char message[512];
    while (st.running)
    {
        net_mutex_lock(&st.io_mutex);
        print_prompt();
        net_mutex_unlock(&st.io_mutex);

        if (fgets(message, sizeof(message), stdin) == NULL)
        {
            break;
        }

        if (!st.running)
        {
            break;
        }

        message[strcspn(message, "\r\n")] = '\0';
        if (message[0] == '\0')
        {
            continue;
        }

        if (strcmp(message, "/help") == 0)
        {
            net_mutex_lock(&st.io_mutex);
            helpCommand();
            net_mutex_unlock(&st.io_mutex);
            continue;
        }

        if (strcmp(message, "/clear") == 0)
        {
            net_mutex_lock(&st.io_mutex);
            banner();
            printf(GREEN "Connected to %s\n\n" RESET, target_label);
            net_mutex_unlock(&st.io_mutex);
            continue;
        }

        if (strcmp(message, "/history") == 0)
        {
            net_mutex_lock(&st.io_mutex);
            showHistory(&st.history_fp);
            net_mutex_unlock(&st.io_mutex);
            continue;
        }

        if (strcmp(message, "/about") == 0)
        {
            net_mutex_lock(&st.io_mutex);
            aboutCommand();
            net_mutex_unlock(&st.io_mutex);
            continue;
        }

        if (strcmp(message, "/time") == 0)
        {
            net_mutex_lock(&st.io_mutex);
            timeCommand();
            net_mutex_unlock(&st.io_mutex);
            continue;
        }

        if (strcmp(message, "/exit") == 0)
        {
            net_send_line(st.sock, "/exit");
            break;
        }

        if (strcmp(message, "/list") == 0 ||
            strncmp(message, "/rename ", 8) == 0 ||
            strncmp(message, "/msg ", 5) == 0)
        {
            if (net_send_line(st.sock, message) != 0)
            {
                break;
            }
            continue;
        }

        if (net_send_line(st.sock, message) != 0)
        {
            break;
        }

        time_t raw;
        time(&raw);
        struct tm *local = localtime(&raw);

        net_mutex_lock(&st.io_mutex);
        printf(GREEN "[%02d:%02d]" RESET " You : %s\n",
               local->tm_hour,
               local->tm_min,
               message);
        saveHistory(st.history_fp, local->tm_hour, local->tm_min, message);
        net_mutex_unlock(&st.io_mutex);
    }

    st.running = 0;
    net_shutdown_rdwr(st.sock);
    net_thread_join(rthread);
    net_close(st.sock);

    if (st.history_fp != NULL)
    {
        fclose(st.history_fp);
    }

    net_mutex_destroy(&st.io_mutex);
    net_cleanup();
    return 0;
}

int runClient(const char *host, int port, const char *username)
{
    if (net_init() != 0)
    {
        fprintf(stderr, RED "Failed to initialize networking.\n" RESET);
        return 1;
    }

    printf(YELLOW "Connecting to %s:%d as %s...\n" RESET, host, port, username);
    net_socket_t sock = net_connect(host, port);
    if (sock == NET_INVALID_SOCKET)
    {
        fprintf(stderr, RED "Could not connect to %s:%d.\n" RESET, host, port);
        fprintf(stderr, "Make sure the server is running and reachable over the network.\n");
        net_cleanup();
        return 1;
    }

    char label[300];
    snprintf(label, sizeof(label), "%s:%d (TCP)", host, port);
    return run_client_session(sock, label, username);
}

int runBtClient(const char *bt_mac, int channel, const char *username)
{
    if (!net_bt_supported())
    {
        fprintf(stderr, RED "Bluetooth Classic RFCOMM is not enabled in this build.\n" RESET);
        fprintf(stderr, "On Linux, install libbluetooth-dev and compile with: make BLUETOOTH=1\n");
        return 1;
    }

    if (net_init() != 0)
    {
        fprintf(stderr, RED "Failed to initialize networking.\n" RESET);
        return 1;
    }

    printf(YELLOW "Connecting via Bluetooth RFCOMM to %s (channel %d) as %s...\n" RESET,
           bt_mac, channel, username);
    net_socket_t sock = net_bt_connect(bt_mac, channel);
    if (sock == NET_INVALID_SOCKET)
    {
        fprintf(stderr, RED "Could not connect to Bluetooth device %s on channel %d.\n" RESET,
                bt_mac, channel);
        fprintf(stderr, "Check that:\n");
        fprintf(stderr, "  1. Bluetooth is turned ON on both computers.\n");
        fprintf(stderr, "  2. Both computers are paired in OS Bluetooth settings.\n");
        fprintf(stderr, "  3. The server is running and the RFCOMM channel matches.\n");
        net_cleanup();
        return 1;
    }

    char label[128];
    snprintf(label, sizeof(label), "%s ch:%d (Bluetooth RFCOMM)", bt_mac, channel);
    return run_client_session(sock, label, username);
}
