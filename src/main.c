#include <stdio.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <stdlib.h>

#include "../include/colors.h"
#include "../include/utils.h"
#include "../include/history.h"
#include "../include/commands.h"
#include "../include/fifo.h"

typedef struct {
    char sender[32];
    char text[256];
    int hour;
    int min;
    int is_exit;
} Message;

// Global state
pipe_t read_pipe_fd = INVALID_PIPE;
pipe_t write_pipe_fd = INVALID_PIPE;
FILE *history_fp = NULL;
int keep_running = 1;

void *receiver_thread(void *arg) {
    (void)arg;
    Message msg;
    while (keep_running) {
        int bytes = read_pipe(read_pipe_fd, &msg, sizeof(Message));
        if (bytes <= 0) {
            if (keep_running) {
                printf("\r\33[2K" RED "System: Peer disconnected. Press Enter to exit.\n" RESET);
                keep_running = 0;
            }
            break;
        }

        if (msg.is_exit) {
            printf("\r\33[2K" RED "System: Peer left the chat. Press Enter to exit.\n" RESET);
            keep_running = 0;
            break;
        }

        // Print received message nicely
        printf("\r\33[2K" GREEN "[%02d:%02d] %s: %s\n" BLUE "You > " RESET,
               msg.hour, msg.min, msg.sender, msg.text);
        fflush(stdout);

        // Save history
        saveHistory(history_fp, msg.hour, msg.min, msg.sender, msg.text);
    }
    return NULL;
}

int main()
{
    char username[32];
    char message[256];
    int choice;
    pthread_t recv_tid;

    history_fp = initializeHistory();
    if (history_fp == NULL)
    {
        printf("Couldn't open history.\n");
        return 1;
    }

    clearScreen();
    printf(CYAN BOLD "=========================================\n");
    printf("             TChat v0.0.1\n");
    printf("=========================================\n" RESET);

    printf("Enter your username: ");
    if (fgets(username, sizeof(username), stdin) == NULL) {
        fclose(history_fp);
        return 0;
    }
    username[strcspn(username, "\n")] = '\0';
    if (strlen(username) == 0) {
        strcpy(username, "Anonymous");
    }

    printf("\nSelect Chat Mode:\n");
    printf("1. Host (Terminal A)\n");
    printf("2. Connect (Terminal B)\n");
    printf("Choice [1/2]: ");
    char choice_str[10];
    if (fgets(choice_str, sizeof(choice_str), stdin) == NULL) {
        fclose(history_fp);
        return 0;
    }
    choice = atoi(choice_str);

    int is_server = (choice == 1);
    const char *pipe_a_to_b = "A_to_B";
    const char *pipe_b_to_a = "B_to_A";

    if (is_server) {
        printf(YELLOW "Initializing pipe systems...\n" RESET);
        init_pipe_system(pipe_a_to_b, 1);
        init_pipe_system(pipe_b_to_a, 1);

        printf(YELLOW "Waiting for peer (Terminal B) to connect...\n" RESET);
        write_pipe_fd = open_pipe(pipe_a_to_b, 1, 0); // Server write
        read_pipe_fd = open_pipe(pipe_b_to_a, 1, 1);  // Server read
    } else {
        printf(YELLOW "Connecting to peer (Terminal A)...\n" RESET);
        read_pipe_fd = open_pipe(pipe_a_to_b, 0, 1);  // Client read
        write_pipe_fd = open_pipe(pipe_b_to_a, 0, 0); // Client write
    }

    if (read_pipe_fd == INVALID_PIPE || write_pipe_fd == INVALID_PIPE) {
        printf(RED "Failed to establish pipe connections.\n" RESET);
        cleanup_pipe(pipe_a_to_b, is_server);
        cleanup_pipe(pipe_b_to_a, is_server);
        fclose(history_fp);
        return 1;
    }

    banner();
    printf(GREEN "Connected successfully! Start chatting...\n\n" RESET);

    // Start receiver thread
    if (pthread_create(&recv_tid, NULL, receiver_thread, NULL) != 0) {
        printf(RED "Failed to create receiver thread.\n" RESET);
        close_pipe(read_pipe_fd);
        close_pipe(write_pipe_fd);
        cleanup_pipe(pipe_a_to_b, is_server);
        cleanup_pipe(pipe_b_to_a, is_server);
        fclose(history_fp);
        return 1;
    }

    while (keep_running)
    {
        printf(BLUE "You > " RESET);
        fflush(stdout);

        if (fgets(message, sizeof(message), stdin) == NULL) {
            break;
        }

        message[strcspn(message, "\n")] = '\0';

        // Check if thread stopped in the background
        if (!keep_running) {
            break;
        }

        if (strlen(message) == 0) {
            continue;
        }

        if (strcmp(message, "/help") == 0)
        {
            helpCommand();
            continue;
        }

        if (strcmp(message, "/clear") == 0)
        {
            banner();
            continue;
        }

        if (strcmp(message, "/history") == 0)
        {
            printf(CYAN "\n--- Chat History ---\n" RESET);
            showHistory(&history_fp);
            printf(CYAN "--------------------\n\n" RESET);
            continue;
        }

        if (strcmp(message, "/about") == 0)
        {
            aboutCommand();
            continue;
        }

        if (strcmp(message, "/time") == 0)
        {
            timeCommand();
            continue;
        }

        if (strcmp(message, "/exit") == 0)
        {
            keep_running = 0;
            // Send exit notification to peer
            Message exit_msg;
            memset(&exit_msg, 0, sizeof(Message));
            exit_msg.is_exit = 1;
            write_pipe(write_pipe_fd, &exit_msg, sizeof(Message));
            break;
        }

        // Send message
        time_t raw;
        struct tm *local;
        time(&raw);
        local = localtime(&raw);

        Message msg;
        strncpy(msg.sender, username, sizeof(msg.sender) - 1);
        msg.sender[sizeof(msg.sender) - 1] = '\0';
        strncpy(msg.text, message, sizeof(msg.text) - 1);
        msg.text[sizeof(msg.text) - 1] = '\0';
        msg.hour = local->tm_hour;
        msg.min = local->tm_min;
        msg.is_exit = 0;

        if (write_pipe(write_pipe_fd, &msg, sizeof(Message)) < 0) {
            printf(RED "Failed to send message.\n" RESET);
            break;
        }

        // Save locally and print
        saveHistory(history_fp, local->tm_hour, local->tm_min, "You", message);
    }

    keep_running = 0;
    close_pipe(read_pipe_fd);
    close_pipe(write_pipe_fd);
    pthread_join(recv_tid, NULL);

    cleanup_pipe(pipe_a_to_b, is_server);
    cleanup_pipe(pipe_b_to_a, is_server);
    fclose(history_fp);

    printf(YELLOW "Chat session ended.\n" RESET);
    return 0;
}