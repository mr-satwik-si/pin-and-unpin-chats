#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "chat.h"

/*
    This file implements a simple Chat Manager that supports:
      - Adding chats       (linked list)
      - Pinning chats      (max-heap to store pinned chats with priority)
      - Unpinning chats    (move back to normal list)
      - Deleting chats     (from list or heap)
      - Viewing history    (hash table with chaining)
*/

/* ---------------------------------------------------------
   Utility: safe string duplicate (like strdup)
   --------------------------------------------------------- */

static char* safe_strdup(const char *s) {
    if (s == NULL) return NULL;

    /* +1 for the null terminator */
    size_t length = strlen(s) + 1;

    char *copy = (char*)malloc(length);
    if (copy != NULL) {
        memcpy(copy, s, length);
    }

    return copy;
}

/* ---------------------------------------------------------
   Hash function for history
   We use djb2 algorithm and reduce it by HASH_SIZE.
   --------------------------------------------------------- */

static unsigned int hash_fn(const char *s) {
    unsigned long hash = 5381;
    int c;

    while ((c = *s++) != 0) {
        hash = ((hash << 5) + hash) + c;  /* hash * 33 + c */
    }

    return (unsigned int)(hash % HASH_SIZE);
}

/*
    Insert a string describing an action into the history hash table.
    Example actions:
        "ADD: id=1 sender=Ram msg="Hello""
        "PIN: id=2 sender=Shyam"
*/
static void insert_history(ChatManager *mgr, const char *action) {
    if (mgr == NULL || action == NULL) return;

    unsigned int index = hash_fn(action);

    HistNode *node = (HistNode*)malloc(sizeof(HistNode));
    if (node == NULL) return;

    /* Copy the action string safely */
    strncpy(node->action, action, HIST_ENTRY_LEN - 1);
    node->action[HIST_ENTRY_LEN - 1] = '\0';

    /* Insert at the beginning of the linked list for that bucket */
    node->next = mgr->hash_table[index];
    mgr->hash_table[index] = node;
}

/* ---------------------------------------------------------
   Manager lifecycle: create and destroy
   --------------------------------------------------------- */

/* Allocate and initialize a ChatManager */
ChatManager* create_manager(void) {
    ChatManager *mgr = (ChatManager*)malloc(sizeof(ChatManager));
    if (mgr == NULL) return NULL;

    mgr->head = NULL;

    /* Heap is 1-indexed, so allocate (capacity + 1) */
    mgr->heap_capacity = DEFAULT_HEAP_CAP;
    mgr->heap = (Pinned*)calloc(mgr->heap_capacity + 1, sizeof(Pinned));
    if (mgr->heap == NULL) {
        free(mgr);
        return NULL;
    }

    mgr->heap_size = 0;

    /* Hash table for history: array of HistNode* */
    mgr->hash_table = (HistNode**)calloc(HASH_SIZE, sizeof(HistNode*));
    if (mgr->hash_table == NULL) {
        free(mgr->heap);
        free(mgr);
        return NULL;
    }

    mgr->priority_counter = 0;

    return mgr;
}

/* Free everything belonging to the manager */
void destroy_manager(ChatManager *mgr) {
    if (mgr == NULL) return;

    /* Free linked list of normal chats */
    ChatNode *current = mgr->head;
    while (current != NULL) {
        ChatNode *temp = current;
        current = current->next;
        free(temp);
    }

    /* Free heap array */
    free(mgr->heap);

    /* Free each bucket of history hash table */
    int i;
    for (i = 0; i < HASH_SIZE; i++) {
        HistNode *h = mgr->hash_table[i];
        while (h != NULL) {
            HistNode *temp = h;
            h = h->next;
            free(temp);
        }
    }

    /* Free hash table array and the manager itself */
    free(mgr->hash_table);
    free(mgr);
}

/* ---------------------------------------------------------
   Linked list operations: adding chats
   --------------------------------------------------------- */

