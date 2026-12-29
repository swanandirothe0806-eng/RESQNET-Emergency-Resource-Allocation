/* RESQNET - Smart Emergency Resource Allocation System
   Classroom simulation only, not a real dispatch system. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

struct Emergency {
    int request_id;
    char person_name[50];
    char emergency_type[50];
    int priority;                 /* 1=Critical 2=High 3=Medium 4=Low */
    struct Emergency *next;
};

struct Resource {
    int resource_id;
    char resource_name[50];
    int available;                /* 1 = free, 0 = in use */
    struct Resource *next;
};

struct Emergency *pending = NULL;    /* priority queue (linked list) */
struct Emergency *processed = NULL;  /* report (linked list) */
struct Resource *resources = NULL;   /* resource list (linked list) */

/* ---------- Input helpers ---------- */
/* reads one line of up to 49 characters; text must hold 50 */
void readText(const char *msg, char *text)
{
    printf("%s", msg);
    if (scanf(" %49[^\n]", text) != 1)
        exit(0);
    scanf("%*[^\n]");                 /* discard extra characters */
}

int readInt(const char *msg, int min, int max)
{
    char line[50], extra;
    int value;
    while (1) {
        readText(msg, line);
        if (sscanf(line, "%d %c", &value, &extra) == 1 && value >= min && value <= max)
            return value;
        printf("Invalid input. Try again.\n");
    }
}

const char *priorityName(int p)
{
    const char *names[] = {"CRITICAL", "HIGH", "MEDIUM", "LOW"};
    return names[p - 1];
}

/* ---------- Linear Search ---------- */
int emergencyExists(struct Emergency *head, int id)
{
    for (; head != NULL; head = head->next)
        if (head->request_id == id)
            return 1;
    return 0;
}

int resourceExists(int id)
{
    struct Resource *r;
    for (r = resources; r != NULL; r = r->next)
        if (r->resource_id == id)
            return 1;
    return 0;
}

/* ---------- Compatibility rules ---------- */
void toLower(const char *src, char *dest)
{
    while (*src)
        *dest++ = tolower((unsigned char)*src++);
    *dest = '\0';
}

int isCompatible(const char *emergency, const char *resource)
{
    char e[50], r[50];
    toLower(emergency, e);
    toLower(resource, r);

    if (strstr(e, "accident") || strstr(e, "medical"))
        return strstr(r, "ambulance") || strstr(r, "doctor");
    if (strstr(e, "fire"))
        return strstr(r, "fire") != NULL;
    if (strstr(e, "food"))
        return strstr(r, "food") != NULL;
    if (strstr(e, "rescue"))
        return strstr(r, "rescue") != NULL;
    return 1;                     /* other types: any resource */
}

struct Resource *findResource(const char *type)
{
    struct Resource *r;
    for (r = resources; r != NULL; r = r->next)
        if (r->available && isCompatible(type, r->resource_name))
            return r;
    return NULL;
}

/* ---------- Priority Queue with FIFO ---------- */
void enqueue(struct Emergency *node)
{
    struct Emergency **p = &pending;

    /* "<=" places the new request after older ones of equal priority */
    while (*p != NULL && (*p)->priority <= node->priority)
        p = &(*p)->next;

    node->next = *p;
    *p = node;
}

void addToReport(struct Emergency *node)
{
    struct Emergency **p = &processed;
    while (*p != NULL)
        p = &(*p)->next;
    node->next = NULL;
    *p = node;
}

/* ---------- Modules ---------- */
void registerEmergency(void)
{
    struct Emergency *node = malloc(sizeof(struct Emergency));
    if (node == NULL) {
        printf("Memory allocation failed.\n");
        return;
    }

    node->request_id = readInt("Enter Request ID: ", 1, 999999);
    if (emergencyExists(pending, node->request_id) ||
        emergencyExists(processed, node->request_id)) {
        printf("Request ID already exists!\n");
        free(node);
        return;
    }
    readText("Enter Person Name: ", node->person_name);
    readText("Enter Emergency Type: ", node->emergency_type);
    printf("Select Priority:\n1. Critical\n2. High\n3. Medium\n4. Low\n");
    node->priority = readInt("Enter Priority: ", 1, 4);

    enqueue(node);
    printf("Emergency Registered Successfully!\n");
}

