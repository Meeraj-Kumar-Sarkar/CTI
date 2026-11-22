#include "server.h"
#include "net.h"
#include "colors.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_CLIENTS 64
#define MAX_NAME_LEN 32
#define MAX_MSG_LEN 1024

typedef struct {
    int id;
    int active;
    net_socket_t sock;
    char name[MAX_NAME_LEN];
    char ip[64];
} Client;

static Client g_clients[MAX_CLIENTS];
static net_mutex_t g_clients_mutex;
static int g_next_client_id = 1;

static void get_time_hm(int *hour, int *min)
{
    time_t raw;
    time(&raw);
    struct tm *local = localtime(&raw);
    *hour = local->tm_hour;
    *min = local->tm_min;
}

static void sanitize_name(const char *raw, char *out, size_t out_size)
{
    size_t j = 0;
    for (size_t i = 0; raw[i] != '\0' && j + 1 < out_size; i++)
    {
        unsigned char c = (unsigned char)raw[i];
        if (isalnum(c) || c == '_' || c == '-')
        {
            out[j++] = (char)c;
        }
    }
    out[j] = '\0';
    if (j == 0)
    {
        snprintf(out, out_size, "User");
    }
}

static int name_exists_locked(const char *name, int exclude_id)
{
    for (int i = 0; i < MAX_CLIENTS; i++)
    {
        if (g_clients[i].active && g_clients[i].id != exclude_id)
        {
            if (strcmp(g_clients[i].name, name) == 0)
            {
                return 1;
            }
        }
    }
    return 0;
}

static void make_unique_name_locked(const char *base, int exclude_id, char *out, size_t out_size)
{
    char clean[MAX_NAME_LEN];
    sanitize_name(base, clean, sizeof(clean));

    if (!name_exists_locked(clean, exclude_id))
    {
        snprintf(out, out_size, "%s", clean);
        return;
    }

    for (int suffix = 2; suffix < 1000; suffix++)
    {
        char candidate[MAX_NAME_LEN];
        snprintf(candidate, sizeof(candidate), "%.24s_%d", clean, suffix);
        if (!name_exists_locked(candidate, exclude_id))
        {
            snprintf(out, out_size, "%s", candidate);
            return;
        }
    }

    snprintf(out, out_size, "User_%d", exclude_id);
}

static void broadcast_line(const char *line, int exclude_id)
{
    net_mutex_lock(&g_clients_mutex);
    for (int i = 0; i < MAX_CLIENTS; i++)
    {
        if (g_clients[i].active && g_clients[i].id != exclude_id)
        {
            net_send_line(g_clients[i].sock, line);
        }
    }
    net_mutex_unlock(&g_clients_mutex);
}

static void send_user_list(net_socket_t sock)
{
    char list_buf[MAX_MSG_LEN];
    int count = 0;

    net_mutex_lock(&g_clients_mutex);
    for (int i = 0; i < MAX_CLIENTS; i++)
    {
        if (g_clients[i].active)
        {
            count++;
        }
    }

    int offset = snprintf(list_buf, sizeof(list_buf), "* Online (%d): ", count);
    int first = 1;
    for (int i = 0; i < MAX_CLIENTS; i++)
    {
        if (g_clients[i].active)
        {
            offset += snprintf(list_buf + offset,
                               sizeof(list_buf) - (size_t)offset,
                               "%s%s",
                               first ? "" : ", ",
                               g_clients[i].name);
            first = 0;
            if ((size_t)offset >= sizeof(list_buf) - 1)
            {
                break;
            }
        }
    }
    net_mutex_unlock(&g_clients_mutex);

    net_send_line(sock, list_buf);
}

static void handle_private_msg(int sender_id, net_socket_t sender_sock, const char *sender_name, const char *args)
{
    while (*args == ' ')
    {
        args++;
    }

    const char *space = strchr(args, ' ');
    if (space == NULL)
    {
        net_send_line(sender_sock, "* Usage: /msg <username> <message>");
        return;
    }

    size_t target_len = (size_t)(space - args);
    if (target_len == 0 || target_len >= MAX_NAME_LEN)
    {
        net_send_line(sender_sock, "* Invalid target username.");
        return;
    }

    char target_name[MAX_NAME_LEN];
    memcpy(target_name, args, target_len);
    target_name[target_len] = '\0';

    const char *body = space + 1;
    while (*body == ' ')
    {
        body++;
    }
    if (*body == '\0')
    {
        net_send_line(sender_sock, "* Message cannot be empty.");
        return;
    }

    int hour, min;
    get_time_hm(&hour, &min);

    net_socket_t target_sock = NET_INVALID_SOCKET;
    char resolved_target[MAX_NAME_LEN] = "";

    net_mutex_lock(&g_clients_mutex);
    for (int i = 0; i < MAX_CLIENTS; i++)
    {
        if (g_clients[i].active && strcmp(g_clients[i].name, target_name) == 0)
        {
            target_sock = g_clients[i].sock;
            snprintf(resolved_target, sizeof(resolved_target), "%s", g_clients[i].name);
            break;
        }
    }
    net_mutex_unlock(&g_clients_mutex);

    if (target_sock == NET_INVALID_SOCKET)
    {
        char err_buf[128];
        snprintf(err_buf, sizeof(err_buf), "* User '%s' is not online.", target_name);
        net_send_line(sender_sock, err_buf);
        return;
    }

    char to_target[MAX_MSG_LEN];
    snprintf(to_target, sizeof(to_target), "[%02d:%02d] [PM from %s] : %s", hour, min, sender_name, body);
    net_send_line(target_sock, to_target);

    if (target_sock != sender_sock)
    {
        char to_sender[MAX_MSG_LEN];
        snprintf(to_sender, sizeof(to_sender), "[%02d:%02d] [PM to %s] : %s", hour, min, resolved_target, body);
        net_send_line(sender_sock, to_sender);
    }

    (void)sender_id;
}

