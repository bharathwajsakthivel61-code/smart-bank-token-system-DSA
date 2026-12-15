#define _CRT_SECURE_NO_WARNINGS
#include "common.h"
#include <ctype.h>

const char *SERVICE_NAMES[SERVICE_COUNT] = {
    "Cash Deposit",
    "Cash Withdrawal",
    "Account Opening",
    "Loan Enquiry",
    "Passbook Update",
    "Cheque Clearance"
};

static TokenQueue g_regular;
static TokenHeap g_priority;
static CustomerTable g_customers;
static BSTNode *g_served = NULL;
static ActionStack g_undo;
static Counter g_counters[NUM_COUNTERS];

static Token **g_tokens = NULL;
static int g_tokenCount = 0;
static int g_tokenCapacity = 0;
static int g_nextNumber = 1;

/* ================================================================== */
/*  small helpers                                                     */
/* ================================================================== */

int serviceIndex(const char *name)
{
    int i;
    for (i = 0; i < SERVICE_COUNT; ++i) {
        if (strcmp(SERVICE_NAMES[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

const char *serviceName(int index)
{
    if (index < 0 || index >= SERVICE_COUNT) {
        return "Other";
    }
    return SERVICE_NAMES[index];
}

static int accountIsValid(const char *text)
{
    int length = 0;
    if (text == NULL || text[0] == '\0') {
        return 0;
    }
    while (*text != '\0') {
        unsigned char character = (unsigned char)(*text++);
        if (!(isalnum(character) || character == '-' || character == '_')) {
            return 0;
        }
        length++;
        if (length >= MAX_ACCOUNT) {
            return 0;
        }
    }
    return length >= 3;
}

static Token *findToken(int number)
{
    int i;
    for (i = 0; i < g_tokenCount; ++i) {
        if (g_tokens[i]->number == number) {
            return g_tokens[i];
        }
    }
    return NULL;
}

static Token *tokenCreate(const char *name, const char *account,
                          const char *service, int priority)
{
    Token *token = (Token *)calloc(1, sizeof(Token));
    if (token == NULL) {
        return NULL;
    }

    token->number = g_nextNumber++;
    strncpy(token->name, name, MAX_NAME - 1);
    token->name[MAX_NAME - 1] = '\0';
    strncpy(token->account, account, MAX_ACCOUNT - 1);
    token->account[MAX_ACCOUNT - 1] = '\0';
    strncpy(token->service, service, MAX_SERVICE - 1);
    token->service[MAX_SERVICE - 1] = '\0';
    token->priority = priority ? 1 : 0;
    token->status = TOKEN_WAITING;
    token->counterId = -1;
    token->issuedAt = time(NULL);

    if (g_tokenCount == g_tokenCapacity) {
        int newCapacity = g_tokenCapacity > 0 ? g_tokenCapacity * 2 : 64;
        Token **grown = (Token **)realloc(g_tokens,
                                          (size_t)newCapacity * sizeof(Token *));
        if (grown == NULL) {
            free(token);
            return NULL;
        }
        g_tokens = grown;
        g_tokenCapacity = newCapacity;
    }
    g_tokens[g_tokenCount++] = token;
    return token;
}

static long averageServiceSeconds(void)
{
    long total = 0;
    int count = 0;
    int i;

    for (i = 0; i < NUM_COUNTERS; ++i) {
        total += g_counters[i].totalServiceSeconds;
        count += g_counters[i].servedCount;
    }
    if (count <= 0) {
        return 240; /* 4 minute default while there is no history */
    }
    total = total / count;
    if (total < 45) {
        total = 45;
    }
    if (total > 1800) {
        total = 1800;
    }
    return total;
}

static long estimatedWaitForPosition(int position)
{
    int openCounters = 0;
    int i;
    long average = averageServiceSeconds();

    for (i = 0; i < NUM_COUNTERS; ++i) {
        if (g_counters[i].isOpen) {
            openCounters++;
        }
    }
    if (openCounters < 1) {
        openCounters = 1;
    }
    if (position < 1) {
        position = 1;
    }
    return ((position - 1) / openCounters + 1) * average;
}

static int regularPosition(int number)
{
    int i;
    for (i = 0; i < queueCount(&g_regular); ++i) {
        Token *token = queueAt(&g_regular, i);
        if (token != NULL && token->number == number) {
            return i + 1;
        }
    }
    return -1;
}

static int servingCount(void)
{
    int count = 0;
    int i;
    for (i = 0; i < NUM_COUNTERS; ++i) {
        if (g_counters[i].current != NULL) {
            count++;
        }
    }
    return count;
}

static void pushUndo(ActionType type, int tokenNumber, int counterId)
{
    Action action;
    action.type = type;
    action.tokenNumber = tokenNumber;
    action.counterId = counterId;
    action.at = time(NULL);
    stackPush(&g_undo, action);
}

/* ================================================================== */
/*  console boards                                                    */
/* ================================================================== */

static void printCountersTable(void)
{
    int i;
    time_t now = time(NULL);

    printf("  %-7s %-10s %-22s %-22s %-9s\n",
           "COUNTER", "STATUS", "TOKEN", "CUSTOMER", "ELAPSED");
    printf("  ------- ---------- ---------------------- ---------------------- ---------\n");
    for (i = 0; i < NUM_COUNTERS; ++i) {
        Counter *counter = &g_counters[i];
        if (counter->current != NULL) {
            char label[16];
            char elapsed[16];
            long seconds = (long)(now - counter->current->calledAt);
            uiTokenLabel(counter->current->number, label, (int)sizeof label);
            uiDuration(seconds, elapsed, (int)sizeof elapsed);
            printf("  %-7d %-10s %-22s %-22.22s %-9s\n",
                   counter->id,
                   counter->isOpen ? "SERVING" : "CLOSED",
                   label,
                   counter->current->name,
                   elapsed);
        } else {
            printf("  %-7d %-10s %-22s %-22s %-9s\n",
                   counter->id,
                   counter->isOpen ? "IDLE" : "CLOSED",
                   "-", "-", "-");
        }
    }
}

static void printQueueHeader(void)
{
    printf("  %-4s %-8s %-22s %-22s %-10s %-9s\n",
           "#", "TOKEN", "CUSTOMER", "SERVICE", "WAITING", "EST.WAIT");
    printf("  ---- -------- ---------------------- ---------------------- ---------- ---------\n");
}

static void printQueueBoard(void)
{
    Token *priorityTokens[QUEUE_CAPACITY];
    int priorityCount;
    int i;
    time_t now = time(NULL);

    priorityCount = heapSortedSnapshot(&g_priority, priorityTokens, QUEUE_CAPACITY);

    printf("\n  PRIORITY LANE  (%d waiting)\n", priorityCount);
    if (priorityCount == 0) {
        printf("  (empty)\n");
    } else {
        printQueueHeader();
        for (i = 0; i < priorityCount; ++i) {
            Token *token = priorityTokens[i];
            char label[16];
            char waiting[16];
            char estimate[16];
            uiTokenLabel(token->number, label, (int)sizeof label);
            uiDuration((long)(now - token->issuedAt), waiting, (int)sizeof waiting);
            uiDuration(estimatedWaitForPosition(i + 1), estimate, (int)sizeof estimate);
            printf("  %-4d %-8s %-22.22s %-22.22s %-10s %-9s\n",
                   i + 1, label, token->name, token->service, waiting, estimate);
        }
    }

    printf("\n  REGULAR LANE  (%d waiting)\n", queueCount(&g_regular));
    if (queueCount(&g_regular) == 0) {
        printf("  (empty)\n");
    } else {
        printQueueHeader();
        for (i = 0; i < queueCount(&g_regular); ++i) {
            Token *token = queueAt(&g_regular, i);
            char label[16];
            char waiting[16];
            char estimate[16];
            uiTokenLabel(token->number, label, (int)sizeof label);
            uiDuration((long)(now - token->issuedAt), waiting, (int)sizeof waiting);
            uiDuration(estimatedWaitForPosition(priorityCount + i + 1),
                       estimate, (int)sizeof estimate);
            printf("  %-4d %-8s %-22.22s %-22.22s %-10s %-9s\n",
                   i + 1, label, token->name, token->service, waiting, estimate);
        }
    }
}

static void printTokenSlip(const Token *token, int position, long estimate)
{
    char label[16];
    char waitText[16];
    char stamp[64];

    uiTokenLabel(token->number, label, (int)sizeof label);
    uiDuration(estimate, waitText, (int)sizeof waitText);
    uiClock(token->issuedAt, stamp, (int)sizeof stamp);

    printf("\n  +--------------------------------------------------+\n");
    printf("  | %-48s |\n", "TOKEN ISSUED");
    printf("  +--------------------------------------------------+\n");
    printf("  | %-12s: %-34.34s |\n", "Token", label);
    printf("  | %-12s: %-34.34s |\n", "Customer", token->name);
    printf("  | %-12s: %-34.34s |\n", "Account", token->account);
    printf("  | %-12s: %-34.34s |\n", "Service", token->service);
    printf("  | %-12s: %-34.34s |\n", "Lane",
           token->priority ? "PRIORITY" : "REGULAR");
    printf("  | %-12s: %-34d |\n", "Position", position);
    printf("  | %-12s: %-34.34s |\n", "Est. wait", waitText);
    printf("  | %-12s: %-34.34s |\n", "Issued at", stamp);
    printf("  +--------------------------------------------------+\n");
}

static void printTokenDetails(const Token *token)
{
    char label[16];
    char stamp[64];
    char duration[16];
    const char *status = "UNKNOWN";

    uiTokenLabel(token->number, label, (int)sizeof label);
    switch (token->status) {
    case TOKEN_WAITING: status = "WAITING"; break;
    case TOKEN_SERVING: status = "NOW SERVING"; break;
    case TOKEN_SERVED:  status = "SERVED"; break;
    case TOKEN_CANCELLED: status = "CANCELLED"; break;
    }

    printf("\n  ----------------------------------------------\n");
    printf("  %-16s: %s\n", "Token", label);
    printf("  %-16s: %s\n", "Customer", token->name);
    printf("  %-16s: %s\n", "Account", token->account);
    printf("  %-16s: %s\n", "Service", token->service);
    printf("  %-16s: %s\n", "Lane", token->priority ? "PRIORITY" : "REGULAR");
    printf("  %-16s: %s\n", "Status", status);
    uiClock(token->issuedAt, stamp, (int)sizeof stamp);
    printf("  %-16s: %s\n", "Issued at", stamp);

    if (token->status == TOKEN_WAITING) {
        int position;
        if (token->priority) {
            position = tokenPriorityPosition(&g_priority, token);
        } else {
            int inLane = regularPosition(token->number);
            position = g_priority.size + (inLane > 0 ? inLane : 1);
        }
        uiDuration(estimatedWaitForPosition(position), duration, (int)sizeof duration);
        printf("  %-16s: %d\n", "Queue position", position);
        printf("  %-16s: %s\n", "Estimated wait", duration);
    } else if (token->status == TOKEN_SERVING) {
        uiClock(token->calledAt, stamp, (int)sizeof stamp);
        printf("  %-16s: %d\n", "Counter", token->counterId);
        printf("  %-16s: %s\n", "Called at", stamp);
        uiDuration((long)(time(NULL) - token->calledAt), duration, (int)sizeof duration);
        printf("  %-16s: %s\n", "Serving for", duration);
    } else if (token->status == TOKEN_SERVED) {
        long waited = (long)(token->calledAt - token->issuedAt);
        long service = (long)(token->servedAt - token->calledAt);
        if (waited < 0) waited = 0;
        if (service < 0) service = 0;
        uiClock(token->calledAt, stamp, (int)sizeof stamp);
        printf("  %-16s: %s\n", "Called at", stamp);
        uiClock(token->servedAt, stamp, (int)sizeof stamp);
        printf("  %-16s: %s\n", "Completed at", stamp);
        uiDuration(waited, duration, (int)sizeof duration);
        printf("  %-16s: %s\n", "Wait time", duration);
        uiDuration(service, duration, (int)sizeof duration);
        printf("  %-16s: %s\n", "Service time", duration);
        printf("  %-16s: %d\n", "Counter", token->counterId);
    }
    printf("  ----------------------------------------------\n");
}

/* ================================================================== */
/*  main flows                                                        */
/* ================================================================== */

static void issueTokenFlow(void)
{
    char account[MAX_ACCOUNT];
    char name[MAX_NAME];
    char service[MAX_SERVICE];
    Customer *customer = NULL;

    name[0] = '\0';
    Token *token;
    int priority;
    int serviceChoice;
    int position;
    long estimate;
    int i;

    uiHeader("ISSUE NEW TOKEN");

    for (;;) {
        printf("  Account number : ");
        readLine(account, (int)sizeof account);
        sanitizeText(account);
        if (accountIsValid(account)) {
            break;
        }
        uiError("Use 3-%d letters, digits, '-' or '_'.", MAX_ACCOUNT - 1);
    }

    customer = customersFind(&g_customers, account);
    if (customer != NULL) {
        printf("  Welcome back, %s!  %d previous visit%s on record.\n",
               customer->name,
               customer->visits,
               customer->visits == 1 ? "" : "s");
        strncpy(name, customer->name, MAX_NAME - 1);
        name[MAX_NAME - 1] = '\0';
    }

    if (customer == NULL || name[0] == '\0') {
        for (;;) {
            printf("  Customer name  : ");
            readLine(name, (int)sizeof name);
            sanitizeText(name);
            if (strlen(name) >= 2) {
                break;
            }
            uiError("Please enter at least 2 characters.");
        }
    }

    priority = readYesNo(
        (customer != NULL && customer->priorityCustomer)
            ? "  Priority lane (senior / VIP / differently-abled)? (Y/n): "
            : "  Priority lane (senior / VIP / differently-abled)? (y/N): ",
        customer != NULL ? customer->priorityCustomer : 0);

    printf("\n  Select service:\n");
    for (i = 0; i < SERVICE_COUNT; ++i) {
        printf("   %d. %s\n", i + 1, SERVICE_NAMES[i]);
    }
    serviceChoice = readInt("  Service number : ", 1, SERVICE_COUNT);
    strncpy(service, SERVICE_NAMES[serviceChoice - 1], MAX_SERVICE - 1);
    service[MAX_SERVICE - 1] = '\0';

    if (customer == NULL) {
        customer = customersGetOrCreate(&g_customers, account);
        if (customer == NULL) {
            uiError("Could not create the customer record.");
            return;
        }
    }
    customer->visits++;
    customer->priorityCustomer = priority;
    strncpy(customer->name, name, MAX_NAME - 1);
    customer->name[MAX_NAME - 1] = '\0';

    token = tokenCreate(name, account, service, priority);
    if (token == NULL) {
        uiError("Could not allocate a token.");
        return;
    }

    if (priority) {
        if (!heapPush(&g_priority, token)) {
            token->status = TOKEN_CANCELLED;
            uiError("The priority lane is full. Please try again.");
            return;
        }
        position = tokenPriorityPosition(&g_priority, token);
        estimate = estimatedWaitForPosition(position);
    } else {
        if (!queuePush(&g_regular, token)) {
            token->status = TOKEN_CANCELLED;
            uiError("The regular lane is full. Please try again.");
            return;
        }
        position = g_priority.size + queueCount(&g_regular);
        estimate = estimatedWaitForPosition(position);
    }

    printTokenSlip(token, position, estimate);
    uiSuccess("Token added to the %s lane.", priority ? "PRIORITY" : "REGULAR");
}

static void callNextFlow(void)
{
    int counterId;
    Counter *counter;
    Token *token;
    char label[16];
    char stamp[64];
    char waitText[16];

    uiHeader("CALL NEXT TOKEN");

    printCountersTable();
    printf("\n  Priority waiting: %d   |   Regular waiting: %d\n\n",
           g_priority.size, queueCount(&g_regular));

    counterId = readInt("  Counter number (1-3): ", 1, NUM_COUNTERS);
    counter = &g_counters[counterId - 1];

    if (counter->current != NULL) {
        char currentLabel[16];
        uiTokenLabel(counter->current->number, currentLabel, (int)sizeof currentLabel);
        uiWarning("Counter %d is already serving %s. Complete it first.",
                  counterId, currentLabel);
        return;
    }

    token = heapPop(&g_priority);
    if (token == NULL) {
        token = queuePop(&g_regular);
    }
    if (token == NULL) {
        uiInfo("No tokens are waiting. All counters are caught up.");
        return;
    }

    token->status = TOKEN_SERVING;
    token->counterId = counterId;
    token->calledAt = time(NULL);
    counter->current = token;
    pushUndo(ACTION_CALL, token->number, counterId);

    uiTokenLabel(token->number, label, (int)sizeof label);
    uiClock(token->calledAt, stamp, (int)sizeof stamp);
    uiDuration((long)(token->calledAt - token->issuedAt),
               waitText, (int)sizeof waitText);

    printf("\a");
    printf("\n  ==================================================\n");
    printf("   NOW SERVING  ->  COUNTER %d\n", counterId);
    printf("   TOKEN  %s\n", label);
    printf("   %s\n", token->name);
    printf("   %s\n", token->service);
    printf("  ==================================================\n");
    printf("   Called at %s   (waited %s)\n", stamp, waitText);
    printf("  ==================================================\n");
    uiSuccess("Please guide %s to counter %d.", token->name, counterId);
}

static void completeServiceFlow(void)
{
    int counterId;
    Counter *counter;
    Token *token;
    long waited;
    long service;
    char label[16];
    char waitText[16];
    char serviceText[16];

    uiHeader("COMPLETE SERVICE");

    printCountersTable();
    printf("\n");
    counterId = readInt("  Counter number (1-3): ", 1, NUM_COUNTERS);
    counter = &g_counters[counterId - 1];

    if (counter->current == NULL) {
        uiWarning("Counter %d is idle. Call a token first.", counterId);
        return;
    }

    token = counter->current;
    token->servedAt = time(NULL);
    if (token->servedAt < token->calledAt) {
        token->servedAt = token->calledAt;
    }
    token->status = TOKEN_SERVED;

    waited = (long)(token->calledAt - token->issuedAt);
    service = (long)(token->servedAt - token->calledAt);
    if (waited < 0) waited = 0;
    if (service < 0) service = 0;

    counter->servedCount++;
    counter->totalServiceSeconds += service;
    counter->current = NULL;
    g_served = bstInsert(g_served, token);
    pushUndo(ACTION_COMPLETE, token->number, counterId);

    uiTokenLabel(token->number, label, (int)sizeof label);
    uiDuration(waited, waitText, (int)sizeof waitText);
    uiDuration(service, serviceText, (int)sizeof serviceText);

    printf("\n  Service completed for %s (%s)\n", label, token->name);
    printf("  Waited %s  |  Service time %s  |  Counter %d\n",
           waitText, serviceText, counterId);
    uiSuccess("Counter %d is free for the next token.", counterId);
}

static void searchFlow(void)
{
    int choice;

    uiHeader("SEARCH");

    printf("  1. Search by token number\n");
    printf("  2. Search by account number\n");
    printf("  0. Back\n\n");
    choice = readInt("  Choice: ", 0, 2);
    if (choice == 0) {
        return;
    }

    if (choice == 1) {
        int number = readInt("  Token number (1-9999): ", 1, 9999);
        Token *token = findToken(number);
        if (token != NULL) {
            printTokenDetails(token);
        } else {
            uiWarning("Token T-%03d was not issued in this session.", number);
        }
    } else {
        char account[MAX_ACCOUNT];
        Customer *customer;
        int i;
        int found = 0;

        printf("  Account number: ");
        readLine(account, (int)sizeof account);
        sanitizeText(account);

        customer = customersFind(&g_customers, account);
        if (customer == NULL) {
            uiWarning("No customer found for account '%s'.", account);
            return;
        }

        printf("\n  CUSTOMER RECORD\n");
        printf("  ----------------------------------------------\n");
        printf("  %-16s: %s\n", "Name", customer->name);
        printf("  %-16s: %s\n", "Account", customer->account);
        printf("  %-16s: %d\n", "Visits", customer->visits);
        printf("  %-16s: %s\n", "Priority",
               customer->priorityCustomer ? "Yes" : "No");

        printf("\n  Tokens in this session:\n");
        for (i = 0; i < g_tokenCount; ++i) {
            if (strcmp(g_tokens[i]->account, account) == 0) {
                printTokenDetails(g_tokens[i]);
                found++;
            }
        }
        if (found == 0) {
            uiInfo("No tokens issued for this account in the current session.");
        }
    }
}

static void viewQueueFlow(void)
{
    uiHeader("LIVE QUEUE BOARD");
    printCountersTable();
    printQueueBoard();
    printf("\n  Estimated wait is based on the average service time of the counters.\n");
}

typedef struct {
    int count;
    int priorityCount;
    long waitTotal;
    long serviceTotal;
    int perService[SERVICE_COUNT];
} ReportData;

static void collectReport(Token *token, void *context)
{
    ReportData *data = (ReportData *)context;
    long waited = (long)(token->calledAt - token->issuedAt);
    long service = (long)(token->servedAt - token->calledAt);
    int index = serviceIndex(token->service);

    if (waited < 0) waited = 0;
    if (service < 0) service = 0;

    data->count++;
    data->waitTotal += waited;
    data->serviceTotal += service;
    if (token->priority) {
        data->priorityCount++;
    }
    if (index >= 0 && index < SERVICE_COUNT) {
        data->perService[index]++;
    }
}

static void reportsFlow(void)
{
    ReportData data;
    int i;
    char averageWait[16];
    char averageService[16];

    uiHeader("REPORTS & STATISTICS");

    memset(&data, 0, sizeof data);
    bstInorder(g_served, collectReport, &data);

    printf("  Total tokens issued : %d\n", g_tokenCount);
    printf("  Waiting now         : %d  (priority %d, regular %d)\n",
           g_priority.size + queueCount(&g_regular),
           g_priority.size, queueCount(&g_regular));
    printf("  Being served        : %d\n", servingCount());
    printf("  Completed           : %d\n", data.count);
    printf("  Priority completed  : %d\n", data.priorityCount);
    printf("  Customer records    : %d\n", g_customers.count);

    if (data.count > 0) {
        uiDuration(data.waitTotal / data.count, averageWait, (int)sizeof averageWait);
        uiDuration(data.serviceTotal / data.count, averageService, (int)sizeof averageService);
        printf("  Average wait        : %s\n", averageWait);
        printf("  Average service     : %s\n", averageService);
    } else {
        printf("  Average wait        : --\n");
        printf("  Average service     : --\n");
    }

    printf("\n  SERVICE BREAKDOWN\n");
    printf("  ----------------------------------------------\n");
    for (i = 0; i < SERVICE_COUNT; ++i) {
        printf("  %-20s : %d\n", SERVICE_NAMES[i], data.perService[i]);
    }

    printf("\n  COUNTER PERFORMANCE\n");
    printf("  ----------------------------------------------\n");
    printf("  %-8s %-10s %-16s\n", "COUNTER", "SERVED", "AVG SERVICE");
    for (i = 0; i < NUM_COUNTERS; ++i) {
        Counter *counter = &g_counters[i];
        char average[16];
        if (counter->servedCount > 0) {
            uiDuration(counter->totalServiceSeconds / counter->servedCount,
                       average, (int)sizeof average);
        } else {
            strcpy(average, "--");
        }
        printf("  %-8d %-10d %-16s\n", counter->id, counter->servedCount, average);
    }
}

static void undoFlow(void)
{
    Action action;

    uiHeader("UNDO LAST ACTION");

    if (!stackPop(&g_undo, &action)) {
        uiInfo("There is nothing to undo in this session.");
        return;
    }

    if (action.type == ACTION_CALL) {
        Token *token = findToken(action.tokenNumber);
        Counter *counter = &g_counters[action.counterId - 1];

        if (token == NULL || token->status != TOKEN_SERVING ||
            counter->current != token) {
            uiError("Cannot undo: the counter state has changed since that call.");
            return;
        }

        counter->current = NULL;
        token->status = TOKEN_WAITING;
        token->counterId = -1;
        token->calledAt = 0;

        if (token->priority) {
            if (!heapPush(&g_priority, token)) {
                uiError("Could not return the token to the priority lane.");
                return;
            }
        } else {
            if (!queuePushFront(&g_regular, token)) {
                uiError("Could not return the token to the regular lane.");
                return;
            }
        }
        uiSuccess("Call of T-%03d at counter %d was undone. It is waiting again.",
                  token->number, counter->id);
    } else if (action.type == ACTION_COMPLETE) {
        Token *token = findToken(action.tokenNumber);
        Counter *counter = &g_counters[action.counterId - 1];

        if (token == NULL || token->status != TOKEN_SERVED) {
            uiError("Cannot undo: the token state has changed.");
            return;
        }
        if (counter->current != NULL) {
            uiError("Cannot undo: counter %d is already serving another token.",
                    counter->id);
            return;
        }

        g_served = bstDelete(g_served, token->number);
        {
            long service = (long)(token->servedAt - token->calledAt);
            if (service < 0) service = 0;
            counter->servedCount--;
            if (counter->servedCount < 0) counter->servedCount = 0;
            counter->totalServiceSeconds -= service;
            if (counter->totalServiceSeconds < 0) {
                counter->totalServiceSeconds = 0;
            }
        }
        token->status = TOKEN_SERVING;
        token->servedAt = 0;
        counter->current = token;
        uiSuccess("Completion of T-%03d was undone. Counter %d is serving it again.",
                  token->number, counter->id);
    }
}

static void saveData(void)
{
    if (customersSave(&g_customers, CUSTOMER_FILE)) {
        uiSuccess("Customer database saved (%d records) to %s.",
                  g_customers.count, CUSTOMER_FILE);
    } else {
        uiError("Could not save the customer database to %s.", CUSTOMER_FILE);
    }
}

static void helpFlow(void)
{
    uiHeader("HELP & DSA NOTES");

    printf("  QUICK START\n");
    printf("  ----------------------------------------------\n");
    printf("   1. Issue a token (choose regular or priority lane).\n");
    printf("   2. Call the next token to a counter.\n");
    printf("   3. Complete the service when the customer is done.\n");
    printf("   4. Use the live board and reports to monitor the branch.\n");
    printf("   5. Undo can reverse the last call or completion.\n\n");

    printf("  DATA STRUCTURES USED\n");
    printf("  ----------------------------------------------\n");
    printf("   Circular Queue     Regular lane, strict FIFO order.\n");
    printf("   Max Heap           Priority lane; senior / VIP customers\n");
    printf("                      are served before regular tokens, and\n");
    printf("                      tokens of equal priority stay FIFO.\n");
    printf("   Hash Table         Customer lookup by account number\n");
    printf("                      using separate chaining.\n");
    printf("   Binary Search Tree Completed token archive; in-order\n");
    printf("                      traversal gives sorted reports.\n");
    printf("   Stack              Undo history for the last call or\n");
    printf("                      completion action.\n\n");

    printf("  TIPS\n");
    printf("  ----------------------------------------------\n");
    printf("   - Account SB1001 / SB1002 / SB1003 are sample records.\n");
    printf("   - Priority tokens are always picked before regular ones.\n");
    printf("   - Customer records are saved to %s on exit.\n", CUSTOMER_FILE);
    printf("   - The website folder contains a visual demo of the same idea.\n");
}

static void shutdownApp(void)
{
    int i;

    for (i = 0; i < g_tokenCount; ++i) {
        free(g_tokens[i]);
    }
    free(g_tokens);
    g_tokens = NULL;
    g_tokenCount = 0;
    g_tokenCapacity = 0;

    bstDestroy(g_served);
    g_served = NULL;

    queueDestroy(&g_regular);
    heapDestroy(&g_priority);
    stackDestroy(&g_undo);
    customersDestroy(&g_customers);
}

static void printMainMenu(void)
{
    uiSectionTitle("MAIN MENU");
    printf("  ----------------------------------------------------------------------\n");
    uiMenuRow("1", "Issue New Token");
    uiMenuRow("2", "Call Next Token");
    uiMenuRow("3", "Complete Service");
    uiMenuRow("4", "Search Token / Customer");
    uiMenuRow("5", "Live Queue Board");
    uiMenuRow("6", "Reports & Statistics");
    uiMenuRow("7", "Undo Last Action");
    uiMenuRow("8", "Save Customer Data");
    uiMenuRow("9", "Help / DSA Notes");
    uiMenuRow("0", "Exit");
    printf("  ----------------------------------------------------------------------\n\n");
}

int main(void)
{
    int choice;
    int i;

    uiInit();

    if (!queueInit(&g_regular, QUEUE_CAPACITY) ||
        !heapInit(&g_priority, QUEUE_CAPACITY) ||
        !customersInit(&g_customers) ||
        !stackInit(&g_undo, STACK_CAPACITY)) {
        fprintf(stderr, "Fatal: not enough memory to start the application.\n");
        return 1;
    }

    for (i = 0; i < NUM_COUNTERS; ++i) {
        g_counters[i].id = i + 1;
        g_counters[i].isOpen = 1;
        g_counters[i].current = NULL;
        g_counters[i].servedCount = 0;
        g_counters[i].totalServiceSeconds = 0;
    }

    customersLoad(&g_customers, CUSTOMER_FILE);

    uiClear();
    uiHeader("WELCOME");
    printf("  Session ready.  %d counters are open.\n", NUM_COUNTERS);
    printf("  Customer records loaded: %d\n", g_customers.count);
    uiInfo("Choose 9 from the menu for help and DSA notes.");
    printf("\n");
    uiPause();
    uiClear();

    for (;;) {
        printMainMenu();
        choice = readInt("  Enter your choice: ", 0, 9);
        uiClear();

        switch (choice) {
        case 1:
            issueTokenFlow();
            break;
        case 2:
            callNextFlow();
            break;
        case 3:
            completeServiceFlow();
            break;
        case 4:
            searchFlow();
            break;
        case 5:
            viewQueueFlow();
            break;
        case 6:
            reportsFlow();
            break;
        case 7:
            undoFlow();
            break;
        case 8:
            saveData();
            break;
        case 9:
            helpFlow();
            break;
        case 0:
            if (readYesNo("  Save customer data before exit? (Y/n): ", 1)) {
                saveData();
            }
            shutdownApp();
            uiClear();
            printf("\n  Thank you for using %s.\n\n", APP_NAME);
            return 0;
        }

        printf("\n");
        uiPause();
        uiClear();
    }
}
