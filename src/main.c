#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "colors.h"
#include "utils.h"
#include "net.h"
#include "server.h"
#include "client.h"

static void printUsage(const char *prog)
{
    printf(CYAN BOLD "\nTChat - Multi-Computer Terminal Chat (TCP/IP + Bluetooth RFCOMM)\n" RESET);
    printf("\nUsage:\n");
    printf("  %s                                           Interactive menu\n", prog);
    printf("  %s --server [port]                           Start TCP chat server (default port: %d)\n", prog, NET_DEFAULT_PORT);
    printf("  %s --connect <host> [port] [username]        Connect to a TCP chat server\n", prog);
    printf("  %s --bt-server [channel]                     Start Bluetooth Classic (RFCOMM) server (0 = auto)\n", prog);
    printf("  %s --bt-connect <MAC> <channel> [username]   Connect to a Bluetooth RFCOMM server\n", prog);
    printf("  %s --bt-scan                                 List paired & nearby Bluetooth devices\n", prog);
    printf("  %s --help                                    Show this usage help\n\n", prog);
    printf("Examples:\n");
    printf("  %s --server 5555\n", prog);
    printf("  %s --connect 192.168.1.42 5555 Alice\n", prog);
    printf("  %s --bt-server 4\n", prog);
    printf("  %s --bt-connect AA:BB:CC:DD:EE:FF 4 Bob\n\n", prog);
}

static void readLinePrompt(const char *prompt, char *buf, size_t buf_size, const char *default_val)
{
    if (default_val != NULL && default_val[0] != '\0')
    {
        printf("%s [%s]: ", prompt, default_val);
    }
    else
    {
        printf("%s: ", prompt);
    }
    fflush(stdout);

    if (fgets(buf, (int)buf_size, stdin) == NULL)
    {
        buf[0] = '\0';
        return;
    }

    buf[strcspn(buf, "\r\n")] = '\0';
    if (buf[0] == '\0' && default_val != NULL)
    {
        snprintf(buf, buf_size, "%s", default_val);
    }
}

