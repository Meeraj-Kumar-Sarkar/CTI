#include "net.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#ifndef _WIN32
#include <ifaddrs.h>
#include <signal.h>
#ifdef USE_BLUEZ
#include <bluetooth/bluetooth.h>
#include <bluetooth/rfcomm.h>
#include <bluetooth/hci.h>
#include <bluetooth/hci_lib.h>
#include <stdlib.h>
#endif
#endif

int net_init(void)
{
#ifdef _WIN32
    WSADATA wsa;
    return WSAStartup(MAKEWORD(2, 2), &wsa) == 0 ? 0 : -1;
#else
    signal(SIGPIPE, SIG_IGN);
    return 0;
#endif
}

void net_cleanup(void)
{
#ifdef _WIN32
    WSACleanup();
#endif
}

net_socket_t net_listen(int port)
{
    net_socket_t sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == NET_INVALID_SOCKET)
    {
        return NET_INVALID_SOCKET;
    }

    int opt = 1;
#ifdef _WIN32
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, sizeof(opt));
#else
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((unsigned short)port);

    if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) != 0)
    {
        net_close(sock);
        return NET_INVALID_SOCKET;
    }

    if (listen(sock, 16) != 0)
    {
        net_close(sock);
        return NET_INVALID_SOCKET;
    }

    return sock;
}

net_socket_t net_accept(net_socket_t server_sock, char *client_ip, size_t ip_len)
{
    struct sockaddr_in client_addr;
#ifdef _WIN32
    int addr_len = (int)sizeof(client_addr);
#else
    socklen_t addr_len = sizeof(client_addr);
#endif

    net_socket_t client_sock = accept(server_sock, (struct sockaddr *)&client_addr, &addr_len);
    if (client_sock == NET_INVALID_SOCKET)
    {
        return NET_INVALID_SOCKET;
    }

    if (client_ip != NULL && ip_len > 0)
    {
        if (inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, (socklen_t)ip_len) == NULL)
        {
            snprintf(client_ip, ip_len, "unknown");
        }
    }

    return client_sock;
}

net_socket_t net_connect(const char *host, int port)
{
    struct addrinfo hints;
    struct addrinfo *res = NULL;
    char port_str[16];

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    snprintf(port_str, sizeof(port_str), "%d", port);

    if (getaddrinfo(host, port_str, &hints, &res) != 0 || res == NULL)
    {
        return NET_INVALID_SOCKET;
    }

    net_socket_t sock = NET_INVALID_SOCKET;
    for (struct addrinfo *p = res; p != NULL; p = p->ai_next)
    {
        sock = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (sock == NET_INVALID_SOCKET)
        {
            continue;
        }

        if (connect(sock, p->ai_addr, (int)p->ai_addrlen) == 0)
        {
            break;
        }

        net_close(sock);
        sock = NET_INVALID_SOCKET;
    }

    freeaddrinfo(res);
    return sock;
}

/* ================= Bluetooth Classic (RFCOMM) ================= */

#ifdef _WIN32
static void format_bth_addr(BTH_ADDR addr, char *out, size_t out_size)
{
    snprintf(out, out_size, "%02X:%02X:%02X:%02X:%02X:%02X",
             (unsigned int)((addr >> 40) & 0xFF),
             (unsigned int)((addr >> 32) & 0xFF),
             (unsigned int)((addr >> 24) & 0xFF),
             (unsigned int)((addr >> 16) & 0xFF),
             (unsigned int)((addr >> 8) & 0xFF),
             (unsigned int)(addr & 0xFF));
}