/*
    Add a new chat at the end of the normal chat list.

    Returns:
      0   -> success
     -1   -> invalid input or memory error
     -2   -> id already exists (either in list or heap)
*/
int addChat(ChatManager *mgr, int id, const char *sender, const char *message) {
    if (mgr == NULL || sender == NULL || message == NULL) return -1;

    /* Check if id is already present in normal list */
    ChatNode *temp = mgr->head;
    while (temp != NULL) {
        if (temp->id == id) {
            return -2;  /* duplicate id */
        }
        temp = temp->next;
    }

    /* Check if id is already present in heap (pinned chats) */
    int i;
    for (i = 1; i <= mgr->heap_size; i++) {
        if (mgr->heap[i].id == id) {
            return -2;  /* duplicate id */
        }
    }

    /* Create new chat node */
    ChatNode *node = (ChatNode*)malloc(sizeof(ChatNode));
    if (node == NULL) return -1;

    node->id = id;
    strncpy(node->sender, sender, SENDER_LEN - 1);
    node->sender[SENDER_LEN - 1] = '\0';

    strncpy(node->message, message, MESSAGE_LEN - 1);
    node->message[MESSAGE_LEN - 1] = '\0';

    node->next = NULL;

    /* If list is empty, this becomes head */
    if (mgr->head == NULL) {
        mgr->head = node;
    } else {
        /* Otherwise go to end and insert there */
        ChatNode *cur = mgr->head;
        while (cur->next != NULL) {
            cur = cur->next;
        }
        cur->next = node;
    }

    /* Record in history */
    char hist[HIST_ENTRY_LEN];
    snprintf(hist, sizeof(hist),
             "ADD: id=%d sender=%s msg=\"%s\"",
             id, sender, message);
    insert_history(mgr, hist);

    return 0;
}

/* ---------------------------------------------------------
   Heap helpers for pinned chats
   We use a max-heap by priority.
   --------------------------------------------------------- */

/* Swap two Pinned structs */
static void heap_swap(Pinned *a, Pinned *b) {
    Pinned temp = *a;
    *a = *b;
    *b = temp;
}

/* Move an element up in the heap until heap property is restored */
static void heapify_up(ChatManager *mgr, int index) {
    while (index > 1) {
        int parent = index / 2;
        if (mgr->heap[parent].priority >= mgr->heap[index].priority) {
            break;
        }
        heap_swap(&mgr->heap[parent], &mgr->heap[index]);
        index = parent;
    }
}

/* Move an element down in the heap until heap property is restored */
static void heapify_down(ChatManager *mgr, int index) {
    int n = mgr->heap_size;

    while (1) {
        int left = index * 2;
        int right = index * 2 + 1;
        int largest = index;

        if (left <= n && mgr->heap[left].priority > mgr->heap[largest].priority) {
            largest = left;
        }
        if (right <= n && mgr->heap[right].priority > mgr->heap[largest].priority) {
            largest = right;
        }

        if (largest == index) {
            break;  /* already in correct place */
        }

        heap_swap(&mgr->heap[index], &mgr->heap[largest]);
        index = largest;
    }
}

/* If heap is full, double its capacity using realloc */
static int heap_ensure_capacity(ChatManager *mgr) {
    if (mgr->heap_size < mgr->heap_capacity) {
        return 0;  /* already has space */
    }

    int new_capacity = mgr->heap_capacity * 2;
    Pinned *new_heap = (Pinned*)realloc(
        mgr->heap,
        (new_capacity + 1) * sizeof(Pinned) /* +1 for 1-indexing */
    );

    if (new_heap == NULL) {
        return -1; /* memory error */
    }

    mgr->heap = new_heap;
    mgr->heap_capacity = new_capacity;

    return 0;
}

/* Check if a chat id is present in heap (pinned) */
int heap_contains(ChatManager *mgr, int id) {
    if (mgr == NULL) return 0;

    int i;
    for (i = 1; i <= mgr->heap_size; i++) {
        if (mgr->heap[i].id == id) {
            return 1;
        }
    }
    return 0;
}

/* Remove heap element at given index (1-indexed) */
int remove_from_heap_by_index(ChatManager *mgr, int index) {
    if (mgr == NULL) return -1;
    if (index < 1 || index > mgr->heap_size) return -1;

    /* If we remove the last element, just reduce size */
    if (index == mgr->heap_size) {
        mgr->heap_size--;
        return 0;
    }

    /* Move last element into the removed spot */
    mgr->heap[index] = mgr->heap[mgr->heap_size];
    mgr->heap_size--;

    /* Re-heapify from this index */
    heapify_down(mgr, index);
    heapify_up(mgr, index);

    return 0;
}

