#define _CRT_SECURE_NO_WARNINGS
#include "common.h"

#ifdef _WIN32
#include <direct.h>
#define MAKE_DIR(path) _mkdir(path)
#else
#include <sys/stat.h>
#define MAKE_DIR(path) mkdir(path, 0755)
#endif

/* ================================================================== */
/*  CIRCULAR QUEUE - regular token line (FIFO)                        */
/* ================================================================== */

int queueInit(TokenQueue *queue, int capacity)
{
    queue->items = (Token **)calloc((size_t)capacity, sizeof(Token *));
    if (queue->items == NULL) {
        return 0;
    }
    queue->capacity = capacity;
    queue->front = 0;
    queue->count = 0;
    return 1;
}

void queueDestroy(TokenQueue *queue)
{
    free(queue->items);
    queue->items = NULL;
    queue->capacity = 0;
    queue->front = 0;
    queue->count = 0;
}

int queueIsEmpty(const TokenQueue *queue)
{
    return queue->count == 0;
}

int queueCount(const TokenQueue *queue)
{
    return queue->count;
}

int queuePush(TokenQueue *queue, Token *token)
{
    if (queue->count >= queue->capacity) {
        return 0;
    }
    queue->items[(queue->front + queue->count) % queue->capacity] = token;
    queue->count++;
    return 1;
}

int queuePushFront(TokenQueue *queue, Token *token)
{
    if (queue->count >= queue->capacity) {
        return 0;
    }
    queue->front = (queue->front - 1 + queue->capacity) % queue->capacity;
    queue->items[queue->front] = token;
    queue->count++;
    return 1;
}

Token *queuePop(TokenQueue *queue)
{
    Token *token;
    if (queue->count == 0) {
        return NULL;
    }
    token = queue->items[queue->front];
    queue->front = (queue->front + 1) % queue->capacity;
    queue->count--;
    return token;
}

Token *queueAt(const TokenQueue *queue, int index)
{
    if (index < 0 || index >= queue->count) {
        return NULL;
    }
    return queue->items[(queue->front + index) % queue->capacity];
}

/* ================================================================== */
/*  MAX HEAP - priority lane                                          */
/*  Higher priority value wins. Within the same priority the token    */
/*  with the smaller token number (issued earlier) is served first.   */
/* ================================================================== */

int tokenPriorityCompare(const Token *a, const Token *b)
{
    if (a->priority != b->priority) {
        return a->priority - b->priority;
    }
    return b->number - a->number;
}

static void heapSwap(Token **a, Token **b)
{
    Token *temporary = *a;
    *a = *b;
    *b = temporary;
}

static void heapSiftUp(TokenHeap *heap, int index)
{
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (tokenPriorityCompare(heap->items[index], heap->items[parent]) > 0) {
            heapSwap(&heap->items[index], &heap->items[parent]);
            index = parent;
        } else {
            break;
        }
    }
}

static void heapSiftDown(TokenHeap *heap, int index)
{
    for (;;) {
        int left = index * 2 + 1;
        int right = left + 1;
        int best = index;

        if (left < heap->size &&
            tokenPriorityCompare(heap->items[left], heap->items[best]) > 0) {
            best = left;
        }
        if (right < heap->size &&
            tokenPriorityCompare(heap->items[right], heap->items[best]) > 0) {
            best = right;
        }
        if (best == index) {
            break;
        }
        heapSwap(&heap->items[index], &heap->items[best]);
        index = best;
    }
}

int heapInit(TokenHeap *heap, int capacity)
{
    heap->items = (Token **)calloc((size_t)capacity, sizeof(Token *));
    if (heap->items == NULL) {
        return 0;
    }
    heap->capacity = capacity;
    heap->size = 0;
    return 1;
}

void heapDestroy(TokenHeap *heap)
{
    free(heap->items);
    heap->items = NULL;
    heap->capacity = 0;
    heap->size = 0;
}

int heapIsEmpty(const TokenHeap *heap)
{
    return heap->size == 0;
}

int heapCount(const TokenHeap *heap)
{
    return heap->size;
}

int heapPush(TokenHeap *heap, Token *token)
{
    if (heap->size >= heap->capacity) {
        return 0;
    }
    heap->items[heap->size] = token;
    heapSiftUp(heap, heap->size);
    heap->size++;
    return 1;
}