static int parse_bth_addr(const char *mac, BTH_ADDR *out)
{
    unsigned int b[6];
    if (sscanf(mac, "%x:%x:%x:%x:%x:%x", &b[0], &b[1], &b[2], &b[3], &b[4], &b[5]) == 6 ||
        sscanf(mac, "%x-%x-%x-%x-%x-%x", &b[0], &b[1], &b[2], &b[3], &b[4], &b[5]) == 6)
    {
        BTH_ADDR val = 0;
        for (int i = 0; i < 6; i++)
        {
            if (b[i] > 0xFF)
            {
                return -1;
            }
            val = (val << 8) | (BTH_ADDR)(b[i] & 0xFF);
        }
        *out = val;
        return 0;
    }

    /* Also accept 12 raw hex digits without separators */
    if (strlen(mac) == 12)
    {
        BTH_ADDR val = 0;
        for (int i = 0; i < 12; i++)
        {
            char c = mac[i];
            unsigned int nib;
            if (c >= '0' && c <= '9') nib = (unsigned int)(c - '0');
            else if (c >= 'a' && c <= 'f') nib = (unsigned int)(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') nib = (unsigned int)(c - 'A' + 10);
            else return -1;
            val = (val << 4) | nib;
        }
        *out = val;
        return 0;
    }

    return -1;
}
#endif

int net_bt_supported(void)
{
#if defined(_WIN32) || defined(USE_BLUEZ)
    return 1;
#else
    return 0;
#endif
}

net_socket_t net_bt_listen(int *channel)
{
#ifdef _WIN32
    net_socket_t sock = socket(AF_BTH, SOCK_STREAM, BTHPROTO_RFCOMM);
    if (sock == NET_INVALID_SOCKET)
    {
        return NET_INVALID_SOCKET;
    }

    SOCKADDR_BTH sa;
    memset(&sa, 0, sizeof(sa));
    sa.addressFamily = AF_BTH;
    sa.btAddr = 0;
    sa.port = (channel != NULL && *channel > 0 && *channel <= 30)
                  ? (ULONG)(*channel)
                  : BT_PORT_ANY;

    if (bind(sock, (SOCKADDR *)&sa, sizeof(sa)) != 0)
    {
        net_close(sock);
        return NET_INVALID_SOCKET;
    }

    int sa_len = (int)sizeof(sa);
    if (getsockname(sock, (SOCKADDR *)&sa, &sa_len) == 0 && channel != NULL)
    {
        *channel = (int)sa.port;
    }

    if (listen(sock, 16) != 0)
    {
        net_close(sock);
        return NET_INVALID_SOCKET;
    }

    return sock;
#elif defined(USE_BLUEZ)
    net_socket_t sock = socket(AF_BLUETOOTH, SOCK_STREAM, BTPROTO_RFCOMM);
    if (sock == NET_INVALID_SOCKET)
    {
        return NET_INVALID_SOCKET;
    }

    struct sockaddr_rc loc_addr;
    memset(&loc_addr, 0, sizeof(loc_addr));
    loc_addr.rc_family = AF_BLUETOOTH;
    loc_addr.rc_bdaddr = *BDADDR_ANY;
    loc_addr.rc_channel = (channel != NULL && *channel > 0 && *channel <= 30)
                              ? (uint8_t)(*channel)
                              : (uint8_t)NET_DEFAULT_BT_CHANNEL;

    if (bind(sock, (struct sockaddr *)&loc_addr, sizeof(loc_addr)) != 0)
    {
        net_close(sock);
        return NET_INVALID_SOCKET;
    }

    if (channel != NULL)
    {
        *channel = (int)loc_addr.rc_channel;
    }

    if (listen(sock, 16) != 0)
    {
        net_close(sock);
        return NET_INVALID_SOCKET;
    }

    return sock;
#else
    (void)channel;
    return NET_INVALID_SOCKET;
#endif
}

net_socket_t net_bt_accept(net_socket_t server_sock, char *client_mac, size_t mac_len)
{
#ifdef _WIN32
    SOCKADDR_BTH rem;
    int rem_len = (int)sizeof(rem);
    memset(&rem, 0, sizeof(rem));

    net_socket_t client_sock = accept(server_sock, (SOCKADDR *)&rem, &rem_len);
    if (client_sock == NET_INVALID_SOCKET)
    {
        return NET_INVALID_SOCKET;
    }

    if (client_mac != NULL && mac_len > 0)
    {
        format_bth_addr(rem.btAddr, client_mac, mac_len);
    }
    return client_sock;
#elif defined(USE_BLUEZ)
    struct sockaddr_rc rem;
    socklen_t rem_len = sizeof(rem);
    memset(&rem, 0, sizeof(rem));

    net_socket_t client_sock = accept(server_sock, (struct sockaddr *)&rem, &rem_len);
    if (client_sock == NET_INVALID_SOCKET)
    {
        return NET_INVALID_SOCKET;
    }

    if (client_mac != NULL && mac_len >= 18)
    {
        ba2str(&rem.rc_bdaddr, client_mac);
    }
    return client_sock;
#else
    (void)server_sock;
    (void)client_mac;
    (void)mac_len;
    return NET_INVALID_SOCKET;
#endif
}

net_socket_t net_bt_connect(const char *bt_mac, int channel)
{
#ifdef _WIN32
    BTH_ADDR target = 0;
    if (parse_bth_addr(bt_mac, &target) != 0)
    {
        return NET_INVALID_SOCKET;
    }

    net_socket_t sock = socket(AF_BTH, SOCK_STREAM, BTHPROTO_RFCOMM);
    if (sock == NET_INVALID_SOCKET)
    {
        return NET_INVALID_SOCKET;
    }

    SOCKADDR_BTH sa;
    memset(&sa, 0, sizeof(sa));
    sa.addressFamily = AF_BTH;
    sa.btAddr = target;
    sa.port = (ULONG)(channel > 0 ? channel : NET_DEFAULT_BT_CHANNEL);

    if (connect(sock, (SOCKADDR *)&sa, sizeof(sa)) != 0)
    {
        net_close(sock);
        return NET_INVALID_SOCKET;
    }

    return sock;
#elif defined(USE_BLUEZ)
    net_socket_t sock = socket(AF_BLUETOOTH, SOCK_STREAM, BTPROTO_RFCOMM);
    if (sock == NET_INVALID_SOCKET)
    {
        return NET_INVALID_SOCKET;
    }

    struct sockaddr_rc addr;
    memset(&addr, 0, sizeof(addr));
    addr.rc_family = AF_BLUETOOTH;
    addr.rc_channel = (uint8_t)(channel > 0 ? channel : NET_DEFAULT_BT_CHANNEL);
    if (str2ba(bt_mac, &addr.rc_bdaddr) != 0)
    {
        net_close(sock);
        return NET_INVALID_SOCKET;
    }

    if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) != 0)
    {
        net_close(sock);
        return NET_INVALID_SOCKET;
    }

    return sock;