/* ---------------------------------------------------------
   Pin / Unpin / Delete operations
   --------------------------------------------------------- */

/*
    Pin a chat:
      - Find it in the normal list
      - Remove from list
      - Insert into heap with new highest priority

    Returns:
      0   -> success
     -1   -> invalid manager
     -2   -> id not found in normal list
     -3   -> memory error while pushing to heap
*/
int pinChat(ChatManager *mgr, int id) {
    if (mgr == NULL) return -1;

    ChatNode *prev = NULL;
    ChatNode *cur = mgr->head;

    /* Find the node with given id in linked list */
    while (cur != NULL && cur->id != id) {
        prev = cur;
        cur = cur->next;
    }

    if (cur == NULL) {
        return -2;  /* id not found in normal list */
    }

    /* Remove from normal list */
    if (prev == NULL) {
        /* It was the head node */
        mgr->head = cur->next;
    } else {
        prev->next = cur->next;
    }

    /* Make sure heap has space */
    if (heap_ensure_capacity(mgr) != 0) {
        /* If heap failed to grow, put node back in list */
        if (prev == NULL) {
            cur->next = mgr->head;
            mgr->head = cur;
        } else {
            cur->next = prev->next;
            prev->next = cur;
        }
        return -3;
    }

    /* Insert into heap with next priority value */
    mgr->priority_counter++;
    mgr->heap_size++;

    int index = mgr->heap_size;
    mgr->heap[index].id = cur->id;

    strncpy(mgr->heap[index].sender, cur->sender, SENDER_LEN - 1);
    mgr->heap[index].sender[SENDER_LEN - 1] = '\0';

    strncpy(mgr->heap[index].message, cur->message, MESSAGE_LEN - 1);
    mgr->heap[index].message[MESSAGE_LEN - 1] = '\0';

    mgr->heap[index].priority = mgr->priority_counter;

    /* Re-balance heap */
    heapify_up(mgr, index);

    /* Record in history */
    char hist[HIST_ENTRY_LEN];
    snprintf(hist, sizeof(hist),
             "PIN: id=%d sender=%s",
             id, mgr->heap[index].sender);
    insert_history(mgr, hist);

    /* Free the old list node (we copied data into heap) */
    free(cur);

    return 0;
}

/*
    Unpin a specific id:
      - Find it in heap
      - Remove from heap
      - Add back at tail of normal list

    Returns:
      0   -> success
     -1   -> invalid manager
     -2   -> id not present in pinned heap
     -3   -> memory allocation error
*/
int unpinChat(ChatManager *mgr, int id) {
    if (mgr == NULL) return -1;

    int index = -1;
    int i;

    /* Find pinned chat by id in heap */
    for (i = 1; i <= mgr->heap_size; i++) {
        if (mgr->heap[i].id == id) {
            index = i;
            break;
        }
    }

    if (index == -1) {
        return -2;  /* not found in heap */
    }

    /* Copy pinned chat data */
    Pinned p = mgr->heap[index];

    /* Remove from heap */
    remove_from_heap_by_index(mgr, index);

    /* Create new normal chat node */
    ChatNode *node = (ChatNode*)malloc(sizeof(ChatNode));
    if (node == NULL) return -3;

    node->id = p.id;
    strncpy(node->sender, p.sender, SENDER_LEN - 1);
    node->sender[SENDER_LEN - 1] = '\0';

    strncpy(node->message, p.message, MESSAGE_LEN - 1);
    node->message[MESSAGE_LEN - 1] = '\0';

    node->next = NULL;

    /* Append at tail of normal list */
    if (mgr->head == NULL) {
        mgr->head = node;
    } else {
        ChatNode *t = mgr->head;
        while (t->next != NULL) {
            t = t->next;
        }
        t->next = node;
    }

    /* Record in history */
    char hist[HIST_ENTRY_LEN];
    snprintf(hist, sizeof(hist),
             "UNPIN: id=%d sender=%s",
             node->id, node->sender);
    insert_history(mgr, hist);

    return 0;
}