Token *heapPop(TokenHeap *heap)
{
    Token *top;
    if (heap->size == 0) {
        return NULL;
    }
    top = heap->items[0];
    heap->size--;
    if (heap->size > 0) {
        heap->items[0] = heap->items[heap->size];
        heapSiftDown(heap, 0);
    }
    return top;
}

static int heapSnapshotCompare(const void *left, const void *right)
{
    const Token *a = *(const Token * const *)left;
    const Token *b = *(const Token * const *)right;
    return -tokenPriorityCompare(a, b);
}

int heapSortedSnapshot(const TokenHeap *heap, Token **out, int maxItems)
{
    int count = heap->size < maxItems ? heap->size : maxItems;
    int i;
    for (i = 0; i < count; ++i) {
        out[i] = heap->items[i];
    }
    qsort(out, (size_t)count, sizeof(Token *), heapSnapshotCompare);
    return count;
}

int tokenPriorityPosition(const TokenHeap *heap, const Token *token)
{
    int position = 1;
    int i;
    for (i = 0; i < heap->size; ++i) {
        if (heap->items[i] != token &&
            tokenPriorityCompare(heap->items[i], token) > 0) {
            position++;
        }
    }
    return position;
}

/* ================================================================== */
/*  CUSTOMER HASH TABLE - account number lookup (separate chaining)   */
/* ================================================================== */

static unsigned long hashAccount(const char *account)
{
    unsigned long hash = 5381;
    while (*account != '\0') {
        hash = ((hash << 5) + hash) + (unsigned char)(*account);
        account++;
    }
    return hash;
}

static void trimText(char *text)
{
    char *start = text;
    int length;
    while (*start == ' ' || *start == '\t') {
        start++;
    }
    if (start != text) {
        memmove(text, start, strlen(start) + 1);
    }
    length = (int)strlen(text);
    while (length > 0 &&
           (text[length - 1] == ' ' || text[length - 1] == '\t')) {
        text[--length] = '\0';
    }
}

int customersInit(CustomerTable *table)
{
    table->buckets = (Customer **)calloc((size_t)HASH_SIZE, sizeof(Customer *));
    if (table->buckets == NULL) {
        return 0;
    }
    table->size = HASH_SIZE;
    table->count = 0;
    return 1;
}

void customersDestroy(CustomerTable *table)
{
    int i;
    for (i = 0; i < table->size; ++i) {
        Customer *customer = table->buckets[i];
        while (customer != NULL) {
            Customer *next = customer->next;
            free(customer);
            customer = next;
        }
        table->buckets[i] = NULL;
    }
    free(table->buckets);
    table->buckets = NULL;
    table->size = 0;
    table->count = 0;
}

Customer *customersFind(CustomerTable *table, const char *account)
{
    unsigned long index;
    Customer *customer;

    if (table == NULL || account == NULL || account[0] == '\0') {
        return NULL;
    }
    index = hashAccount(account) % (unsigned long)table->size;
    customer = table->buckets[index];
    while (customer != NULL) {
        if (strcmp(customer->account, account) == 0) {
            return customer;
        }
        customer = customer->next;
    }
    return NULL;
}

Customer *customersGetOrCreate(CustomerTable *table, const char *account)
{
    unsigned long index;
    Customer *customer;

    if (table == NULL || account == NULL || account[0] == '\0') {
        return NULL;
    }

    customer = customersFind(table, account);
    if (customer != NULL) {
        return customer;
    }

    customer = (Customer *)calloc(1, sizeof(Customer));
    if (customer == NULL) {
        return NULL;
    }
    strncpy(customer->account, account, MAX_ACCOUNT - 1);
    customer->account[MAX_ACCOUNT - 1] = '\0';

    index = hashAccount(account) % (unsigned long)table->size;
    customer->next = table->buckets[index];
    table->buckets[index] = customer;
    table->count++;
    return customer;
}

int customersLoad(CustomerTable *table, const char *path)
{
    FILE *file = fopen(path, "r");
    char line[512];
    int loaded = 0;

    if (file == NULL) {
        return 0;
    }

    while (fgets(line, (int)sizeof line, file) != NULL) {
        char *fields[4];
        char *cursor;
        int fieldCount = 0;
        Customer *customer;

        trimText(line);
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }

        cursor = line;
        fields[fieldCount++] = cursor;
        while (*cursor != '\0' && fieldCount < 4) {
            if (*cursor == '|') {
                *cursor = '\0';
                fields[fieldCount++] = cursor + 1;
            }
            cursor++;
        }
        if (fieldCount < 4) {
            continue;
        }

        trimText(fields[0]);
        trimText(fields[1]);
        if (fields[0][0] == '\0') {
            continue;
        }

        customer = customersGetOrCreate(table, fields[0]);
        if (customer == NULL) {
            continue;
        }
        strncpy(customer->name, fields[1], MAX_NAME - 1);
        customer->name[MAX_NAME - 1] = '\0';
        customer->visits = atoi(fields[2]);
        customer->priorityCustomer = atoi(fields[3]) ? 1 : 0;
        loaded++;
    }

    fclose(file);
    return loaded;
}