typedef struct {
    int slot;
} ClientThreadArg;

static NET_THREAD_RET client_thread(void *arg)
{
    ClientThreadArg *targ = (ClientThreadArg *)arg;
    int slot = targ->slot;
    free(targ);

    net_mutex_lock(&g_clients_mutex);
    int client_id = g_clients[slot].id;
    net_socket_t sock = g_clients[slot].sock;
    char client_ip[64];
    snprintf(client_ip, sizeof(client_ip), "%s", g_clients[slot].ip);
    net_mutex_unlock(&g_clients_mutex);

    NetLineReader reader;
    net_reader_init(&reader, sock);

    char line[MAX_MSG_LEN];
    char name[MAX_NAME_LEN] = "User";

    /* Expect initial NICK line */
    int len = net_recv_line(&reader, line, sizeof(line));
    if (len < 0)
    {
        goto cleanup;
    }

    const char *requested = line;
    if (strncmp(line, "NICK ", 5) == 0)
    {
        requested = line + 5;
    }

    net_mutex_lock(&g_clients_mutex);
    make_unique_name_locked(requested, client_id, name, sizeof(name));
    snprintf(g_clients[slot].name, sizeof(g_clients[slot].name), "%s", name);
    net_mutex_unlock(&g_clients_mutex);

    char notice[MAX_MSG_LEN];
    snprintf(notice, sizeof(notice), "* Welcome to TChat, %s! Type /help for commands.", name);
    net_send_line(sock, notice);
    send_user_list(sock);

    snprintf(notice, sizeof(notice), "* %s joined the chat.", name);
    broadcast_line(notice, client_id);
    printf(GREEN "[+] %s connected from %s\n" RESET, name, client_ip);
    fflush(stdout);

    while ((len = net_recv_line(&reader, line, sizeof(line))) >= 0)
    {
        if (len == 0)
        {
            continue;
        }

        if (strcmp(line, "/exit") == 0)
        {
            break;
        }
        else if (strcmp(line, "/list") == 0)
        {
            send_user_list(sock);
        }
        else if (strncmp(line, "/rename ", 8) == 0)
        {
            char old_name[MAX_NAME_LEN];
            char new_name[MAX_NAME_LEN];
            snprintf(old_name, sizeof(old_name), "%s", name);

            net_mutex_lock(&g_clients_mutex);
            make_unique_name_locked(line + 8, client_id, new_name, sizeof(new_name));
            snprintf(g_clients[slot].name, sizeof(g_clients[slot].name), "%s", new_name);
            net_mutex_unlock(&g_clients_mutex);

            snprintf(name, sizeof(name), "%s", new_name);

            snprintf(notice, sizeof(notice), "* You are now known as %s.", name);
            net_send_line(sock, notice);

            snprintf(notice, sizeof(notice), "* %s is now known as %s.", old_name, name);
            broadcast_line(notice, client_id);
            printf(YELLOW "[*] %s renamed to %s\n" RESET, old_name, name);
            fflush(stdout);
        }
        else if (strncmp(line, "/msg ", 5) == 0)
        {
            handle_private_msg(client_id, sock, name, line + 5);
        }
        else
        {
            int hour, min;
            get_time_hm(&hour, &min);
            char msg_out[MAX_MSG_LEN + 128];
            snprintf(msg_out, sizeof(msg_out), "[%02d:%02d] %s : %s", hour, min, name, line);
            broadcast_line(msg_out, client_id);
            printf("[%02d:%02d] %s : %s\n", hour, min, name, line);
            fflush(stdout);
        }
    }

    snprintf(notice, sizeof(notice), "* %s left the chat.", name);
    broadcast_line(notice, client_id);
    printf(RED "[-] %s disconnected (%s)\n" RESET, name, client_ip);
    fflush(stdout);

cleanup:
    net_mutex_lock(&g_clients_mutex);
    g_clients[slot].active = 0;
    g_clients[slot].sock = NET_INVALID_SOCKET;
    g_clients[slot].name[0] = '\0';
    net_mutex_unlock(&g_clients_mutex);

    net_close(sock);
    NET_THREAD_RETURN;
}