#else
    (void)bt_mac;
    (void)channel;
    return NET_INVALID_SOCKET;
#endif
}

void net_bt_print_local_info(int channel)
{
#ifdef _WIN32
    BLUETOOTH_FIND_RADIO_PARAMS params;
    params.dwSize = sizeof(params);
    HANDLE hRadio = NULL;
    HBLUETOOTH_RADIO_FIND hFind = BluetoothFindFirstRadio(&params, &hRadio);

    if (hFind != NULL)
    {
        int idx = 0;
        do
        {
            BLUETOOTH_RADIO_INFO info;
            info.dwSize = sizeof(info);
            if (BluetoothGetRadioInfo(hRadio, &info) == ERROR_SUCCESS)
            {
                char mac[32];
                format_bth_addr(info.address.ullLong, mac, sizeof(mac));
                printf("Local Bluetooth Adapter #%d : %ls (%s)\n", ++idx, info.szName, mac);
                printf("Client command             : tchat --bt-connect %s %d <YourName>\n", mac, channel);
            }
            CloseHandle(hRadio);
        } while (BluetoothFindNextRadio(hFind, &hRadio));
        BluetoothFindRadioClose(hFind);
    }
    else
    {
        printf("Local Bluetooth Adapter    : (could not query adapter info)\n");
        printf("RFCOMM Channel             : %d\n", channel);
    }
#elif defined(USE_BLUEZ)
    int dev_id = hci_get_route(NULL);
    if (dev_id >= 0)
    {
        struct hci_dev_info di;
        if (hci_devinfo(dev_id, &di) == 0)
        {
            char mac[18];
            ba2str(&di.bdaddr, mac);
            printf("Local Bluetooth Adapter    : %s (%s)\n", di.name, mac);
            printf("Client command             : ./tchat --bt-connect %s %d <YourName>\n", mac, channel);
            return;
        }
    }
    printf("RFCOMM Channel             : %d\n", channel);
#else
    (void)channel;
    printf("Bluetooth support not enabled in this build.\n");
#endif
}

