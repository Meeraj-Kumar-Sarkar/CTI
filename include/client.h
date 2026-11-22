#ifndef CLIENT_H
#define CLIENT_H

int runClient(const char *host, int port, const char *username);
int runBtClient(const char *bt_mac, int channel, const char *username);

#endif
