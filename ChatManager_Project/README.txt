Pin & Unpin Chat Manager (C)
----------------------------

Files:
 - chat.h        : header declarations
 - chat.c        : function implementations
 - main.c        : demo driver
 - README.txt    : this file

Build instructions (Linux / macOS / WSL / MinGW):
  gcc -std=c11 -Wall -Wextra main.c chat.c -o chat_manager

Run:
  ./chat_manager

Behavior:
 - addChat(manager, id, sender, message) : append to normal chats
 - pinChat(manager, id)                  : remove from normal list and add to pinned heap
 - unpinChat(manager, id)                : remove from pinned heap and append to normal list
 - deleteChat(manager, id)               : delete from either list or heap
 - displayChats(manager)                 : prints pinned and normal chats
 - chatHistory(manager)                  : prints hash-table buckets with action logs

Design notes:
 - No global variables; all state lives inside ChatManager*
 - Heap is 1-indexed dynamic array; grows as needed
 - Hash table uses chaining; history strings record operations
 - Uses dynamic memory; destroy_manager frees all allocations
 - Error codes:
     0  => success
    -1  => generic error (null pointer, alloc fail)
    -2  => not found or duplicate id (contextual)
    -3  => memory error in specific operations

Customization:
 - To enable interactive menu, replace demo_run in main.c with CLI loop.
 - To persist history to file, traverse hash table and write to disk.

Author:
 - Auto-generated project scaffold (adapt as needed).
