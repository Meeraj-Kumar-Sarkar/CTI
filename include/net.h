#ifndef NET_H
#define NET_H

#include <stddef.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <ws2bth.h>
#include <bluetoothapis.h>
#include <windows.h>

typedef SOCKET net_socket_t;
#define NET_INVALID_SOCKET INVALID_SOCKET

typedef CRITICAL_SECTION net_mutex_t;
typedef HANDLE net_thread_t;
typedef DWORD (WINAPI *net_thread_func_t)(LPVOID);
#define NET_THREAD_RET DWORD WINAPI
#define NET_THREAD_RETURN return 0

#else
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <pthread.h>

typedef int net_socket_t;
#define NET_INVALID_SOCKET (-1)

typedef pthread_mutex_t net_mutex_t;
typedef pthread_t net_thread_t;
typedef void *(*net_thread_func_t)(void *);
#define NET_THREAD_RET void *
#define NET_THREAD_RETURN return NULL
#endif

#define NET_DEFAULT_PORT 5555
#define NET_DEFAULT_BT_CHANNEL 4
#define NET_LINE_BUF_SIZE 2048

typedef struct {
    net_socket_t sock;
    char buf[NET_LINE_BUF_SIZE];
    size_t start;
    size_t end;
} NetLineReader;

int net_init(void);
void net_cleanup(void);

/* TCP sockets */
net_socket_t net_listen(int port);
net_socket_t net_accept(net_socket_t server_sock, char *client_ip, size_t ip_len);
net_socket_t net_connect(const char *host, int port);

/* Bluetooth Classic (RFCOMM) sockets */
int net_bt_supported(void);
net_socket_t net_bt_listen(int *channel);
net_socket_t net_bt_accept(net_socket_t server_sock, char *client_mac, size_t mac_len);
net_socket_t net_bt_connect(const char *bt_mac, int channel);
void net_bt_print_local_info(int channel);
void net_bt_scan_devices(void);

/* Common socket operations */
void net_close(net_socket_t sock);
void net_shutdown_rdwr(net_socket_t sock);

int net_send_all(net_socket_t sock, const char *data, size_t len);
int net_send_line(net_socket_t sock, const char *line);

void net_reader_init(NetLineReader *reader, net_socket_t sock);
/* Returns line length (>= 0) on success, -1 on EOF/error. Strips \r and \n. */
int net_recv_line(NetLineReader *reader, char *out, size_t out_size);

/* Threading & synchronization */
void net_mutex_init(net_mutex_t *m);
void net_mutex_lock(net_mutex_t *m);
void net_mutex_unlock(net_mutex_t *m);
void net_mutex_destroy(net_mutex_t *m);

int net_thread_create(net_thread_t *t, net_thread_func_t fn, void *arg);
void net_thread_detach(net_thread_t t);
void net_thread_join(net_thread_t t);

void net_print_local_ips(int port);

#endif