void displayList(struct Emergency *head, const char *title)
{
    printf("\n--- %s ---\n", title);
    if (head == NULL) {
        printf("No requests.\n");
        return;
    }
    printf("%-8s %-15s %-20s %s\n", "ID", "Name", "Emergency", "Priority");
    for (; head != NULL; head = head->next)
        printf("%-8d %-15s %-20s %s\n", head->request_id, head->person_name,
               head->emergency_type, priorityName(head->priority));
}

void registerResource(void)
{
    struct Resource **p = &resources;
    struct Resource *node = malloc(sizeof(struct Resource));
    if (node == NULL) {
        printf("Memory allocation failed.\n");
        return;
    }

    node->resource_id = readInt("Resource ID: ", 1, 999999);
    if (resourceExists(node->resource_id)) {
        printf("Resource ID already exists!\n");
        free(node);
        return;
    }
    readText("Resource Name: ", node->resource_name);
    node->available = readInt("Availability (1=Yes, 0=No): ", 0, 1);
    node->next = NULL;

    while (*p != NULL)
        p = &(*p)->next;
    *p = node;
    printf("Resource Registered Successfully!\n");
}

void displayResources(void)
{
    struct Resource *r;
    int found = 0;

    printf("\n--- Available Resources ---\n");
    for (r = resources; r != NULL; r = r->next)
        if (r->available) {
            printf("%d - %s\n", r->resource_id, r->resource_name);
            found = 1;
        }
    if (!found)
        printf("No resources available.\n");
}

void processEmergency(void)
{
    struct Emergency *e = pending;    /* head = highest priority */
    struct Resource *r;

    if (e == NULL) {
        printf("No pending emergencies.\n");
        return;
    }
    r = findResource(e->emergency_type);
    if (r == NULL) {
        printf("No suitable resource for Request %d (%s). It stays in the queue.\n",
               e->request_id, e->emergency_type);
        return;
    }
    r->available = 0;                 /* allocate resource */
    pending = e->next;                /* dequeue */
    addToReport(e);

    printf("\n========================================\n");
    printf("          EMERGENCY PROCESSING\n");
    printf("========================================\n");
    printf("Request ID: %d\n", e->request_id);
    printf("Person: %s\n", e->person_name);
    printf("Emergency: %s\n", e->emergency_type);
    printf("Priority: %s\n", priorityName(e->priority));
    printf("Allocated Resource: %s\n", r->resource_name);
    printf("Emergency Processed Successfully!\n");
    printf("========================================\n");
}

void freeAll(void)
{
    struct Emergency *e;
    struct Resource *r;

    while (pending)   { e = pending;   pending = e->next;   free(e); }
    while (processed) { e = processed; processed = e->next; free(e); }
    while (resources) { r = resources; resources = r->next; free(r); }
}

int main(void)
{
    int choice;

    do {
        printf("\n========================================\n");
        printf("                RESQNET\n");
        printf("     EMERGENCY RESOURCE ALLOCATION\n");
        printf("========================================\n");
        printf("1. Register Emergency\n");
        printf("2. Display Pending Emergencies\n");
        printf("3. Register Resources\n");
        printf("4. Display Available Resources\n");
        printf("5. Process Next Emergency\n");
        printf("6. Display Emergency Report\n");
        printf("7. Exit\n");
        choice = readInt("Enter Your Choice: ", 1, 7);

        switch (choice) {
        case 1: registerEmergency(); break;
        case 2: displayList(pending, "Pending Emergencies"); break;
        case 3: registerResource(); break;
        case 4: displayResources(); break;
        case 5: processEmergency(); break;
        case 6: displayList(processed, "Emergency Report (Processed)"); break;
        case 7: printf("Exiting RESQNET.\n"); break;
        }
    } while (choice != 7);

    freeAll();
    return 0;
}
