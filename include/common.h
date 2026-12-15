#ifndef SMART_BANK_COMMON_H
#define SMART_BANK_COMMON_H

/*
 * Smart Bank Token System
 * -----------------------
 * A console based bank token / queue management project written in C.
 * The project demonstrates core data structures:
 *
 *   Circular Queue  -> regular token line (FIFO)
 *   Max Heap        -> priority lane (senior / VIP / differently-abled)
 *   Hash Table      -> customer lookup by account number
 *   Binary Search Tree -> completed token archive, sorted reports
 *   Stack           -> undo the last call / completion
 *
 * Build: Visual Studio 2019/2022 (see SmartBankTokenSystem.sln)
 */

#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define APP_NAME      "Smart Bank Token System"
#define APP_VERSION   "1.0"

#define MAX_NAME      64
#define MAX_ACCOUNT   24
#define MAX_SERVICE   40

#define NUM_COUNTERS  3
#define QUEUE_CAPACITY 500
#define HASH_SIZE      211
#define STACK_CAPACITY 200

#define DATA_DIR       "data"
#define CUSTOMER_FILE  "data/customers.txt"

#define SERVICE_COUNT  6

extern const char *SERVICE_NAMES[SERVICE_COUNT];

typedef enum {
    TOKEN_WAITING = 0,
    TOKEN_SERVING = 1,
    TOKEN_SERVED = 2,
    TOKEN_CANCELLED = 3
} TokenStatus;

typedef enum {
    ACTION_CALL = 1,
    ACTION_COMPLETE = 2
} ActionType;

typedef struct Token {
    int number;
    char name[MAX_NAME];
    char account[MAX_ACCOUNT];
    char service[MAX_SERVICE];
    int priority;
    TokenStatus status;
    int counterId;
    time_t issuedAt;
    time_t calledAt;
    time_t servedAt;
} Token;

/* ------------------------- circular queue ------------------------- */

typedef struct {
    Token **items;
    int capacity;
    int front;
    int count;
} TokenQueue;

int     queueInit(TokenQueue *queue, int capacity);
void    queueDestroy(TokenQueue *queue);
int     queueIsEmpty(const TokenQueue *queue);
int     queueCount(const TokenQueue *queue);
int     queuePush(TokenQueue *queue, Token *token);
int     queuePushFront(TokenQueue *queue, Token *token);
Token  *queuePop(TokenQueue *queue);
Token  *queueAt(const TokenQueue *queue, int index);

/* --------------------------- priority heap ------------------------- */

typedef struct {
    Token **items;
    int capacity;
    int size;
} TokenHeap;

int     heapInit(TokenHeap *heap, int capacity);
void    heapDestroy(TokenHeap *heap);
int     heapIsEmpty(const TokenHeap *heap);
int     heapCount(const TokenHeap *heap);
int     heapPush(TokenHeap *heap, Token *token);
Token  *heapPop(TokenHeap *heap);
int     heapSortedSnapshot(const TokenHeap *heap, Token **out, int maxItems);
int     tokenPriorityCompare(const Token *a, const Token *b);
int     tokenPriorityPosition(const TokenHeap *heap, const Token *token);

/* --------------------------- customer table ------------------------ */

typedef struct Customer {
    char account[MAX_ACCOUNT];
    char name[MAX_NAME];
    int visits;
    int priorityCustomer;
    struct Customer *next;
} Customer;

typedef struct {
    Customer **buckets;
    int size;
    int count;
} CustomerTable;

int       customersInit(CustomerTable *table);
void      customersDestroy(CustomerTable *table);
Customer *customersFind(CustomerTable *table, const char *account);
Customer *customersGetOrCreate(CustomerTable *table, const char *account);
int       customersLoad(CustomerTable *table, const char *path);
int       customersSave(const CustomerTable *table, const char *path);

/* ------------------------ served token BST ------------------------- */

typedef struct BSTNode {
    Token *token;
    struct BSTNode *left;
    struct BSTNode *right;
} BSTNode;

BSTNode *bstInsert(BSTNode *root, Token *token);
BSTNode *bstSearch(BSTNode *root, int number);
BSTNode *bstDelete(BSTNode *root, int number);
void     bstInorder(BSTNode *root, void (*visit)(Token *token, void *context), void *context);
void     bstDestroy(BSTNode *root);

/* ---------------------------- undo stack --------------------------- */

typedef struct {
    ActionType type;
    int tokenNumber;
    int counterId;
    time_t at;
} Action;

typedef struct {
    Action *items;
    int capacity;
    int top;
} ActionStack;

int  stackInit(ActionStack *stack, int capacity);
void stackDestroy(ActionStack *stack);
int  stackPush(ActionStack *stack, Action action);
int  stackPop(ActionStack *stack, Action *out);
int  stackIsEmpty(const ActionStack *stack);

/* ------------------------------- counters -------------------------- */

typedef struct {
    int id;
    int isOpen;
    Token *current;
    int servedCount;
    long totalServiceSeconds;
} Counter;

/* ------------------------------ console UI ------------------------- */

void uiInit(void);
void uiClear(void);
void uiPause(void);
void uiHeader(const char *subtitle);
void uiSectionTitle(const char *title);
void uiMenuRow(const char *key, const char *label);
void uiSuccess(const char *format, ...);
void uiError(const char *format, ...);
void uiWarning(const char *format, ...);
void uiInfo(const char *format, ...);
void uiTokenLabel(int number, char *buffer, int size);
void uiDuration(long seconds, char *buffer, int size);
void uiClock(time_t moment, char *buffer, int size);

void readLine(char *buffer, int size);
int  readInt(const char *prompt, int minimum, int maximum);
int  readYesNo(const char *prompt, int defaultYes);
int  sanitizeText(char *text);

/* ------------------------------- helpers --------------------------- */

int         serviceIndex(const char *name);
const char *serviceName(int index);

#endif /* SMART_BANK_COMMON_H */