static int run_server_accept_loop(net_socket_t server_sock, int is_bt)
{
    memset(g_clients, 0, sizeof(g_clients));
    net_mutex_init(&g_clients_mutex);

    while (1)
    {
        char client_addr[64];
        net_socket_t client_sock = is_bt
            ? net_bt_accept(server_sock, client_addr, sizeof(client_addr))
            : net_accept(server_sock, client_addr, sizeof(client_addr));

        if (client_sock == NET_INVALID_SOCKET)
        {
            continue;
        }

        int slot = -1;
        net_mutex_lock(&g_clients_mutex);
        for (int i = 0; i < MAX_CLIENTS; i++)
        {
            if (!g_clients[i].active)
            {
                slot = i;
                g_clients[i].active = 1;
                g_clients[i].id = g_next_client_id++;
                g_clients[i].sock = client_sock;
                snprintf(g_clients[i].ip, sizeof(g_clients[i].ip), "%s", client_addr);
                snprintf(g_clients[i].name, sizeof(g_clients[i].name), "User_%d", g_clients[i].id);
                break;
            }
        }
        net_mutex_unlock(&g_clients_mutex);

        if (slot < 0)
        {
            net_send_line(client_sock, "* Server is full. Try again later.");
            net_close(client_sock);
            continue;
        }

        ClientThreadArg *targ = (ClientThreadArg *)malloc(sizeof(ClientThreadArg));
        if (targ == NULL)
        {
            net_mutex_lock(&g_clients_mutex);
            g_clients[slot].active = 0;
            net_mutex_unlock(&g_clients_mutex);
            net_close(client_sock);
            continue;
        }
        targ->slot = slot;

        net_thread_t t;
        if (net_thread_create(&t, client_thread, targ) != 0)
        {
            free(targ);
            net_mutex_lock(&g_clients_mutex);
            g_clients[slot].active = 0;
            net_mutex_unlock(&g_clients_mutex);
            net_close(client_sock);
            continue;
        }
        net_thread_detach(t);
    }

    net_close(server_sock);
    net_mutex_destroy(&g_clients_mutex);
    net_cleanup();
    return 0;
}

int runServer(int port)
{
    if (net_init() != 0)
    {
        fprintf(stderr, RED "Failed to initialize networking.\n" RESET);
        return 1;
    }

    net_socket_t server_sock = net_listen(port);
    if (server_sock == NET_INVALID_SOCKET)
    {
        fprintf(stderr, RED "Failed to start server on port %d (port may be in use).\n" RESET, port);
        net_cleanup();
        return 1;
    }

    printf(CYAN BOLD);
    printf("=========================================\n");
    printf("       TChat TCP Server Listening        \n");
    printf("=========================================\n");
    printf(RESET);
    printf(GREEN "Port : %d (0.0.0.0)\n" RESET, port);
    net_print_local_ips(port);
    printf(YELLOW "\nTip: For computers on different networks, use port forwarding,\n");
    printf("     Tailscale/ZeroTier, or a TCP tunnel (e.g., ngrok tcp %d).\n" RESET, port);
    printf("Press Ctrl+C to stop the server.\n\n");
    fflush(stdout);

    return run_server_accept_loop(server_sock, 0);
}

int runBtServer(int channel)
{
    if (!net_bt_supported())
    {
        fprintf(stderr, RED "Bluetooth Classic RFCOMM is not enabled in this build.\n" RESET);
        fprintf(stderr, "On Linux, install libbluetooth-dev and compile with: make BLUETOOTH=1\n");
        return 1;
    }

    if (net_init() != 0)
    {
        fprintf(stderr, RED "Failed to initialize Winsock/networking.\n" RESET);
        return 1;
    }

    int bound_channel = channel;
    net_socket_t server_sock = net_bt_listen(&bound_channel);
    if (server_sock == NET_INVALID_SOCKET)
    {
        fprintf(stderr, RED "Failed to start Bluetooth RFCOMM server.\n" RESET);
        fprintf(stderr, "Make sure Bluetooth is turned ON and the channel (%d) is available.\n", channel);
        net_cleanup();
        return 1;
    }

    printf(CYAN BOLD);
    printf("=========================================\n");
    printf("    TChat Bluetooth Server (RFCOMM)      \n");
    printf("=========================================\n");
    printf(RESET);
    printf(GREEN "RFCOMM Channel : %d\n" RESET, bound_channel);
    net_bt_print_local_info(bound_channel);
    printf(YELLOW "\nNote: Make sure both computers are paired in OS Bluetooth settings.\n" RESET);
    printf("Press Ctrl+C to stop the server.\n\n");
    fflush(stdout);

    return run_server_accept_loop(server_sock, 1);
}