/*
    Delete a chat completely:
      - Try to remove from normal list
      - If not found, try to remove from heap
      - Log the deletion in history

    Returns:
      0   -> success (deleted from list or heap)
     -1   -> invalid manager
     -2   -> id not found anywhere
*/
int deleteChat(ChatManager *mgr, int id) {
    if (mgr == NULL) return -1;

    int found = 0;

    /* First try to delete from normal list */
    ChatNode *prev = NULL;
    ChatNode *cur = mgr->head;

    while (cur != NULL) {
        if (cur->id == id) {
            found = 1;
            if (prev == NULL) {
                mgr->head = cur->next;
            } else {
                prev->next = cur->next;
            }
            free(cur);
            break;
        }
        prev = cur;
        cur = cur->next;
    }

    /* If not in list, try in heap */
    int i;
    if (!found) {
        for (i = 1; i <= mgr->heap_size; i++) {
            if (mgr->heap[i].id == id) {
                remove_from_heap_by_index(mgr, i);
                found = 1;
                break;
            }
        }
    }

    if (!found) {
        return -2; /* nothing to delete */
    }

    /* Record in history */
    char hist[HIST_ENTRY_LEN];
    snprintf(hist, sizeof(hist), "DELETE: id=%d", id);
    insert_history(mgr, hist);

    return 0;
}

/* ---------------------------------------------------------
   Display functions
   --------------------------------------------------------- */

/*
    Display all pinned and normal chats in a nice format.
    Pinned chats are shown in descending order of priority.
*/
int displayChats(ChatManager *mgr) {
    if (mgr == NULL) return -1;

    printf("\n========== Chats ==========\n");

    /* ----- Pinned chats ----- */
    printf("Pinned Chats (highest priority first):\n");
    if (mgr->heap_size == 0) {
        printf("  (none)\n");
    } else {
        /* We don't want to destroy the heap,
           so we copy it into a temporary array and sort that. */

        int n = mgr->heap_size;
        Pinned *temp = (Pinned*)malloc(sizeof(Pinned) * n);
        if (temp == NULL) return -1;

        int i, j;
        for (i = 0; i < n; i++) {
            temp[i] = mgr->heap[i + 1];  /* because heap is 1-indexed */
        }

        /* Simple selection sort on priority (descending) */
        for (i = 0; i < n; i++) {
            int max_index = i;
            for (j = i + 1; j < n; j++) {
                if (temp[j].priority > temp[max_index].priority) {
                    max_index = j;
                }
            }
            if (max_index != i) {
                Pinned t = temp[i];
                temp[i] = temp[max_index];
                temp[max_index] = t;
            }
        }

        /* Print the sorted pinned chats */
        for (i = 0; i < n; i++) {
            printf("  [PINNED] id=%d sender=%s : %s\n",
                   temp[i].id, temp[i].sender, temp[i].message);
        }

        free(temp);
    }

    /* ----- Normal chats ----- */
    printf("\nNormal Chats (in insertion/arrival order):\n");
    if (mgr->head == NULL) {
        printf("  (none)\n");
    } else {
        ChatNode *t = mgr->head;
        while (t != NULL) {
            printf("  id=%d sender=%s : %s\n",
                   t->id, t->sender, t->message);
            t = t->next;
        }
    }

    printf("===========================\n");
    return 0;
}

/*
    Print the entire history table (hash buckets)
    This shows all actions stored (ADD, PIN, UNPIN, DELETE)
    and how they are distributed in the hash table.
*/
int chatHistory(ChatManager *mgr) {
    if (mgr == NULL) return -1;

    printf("\n===== Chat History (hash buckets) =====\n");

    int i;
    for (i = 0; i < HASH_SIZE; i++) {
        printf("[%03d]: ", i);

        HistNode *h = mgr->hash_table[i];
        if (h == NULL) {
            printf("NULL\n");
        } else {
            while (h != NULL) {
                printf("%s -> ", h->action);
                h = h->next;
            }
            printf("NULL\n");
        }
    }

    printf("======================================\n");
    return 0;
}
