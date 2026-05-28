#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "chat.h"

void showMenu() {
    printf("\n==============================\n");
    printf("PIN & UNPIN CHAT MANAGER\n");
    printf("==============================\n");
    printf("1. Add a Chat\n");
    printf("2. Display All Chats\n");
    printf("3. Pin a Chat\n");
    printf("4. Unpin a Chat\n");
    printf("5. Delete a Chat\n");
    printf("6. View Chat History (Hash Table)\n");
    printf("0. Exit\n");
    printf("==============================\n");
    printf("Enter your choice: ");
}

int main() {
    ChatManager *mgr = create_manager();
    if (!mgr) {
        fprintf(stderr, "Failed to initialize chat manager.\n");
        return 1;
    }

    int choice;
    do {
        showMenu();
        if (scanf("%d", &choice) != 1) {
            printf("Invalid input! Please enter a number.\n");
            while (getchar() != '\n'); // clear buffer
            continue;
        }

        switch (choice) {
            case 1: {
                int id;
                char sender[SENDER_LEN], message[MESSAGE_LEN];
                printf("Enter Chat ID: ");
                scanf("%d", &id);
                printf("Enter Sender Name: ");
                scanf(" %[^\n]", sender);
                printf("Enter Message: ");
                scanf(" %[^\n]", message);

                int res = addChat(mgr, id, sender, message);
                if (res == 0)
                    printf("Chat added successfully!\n");
                else if (res == -2)
                    printf("Chat ID already exists.\n");
                else
                    printf("Error adding chat.\n");
                break;
            }

            case 2:
                displayChats(mgr);
                break;

            case 3: {
                int id;
                printf("Enter Chat ID to pin: ");
                scanf("%d", &id);
                int res = pinChat(mgr, id);
                if (res == 0) printf("Chat pinned successfully.\n");
                else printf("Could not pin chat (ID not found).\n");
                break;
            }

            case 4: {
                int id;
                printf("Enter Chat ID to unpin: ");
                scanf("%d", &id);
                int res = unpinChat(mgr, id);
                if (res == 0) printf("Chat unpinned successfully.\n");
                else printf("Could not unpin chat (ID not found).\n");
                break;
            }

            case 5: {
                int id;
                printf("Enter Chat ID to delete: ");
                scanf("%d", &id);
                int res = deleteChat(mgr, id);
                if (res == 0) printf("Chat deleted successfully.\n");
                else printf("Chat ID not found.\n");
                break;
            }

            case 6:
                chatHistory(mgr);
                break;

            case 0:
                printf("Exiting program...\n");
                break;

            default:
                printf("Invalid choice! Please try again.\n");
        }

    } while (choice != 0);

    destroy_manager(mgr);
    return 0;
}