void net_bt_scan_devices(void)
{
#ifdef _WIN32
    printf("Scanning for paired & nearby Bluetooth devices (may take a few seconds)...\n\n");
    fflush(stdout);

    BLUETOOTH_DEVICE_SEARCH_PARAMS search;
    memset(&search, 0, sizeof(search));
    search.dwSize = sizeof(search);
    search.fReturnAuthenticated = TRUE;
    search.fReturnRemembered = TRUE;
    search.fReturnUnknown = TRUE;
    search.fReturnConnected = TRUE;
    search.fIssueInquiry = TRUE;
    search.cTimeoutMultiplier = 3; /* ~3.8 seconds */

    BLUETOOTH_DEVICE_INFO dev;
    memset(&dev, 0, sizeof(dev));
    dev.dwSize = sizeof(dev);

    HBLUETOOTH_DEVICE_FIND hFind = BluetoothFindFirstDevice(&search, &dev);
    if (hFind == NULL)
    {
        printf("No Bluetooth devices found (make sure Bluetooth is turned ON).\n");
        return;
    }

    int count = 0;
    printf("%-28s  %-19s  %s\n", "Device Name", "Bluetooth MAC", "Status");
    printf("-----------------------------------------------------------------\n");
    do
    {
        char mac[32];
        format_bth_addr(dev.Address.ullLong, mac, sizeof(mac));
        printf("%-28ls  %-19s  %s%s\n",
               dev.szName[0] ? dev.szName : L"(Unnamed)",
               mac,
               dev.fAuthenticated ? "Paired" : "Unpaired",
               dev.fConnected ? ", Connected" : "");
        count++;
    } while (BluetoothFindNextDevice(hFind, &dev));

    BluetoothFindDeviceClose(hFind);
    printf("\nFound %d device(s).\n", count);
    printf("Note: Pair both computers in OS Bluetooth settings before connecting.\n");
#elif defined(USE_BLUEZ)
    printf("Scanning for nearby Bluetooth devices...\n\n");
    int dev_id = hci_get_route(NULL);
    int sock = hci_open_dev(dev_id);
    if (dev_id < 0 || sock < 0)
    {
        printf("Could not open local Bluetooth adapter.\n");
        return;
    }

    inquiry_info *ii = (inquiry_info *)malloc(255 * sizeof(inquiry_info));
    int num_rsp = hci_inquiry(dev_id, 5, 255, NULL, &ii, IREQ_CACHE_FLUSH);
    if (num_rsp <= 0)
    {
        printf("No Bluetooth devices found.\n");
    }
    else
    {
        printf("%-28s  %-19s\n", "Device Name", "Bluetooth MAC");
        printf("-------------------------------------------------\n");
        for (int i = 0; i < num_rsp; i++)
        {
            char addr[19] = {0};
            char name[248] = {0};
            ba2str(&(ii + i)->bdaddr, addr);
            if (hci_read_remote_name(sock, &(ii + i)->bdaddr, sizeof(name), name, 0) < 0)
            {
                snprintf(name, sizeof(name), "(Unnamed)");
            }
            printf("%-28s  %-19s\n", name, addr);
        }
    }
    free(ii);
    close(sock);
#else
    printf("Bluetooth support is not enabled in this build.\n");
    printf("On Linux, install libbluetooth-dev and compile with: make BLUETOOTH=1\n");
#endif
}

/* ================= Common Socket Operations ================= */

void net_close(net_socket_t sock)
{
    if (sock == NET_INVALID_SOCKET)
    {
        return;
    }
#ifdef _WIN32
    closesocket(sock);
#else
    close(sock);
#endif
}

void net_shutdown_rdwr(net_socket_t sock)
{
    if (sock == NET_INVALID_SOCKET)
    {
        return;
    }
#ifdef _WIN32
    shutdown(sock, SD_BOTH);
#else
    shutdown(sock, SHUT_RDWR);
#endif
}

int net_send_all(net_socket_t sock, const char *data, size_t len)
{
    size_t total = 0;
    while (total < len)
    {
#ifdef _WIN32
        int sent = send(sock, data + total, (int)(len - total), 0);
#else
        ssize_t sent = send(sock, data + total, len - total, 0);
#endif
        if (sent <= 0)
        {
            return -1;
        }
        total += (size_t)sent;
    }
    return 0;
}

int net_send_line(net_socket_t sock, const char *line)
{
    size_t len = strlen(line);
    if (len > 0 && net_send_all(sock, line, len) != 0)
    {
        return -1;
    }
    if (net_send_all(sock, "\n", 1) != 0)
    {
        return -1;
    }
    return 0;
}

void net_reader_init(NetLineReader *reader, net_socket_t sock)
{
    reader->sock = sock;
    reader->start = 0;
    reader->end = 0;
}