int main(int argc, char *argv[])
{
    enableAnsiColors();

    if (argc >= 2)
    {
        if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0)
        {
            printUsage(argv[0]);
            return 0;
        }

        if (strcmp(argv[1], "--server") == 0 || strcmp(argv[1], "-s") == 0)
        {
            int port = NET_DEFAULT_PORT;
            if (argc >= 3)
            {
                port = atoi(argv[2]);
                if (port <= 0 || port > 65535)
                {
                    fprintf(stderr, RED "Invalid port number: %s\n" RESET, argv[2]);
                    return 1;
                }
            }
            return runServer(port);
        }

        if (strcmp(argv[1], "--connect") == 0 || strcmp(argv[1], "-c") == 0)
        {
            if (argc < 3)
            {
                fprintf(stderr, RED "Missing server host/IP.\n" RESET);
                printUsage(argv[0]);
                return 1;
            }

            const char *host = argv[2];
            int port = NET_DEFAULT_PORT;
            char username[64] = "";

            if (argc >= 4)
            {
                port = atoi(argv[3]);
                if (port <= 0 || port > 65535)
                {
                    fprintf(stderr, RED "Invalid port number: %s\n" RESET, argv[3]);
                    return 1;
                }
            }

            if (argc >= 5)
            {
                snprintf(username, sizeof(username), "%s", argv[4]);
            }
            else
            {
                readLinePrompt("Enter your nickname", username, sizeof(username), "Guest");
            }

            return runClient(host, port, username);
        }

        if (strcmp(argv[1], "--bt-server") == 0 || strcmp(argv[1], "-bs") == 0)
        {
            int channel = NET_DEFAULT_BT_CHANNEL;
            if (argc >= 3)
            {
                channel = atoi(argv[2]);
                if (channel < 0 || channel > 30)
                {
                    fprintf(stderr, RED "Invalid RFCOMM channel (must be 0-30): %s\n" RESET, argv[2]);
                    return 1;
                }
            }
            return runBtServer(channel);
        }

        if (strcmp(argv[1], "--bt-connect") == 0 || strcmp(argv[1], "-bc") == 0)
        {
            if (argc < 3)
            {
                fprintf(stderr, RED "Missing Bluetooth MAC address (e.g. AA:BB:CC:DD:EE:FF).\n" RESET);
                printUsage(argv[0]);
                return 1;
            }

            const char *mac = argv[2];
            int channel = NET_DEFAULT_BT_CHANNEL;
            char username[64] = "";

            if (argc >= 4)
            {
                channel = atoi(argv[3]);
                if (channel <= 0 || channel > 30)
                {
                    fprintf(stderr, RED "Invalid RFCOMM channel (must be 1-30): %s\n" RESET, argv[3]);
                    return 1;
                }
            }

            if (argc >= 5)
            {
                snprintf(username, sizeof(username), "%s", argv[4]);
            }
            else
            {
                readLinePrompt("Enter your nickname", username, sizeof(username), "Guest");
            }

            return runBtClient(mac, channel, username);
        }

        if (strcmp(argv[1], "--bt-scan") == 0)
        {
            net_bt_scan_devices();
            return 0;
        }

        fprintf(stderr, RED "Unknown option: %s\n" RESET, argv[1]);
        printUsage(argv[0]);
        return 1;
    }

    /* Interactive startup menu */
    banner();
    printf("Choose mode:\n");
    printf("  " CYAN "1" RESET ") Host a TCP chat server       (Wi-Fi / LAN / Internet)\n");
    printf("  " CYAN "2" RESET ") Join a TCP chat server       (Wi-Fi / LAN / Internet)\n");
    printf("  " CYAN "3" RESET ") Host a Bluetooth chat server (Classic RFCOMM, offline)\n");
    printf("  " CYAN "4" RESET ") Join a Bluetooth chat server (Classic RFCOMM, offline)\n");
    printf("  " CYAN "5" RESET ") Scan / list Bluetooth devices\n\n");

    char choice[16];
    readLinePrompt("Select option (1-5)", choice, sizeof(choice), "2");

    if (choice[0] == '1')
    {
        char port_str[16];
        char def_port[16];
        snprintf(def_port, sizeof(def_port), "%d", NET_DEFAULT_PORT);
        readLinePrompt("Port to listen on", port_str, sizeof(port_str), def_port);
        int port = atoi(port_str);
        if (port <= 0 || port > 65535)
        {
            port = NET_DEFAULT_PORT;
        }
        return runServer(port);
    }
    else if (choice[0] == '3')
    {
        char ch_str[16];
        char def_ch[16];
        snprintf(def_ch, sizeof(def_ch), "%d", NET_DEFAULT_BT_CHANNEL);
        readLinePrompt("RFCOMM channel (1-30, or 0 for auto)", ch_str, sizeof(ch_str), def_ch);
        int ch = atoi(ch_str);
        if (ch < 0 || ch > 30)
        {
            ch = NET_DEFAULT_BT_CHANNEL;
        }
        return runBtServer(ch);
    }
    else if (choice[0] == '4')
    {
        char mac[64];
        char ch_str[16];
        char username[64];
        char def_ch[16];
        snprintf(def_ch, sizeof(def_ch), "%d", NET_DEFAULT_BT_CHANNEL);

        readLinePrompt("Server Bluetooth MAC (AA:BB:CC:DD:EE:FF)", mac, sizeof(mac), "");
        readLinePrompt("Server RFCOMM channel", ch_str, sizeof(ch_str), def_ch);
        readLinePrompt("Your nickname", username, sizeof(username), "Guest");

        int ch = atoi(ch_str);
        if (ch <= 0 || ch > 30)
        {
            ch = NET_DEFAULT_BT_CHANNEL;
        }
        return runBtClient(mac, ch, username);
    }
    else if (choice[0] == '5')
    {
        net_bt_scan_devices();
        return 0;
    }
    else
    {
        char host[256];
        char port_str[16];
        char username[64];
        char def_port[16];
        snprintf(def_port, sizeof(def_port), "%d", NET_DEFAULT_PORT);

        readLinePrompt("Server IP or hostname", host, sizeof(host), "127.0.0.1");
        readLinePrompt("Server port", port_str, sizeof(port_str), def_port);
        readLinePrompt("Your nickname", username, sizeof(username), "Guest");

        int port = atoi(port_str);
        if (port <= 0 || port > 65535)
        {
            port = NET_DEFAULT_PORT;
        }
        return runClient(host, port, username);
    }
}
