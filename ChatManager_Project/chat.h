#ifndef CHAT_H
#define CHAT_H

#define SENDER_LEN 50
#define MESSAGE_LEN 200
#define HIST_ENTRY_LEN 256
#define DEFAULT_HEAP_CAP 50
#define HASH_SIZE 101   /* prime for better distribution */

typedef struct ChatNode {
    int id;
    char sender[SENDER_LEN];
    char message[MESSAGE_LEN];
    struct ChatNode *next;
} ChatNode;

typedef struct Pinned {
    int id;
    char sender[SENDER_LEN];
    char message[MESSAGE_LEN];
    int priority; /* higher = popped first */
} Pinned;

typedef struct HistNode {
    char action[HIST_ENTRY_LEN];
    struct HistNode *next;
} HistNode;

typedef struct ChatManager {
    ChatNode *head;   /* normal chats linked list */
    Pinned *heap;     /* dynamic array for max-heap, 1-indexed */
    int heap_size;
    int heap_capacity;
    HistNode **hash_table; /* array of pointers length HASH_SIZE */
    int priority_counter;  /* increments when pinning to assign priority */
} ChatManager;

/* create/destroy manager */
ChatManager* create_manager(void);
void destroy_manager(ChatManager *mgr);

/* primary operations */
int addChat(ChatManager *mgr, int id, const char *sender, const char *message);
int displayChats(ChatManager *mgr); /* returns 0 on success */
int pinChat(ChatManager *mgr, int id);
int unpinChat(ChatManager *mgr, int id); /* unpin specific id */
int deleteChat(ChatManager *mgr, int id);
int chatHistory(ChatManager *mgr); /* prints hash table */

/* helpers (not required to be public but handy for testing) */
int heap_contains(ChatManager *mgr, int id); /* 1 if pinned */
int remove_from_heap_by_index(ChatManager *mgr, int idx); /* 0 ok */

#endif /* CHAT_H */