int net_recv_line(NetLineReader *reader, char *out, size_t out_size)
{
    if (out_size == 0)
    {
        return -1;
    }

    size_t pos = 0;

    while (1)
    {
        while (reader->start < reader->end)
        {
            char c = reader->buf[reader->start++];
            if (c == '\n')
            {
                if (pos > 0 && out[pos - 1] == '\r')
                {
                    pos--;
                }
                out[pos] = '\0';
                return (int)pos;
            }
            if (pos + 1 < out_size)
            {
                out[pos++] = c;
            }
        }

        reader->start = 0;
        reader->end = 0;

#ifdef _WIN32
        int n = recv(reader->sock, reader->buf, (int)sizeof(reader->buf), 0);
#else
        ssize_t n = recv(reader->sock, reader->buf, sizeof(reader->buf), 0);
#endif
        if (n <= 0)
        {
            if (pos > 0)
            {
                if (out[pos - 1] == '\r')
                {
                    pos--;
                }
                out[pos] = '\0';
                return (int)pos;
            }
            return -1;
        }

        reader->end = (size_t)n;
    }
}

void net_mutex_init(net_mutex_t *m)
{
#ifdef _WIN32
    InitializeCriticalSection(m);
#else
    pthread_mutex_init(m, NULL);
#endif
}

void net_mutex_lock(net_mutex_t *m)
{
#ifdef _WIN32
    EnterCriticalSection(m);
#else
    pthread_mutex_lock(m);
#endif
}

void net_mutex_unlock(net_mutex_t *m)
{
#ifdef _WIN32
    LeaveCriticalSection(m);
#else
    pthread_mutex_unlock(m);
#endif
}

void net_mutex_destroy(net_mutex_t *m)
{
#ifdef _WIN32
    DeleteCriticalSection(m);
#else
    pthread_mutex_destroy(m);
#endif
}

int net_thread_create(net_thread_t *t, net_thread_func_t fn, void *arg)
{
#ifdef _WIN32
    HANDLE h = CreateThread(NULL, 0, fn, arg, 0, NULL);
    if (h == NULL)
    {
        return -1;
    }
    *t = h;
    return 0;
#else
    return pthread_create(t, NULL, fn, arg) == 0 ? 0 : -1;
#endif
}

void net_thread_detach(net_thread_t t)
{
#ifdef _WIN32
    CloseHandle(t);
#else
    pthread_detach(t);
#endif
}

void net_thread_join(net_thread_t t)
{
#ifdef _WIN32
    WaitForSingleObject(t, INFINITE);
    CloseHandle(t);
#else
    pthread_join(t, NULL);
#endif
}

void net_print_local_ips(int port)
{
    printf("Connect from this computer : 127.0.0.1:%d\n", port);

#ifdef _WIN32
    char hostname[256];
    if (gethostname(hostname, sizeof(hostname)) == 0)
    {
        struct addrinfo hints, *res = NULL;
        memset(&hints, 0, sizeof(hints));
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;

        if (getaddrinfo(hostname, NULL, &hints, &res) == 0)
        {
            for (struct addrinfo *p = res; p != NULL; p = p->ai_next)
            {
                struct sockaddr_in *ipv4 = (struct sockaddr_in *)p->ai_addr;
                char ip[INET_ADDRSTRLEN];
                if (inet_ntop(AF_INET, &ipv4->sin_addr, ip, sizeof(ip)) != NULL)
                {
                    if (strcmp(ip, "127.0.0.1") != 0)
                    {
                        printf("Connect on same network    : %s:%d\n", ip, port);
                    }
                }
            }
            freeaddrinfo(res);
        }
    }
#else
    struct ifaddrs *ifaddr = NULL;
    if (getifaddrs(&ifaddr) == 0)
    {
        for (struct ifaddrs *ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next)
        {
            if (ifa->ifa_addr == NULL || ifa->ifa_addr->sa_family != AF_INET)
            {
                continue;
            }
            struct sockaddr_in *ipv4 = (struct sockaddr_in *)ifa->ifa_addr;
            char ip[INET_ADDRSTRLEN];
            if (inet_ntop(AF_INET, &ipv4->sin_addr, ip, sizeof(ip)) != NULL)
            {
                if (strcmp(ip, "127.0.0.1") != 0)
                {
                    printf("Connect on same network    : %s:%d (%s)\n", ip, port, ifa->ifa_name);
                }
            }
        }
        freeifaddrs(ifaddr);
    }
#endif
}