int customersSave(const CustomerTable *table, const char *path)
{
    FILE *file = fopen(path, "w");
    int i;

    if (file == NULL) {
        MAKE_DIR(DATA_DIR);
        file = fopen(path, "w");
    }
    if (file == NULL) {
        return 0;
    }

    fprintf(file, "# %s - customer database\n", APP_NAME);
    fprintf(file, "# account|name|visits|priority\n");
    for (i = 0; i < table->size; ++i) {
        const Customer *customer = table->buckets[i];
        while (customer != NULL) {
            fprintf(file, "%s|%s|%d|%d\n",
                    customer->account,
                    customer->name,
                    customer->visits,
                    customer->priorityCustomer);
            customer = customer->next;
        }
    }
    fclose(file);
    return 1;
}

/* ================================================================== */
/*  BINARY SEARCH TREE - archive of completed tokens                  */
/* ================================================================== */

BSTNode *bstInsert(BSTNode *root, Token *token)
{
    if (root == NULL) {
        BSTNode *node = (BSTNode *)calloc(1, sizeof(BSTNode));
        if (node == NULL) {
            return NULL;
        }
        node->token = token;
        return node;
    }
    if (token->number < root->token->number) {
        root->left = bstInsert(root->left, token);
    } else if (token->number > root->token->number) {
        root->right = bstInsert(root->right, token);
    } else {
        root->token = token;
    }
    return root;
}

BSTNode *bstSearch(BSTNode *root, int number)
{
    if (root == NULL) {
        return NULL;
    }
    if (number == root->token->number) {
        return root;
    }
    if (number < root->token->number) {
        return bstSearch(root->left, number);
    }
    return bstSearch(root->right, number);
}

BSTNode *bstDelete(BSTNode *root, int number)
{
    if (root == NULL) {
        return NULL;
    }

    if (number < root->token->number) {
        root->left = bstDelete(root->left, number);
    } else if (number > root->token->number) {
        root->right = bstDelete(root->right, number);
    } else {
        if (root->left == NULL) {
            BSTNode *right = root->right;
            free(root);
            return right;
        }
        if (root->right == NULL) {
            BSTNode *left = root->left;
            free(root);
            return left;
        }
        {
            BSTNode *successor = root->right;
            while (successor->left != NULL) {
                successor = successor->left;
            }
            root->token = successor->token;
            root->right = bstDelete(root->right, successor->token->number);
        }
    }
    return root;
}

void bstInorder(BSTNode *root, void (*visit)(Token *token, void *context), void *context)
{
    if (root == NULL) {
        return;
    }
    bstInorder(root->left, visit, context);
    visit(root->token, context);
    bstInorder(root->right, visit, context);
}

void bstDestroy(BSTNode *root)
{
    if (root == NULL) {
        return;
    }
    bstDestroy(root->left);
    bstDestroy(root->right);
    free(root);
}

/* ================================================================== */
/*  STACK - undo history                                              */
/* ================================================================== */

int stackInit(ActionStack *stack, int capacity)
{
    stack->items = (Action *)calloc((size_t)capacity, sizeof(Action));
    if (stack->items == NULL) {
        return 0;
    }
    stack->capacity = capacity;
    stack->top = 0;
    return 1;
}

void stackDestroy(ActionStack *stack)
{
    free(stack->items);
    stack->items = NULL;
    stack->capacity = 0;
    stack->top = 0;
}

int stackPush(ActionStack *stack, Action action)
{
    if (stack->top >= stack->capacity) {
        return 0;
    }
    stack->items[stack->top++] = action;
    return 1;
}

int stackPop(ActionStack *stack, Action *out)
{
    if (stack->top <= 0) {
        return 0;
    }
    *out = stack->items[--stack->top];
    return 1;
}

int stackIsEmpty(const ActionStack *stack)
{
    return stack->top == 0;
}
