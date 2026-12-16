#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define AIRCRAFT_FILE "aircraft.txt"
#define LOG_FILE "flights.dat"
#define VIRUS_CHECKLIST_FILE "virus_sw80.txt"
#define CATEGORY_COUNT 3

#define ENQUEUE_OK 1
#define ENQUEUE_UNSAFE 0
#define ENQUEUE_NO_MEMORY -1

/* ---------- data structures ---------- */

typedef struct AircraftNode {
    char category[20];
    char name[40];
    char checklist_file[60];
    struct AircraftNode *next;
} AircraftNode;

typedef struct ChecklistNode {
    int checkpoint_id;
    char description[100];
    int status;
    struct ChecklistNode *next;
} ChecklistNode;

typedef struct {
    char flight_id[15];
    char aircraft[30];
    char pilot_name[50];
    char route[30];
    char clearance_status[20];
    char timestamp[30];
} FlightRecord;

typedef struct QueueNode {
    FlightRecord data;
    struct QueueNode *next;
} QueueNode;

typedef struct {
    QueueNode *front;
    QueueNode *rear;
} RunwayQueue;

void free_aircraft(AircraftNode *head);
void free_checklist(ChecklistNode *head);

/* ---------- aircraft database (linked list) ---------- */

int create_default_aircraft(const char *filename)
{
    FILE *fp = fopen(filename, "w");

    if (fp == NULL) {
        printf("Error: could not create %s\n", filename);
        return 0;
    }

    fprintf(fp, "Trainer|VIRUS SW 80|%s\n", VIRUS_CHECKLIST_FILE);

    fclose(fp);
    return 1;
}

AircraftNode *load_aircraft(const char *filename)
{
    FILE *fp = fopen(filename, "r");
    AircraftNode *head = NULL;
    AircraftNode *tail = NULL;
    char line[200];

    if (fp == NULL) {
        printf("%s not found. Creating a default aircraft list...\n", filename);
        if (!create_default_aircraft(filename)) {
            return NULL;
        }
        fp = fopen(filename, "r");
        if (fp == NULL) {
            printf("Error: could not open %s\n", filename);
            return NULL;
        }
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        char category[20];
        char name[40];
        char file[60];
        AircraftNode *node;

        if (sscanf(line, "%19[^|]|%39[^|]|%59[^\r\n]", category, name, file) != 3) {
            continue;
        }

        node = (AircraftNode *)malloc(sizeof(AircraftNode));
        if (node == NULL) {
            printf("Error: out of memory while loading aircraft list\n");
            free_aircraft(head);
            fclose(fp);
            return NULL;
        }

        strcpy(node->category, category);
        strcpy(node->name, name);
        strcpy(node->checklist_file, file);
        node->next = NULL;

        if (head == NULL) {
            head = node;
        } else {
            tail->next = node;
        }
        tail = node;
    }

    fclose(fp);
    return head;
}

int count_in_category(AircraftNode *head, const char *category)
{
    int count = 0;
    AircraftNode *current = head;

    while (current != NULL) {
        if (strcmp(current->category, category) == 0) {
            count++;
        }
        current = current->next;
    }
    return count;
}

/* position starts at 1 and counts only the aircraft in that category */
AircraftNode *get_in_category(AircraftNode *head, const char *category, int position)
{
    int seen = 0;
    AircraftNode *current = head;

    while (current != NULL) {
        if (strcmp(current->category, category) == 0) {
            seen++;
            if (seen == position) {
                return current;
            }
        }
        current = current->next;
    }
    return NULL;
}

void display_in_category(AircraftNode *head, const char *category)
{
    int number = 1;
    AircraftNode *current = head;

    printf("\n%s aircraft:\n", category);
    while (current != NULL) {
        if (strcmp(current->category, category) == 0) {
            printf(" %d. %s\n", number, current->name);
            number++;
        }
        current = current->next;
    }
}

void free_aircraft(AircraftNode *head)
{
    AircraftNode *temp;

    while (head != NULL) {
        temp = head;
        head = head->next;
        free(temp);
    }
}

/* ---------- checklist (linked list) ---------- */

const char *virus_checks[] = {
    "Cockpit: Instruments and instrument panel in good condition",
    "Cockpit: Battery disconnection ring in slot",
    "Cockpit: All switches OFF",
    "Cockpit: Master Switch ON, Gene Fail light ON",
    "Cockpit: All instruments set to initial setting",
    "Cockpit: Pitot static lines and cables connected and in position",
    "Cockpit: Main wing spar connection, bolts and nuts in position",
    "Cockpit: Safety belts undamaged",
    "Cockpit: Avionics ON, fuel sufficient for sortie, Fuel CB in, no leak at gascolator",
    "Cockpit: Elevator trim travel checked and set to neutral",
    "Cockpit: Avionics and Master switch OFF",
    "Cockpit: Flaps handle down, full deflection checked, back to 0 position",
    "Cockpit: Emergency Parachute Release Handle safety pin IN",
    "External: Cowling fasteners and screws in place, cowling undamaged",
    "External: Spinner dome undamaged, bolts and nuts in place",
    "External: Propeller clean, no damage or cracks, bolts and nuts secure",
    "External: Nose undercarriage undamaged, hydraulic line secure, no leaks",
    "External: Nose tyre has no cuts, cracks or creep",
    "External: RH engine cowling, coolant level at least half way, exhaust pipes free of cracks",
    "External: Right wing leading edge undamaged and clean, pitot tube secure and not blocked",
    "External: Right wing tip surface and nav/strobe lights OK, no play in wing",
    "External: Right wing trailing edge undamaged, flaperon moves freely, no play",
    "External: Right undercarriage undamaged, hydraulic pipes and tyre OK, no leaks or creep",
    "External: Parachute self adhesive tape in position, no separation or damage",
    "External: Tail boom free of damage and cracks",
    "External: Horizontal tail has no cracks, hinges no play, central screw secure",
    "External: Elevator smooth, moves freely up and down, no sideways play",
    "External: Vertical tail has no cracks, hinges no play, rudder cable ends intact",
    "External: Fuel tank cap secure",
    "External: Antenna firmly attached",
    "External: Left undercarriage undamaged, hydraulic pipes and tyre OK, no leaks or creep",
    "External: Left wing trailing edge undamaged, flaperon moves freely, no play",
    "External: Left wing tip surface and nav/strobe lights OK, no play in wing",
    "External: Left wing leading edge surface clean, no cracks",
    "Vital: Parachute safety pin removed",
    "Vital: Flaps set for take off (Flaps 1 or 2 per runway length and wind)",
    "Vital: Trimmer in neutral position",
    "Vital: Choke fully forward",
    "Vital: Fuel valve open, fuel quantity adequate",
    "Vital: Landing light ON",
    "Vital: Master, Avionics and Magneto switches ON",
    "Vital: Flight instruments serviceable, altimeter at field elevation, back to QNH, note correction",
    "Vital: Engine parameters callout",
    "Vital: Oil Pr, Oil Temp, CT 1 and 2, EGT 1 and 2, Fuel Qty checked",
    "Vital: Controls full and free, no fouling or grinding noise",
    "Vital: Harness tight, door closed and locked, confirmed with copilot",
    "Vital: Wind direction and speed checked",
    "Vital: Note time, give RT call for line up"
};

int create_default_checklist(const char *filename)
{
    FILE *fp;
    int i;
    int total = (int)(sizeof(virus_checks) / sizeof(virus_checks[0]));

    if (strcmp(filename, VIRUS_CHECKLIST_FILE) != 0) {
        printf("There is no built-in checklist for %s.\n", filename);
        return 0;
    }

    fp = fopen(filename, "w");
    if (fp == NULL) {
        printf("Error: could not create %s\n", filename);
        return 0;
    }

    for (i = 0; i < total; i++) {
        fprintf(fp, "%d|%s|0\n", i + 1, virus_checks[i]);
    }

    fclose(fp);
    printf("Created %s with the VIRUS SW 80 checks.\n", filename);
    return 1;
}

ChecklistNode *load_checklist(const char *filename)
{
    FILE *fp = fopen(filename, "r");
    ChecklistNode *head = NULL;
    ChecklistNode *tail = NULL;
    char line[200];

    if (fp == NULL) {
        printf("%s not found.\n", filename);
        if (!create_default_checklist(filename)) {
            return NULL;
        }
        fp = fopen(filename, "r");
        if (fp == NULL) {
            printf("Error: could not open %s\n", filename);
            return NULL;
        }
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        int id;
        int status;
        char desc[100];
        ChecklistNode *node;

        if (sscanf(line, "%d|%99[^|]|%d", &id, desc, &status) != 3) {
            continue;
        }

        node = (ChecklistNode *)malloc(sizeof(ChecklistNode));
        if (node == NULL) {
            printf("Error: out of memory while loading checklist\n");
            free_checklist(head);
            fclose(fp);
            return NULL;
        }

        node->checkpoint_id = id;
        strcpy(node->description, desc);
        node->status = (status == 1) ? 1 : 0;
        node->next = NULL;

        if (head == NULL) {
            head = node;
        } else {
            tail->next = node;
        }
        tail = node;
    }

    fclose(fp);
    return head;
}

void display_checklist(ChecklistNode *head)
{
    ChecklistNode *current = head;

    printf("\n%-4s %-10s %s\n", "ID", "Status", "Checkpoint");
    printf("---------------------------------------------\n");

    while (current != NULL) {
        printf("%-4d %-10s %s\n",
               current->checkpoint_id,
               current->status == 1 ? "VERIFIED" : "PENDING",
               current->description);
        current = current->next;
    }
}

/* returns 0 if not found, 1 if verified now, 2 if it was already verified */
int verify_checkpoint(ChecklistNode *head, int id)
{
    ChecklistNode *current = head;

    while (current != NULL) {
        if (current->checkpoint_id == id) {
            if (current->status == 1) {
                return 2;
            }
            current->status = 1;
            return 1;
        }
        current = current->next;
    }
    return 0;
}

int all_verified(ChecklistNode *head)
{
    ChecklistNode *current = head;

    if (head == NULL) {
        return 0;
    }

    while (current != NULL) {
        if (current->status != 1) {
            return 0;
        }
        current = current->next;
    }
    return 1;
}

int count_checkpoints(ChecklistNode *head)
{
    int count = 0;
    ChecklistNode *current = head;

    while (current != NULL) {
        count++;
        current = current->next;
    }
    return count;
}

int count_pending(ChecklistNode *head)
{
    int count = 0;
    ChecklistNode *current = head;

    while (current != NULL) {
        if (current->status != 1) {
            count++;
        }
        current = current->next;
    }
    return count;
}

void reset_checklist(ChecklistNode *head)
{
    ChecklistNode *current = head;

    while (current != NULL) {
        current->status = 0;
        current = current->next;
    }
}

void free_checklist(ChecklistNode *head)
{
    ChecklistNode *temp;

    while (head != NULL) {
        temp = head;
        head = head->next;
        free(temp);
    }
}

/* ---------- runway queue ---------- */

void init_queue(RunwayQueue *q)
{
    q->front = NULL;
    q->rear = NULL;
}

int is_queue_empty(RunwayQueue *q)
{
    return q->front == NULL;
}

/* the safety gate lives here: no verified checklist, no enqueue */
int enqueue(RunwayQueue *q, const FlightRecord *record, ChecklistNode *checklist)
{
    QueueNode *node;

    if (!all_verified(checklist)) {
        return ENQUEUE_UNSAFE;
    }

    node = (QueueNode *)malloc(sizeof(QueueNode));
    if (node == NULL) {
        return ENQUEUE_NO_MEMORY;
    }

    node->data = *record;
    node->next = NULL;

    if (q->rear == NULL) {
        q->front = node;
        q->rear = node;
    } else {
        q->rear->next = node;
        q->rear = node;
    }
    return ENQUEUE_OK;
}

/* out can be NULL if the caller only wants the node removed */
int dequeue(RunwayQueue *q, FlightRecord *out)
{
    QueueNode *temp;

    if (q->front == NULL) {
        return 0;
    }

    temp = q->front;
    if (out != NULL) {
        *out = temp->data;
    }

    q->front = temp->next;
    if (q->front == NULL) {
        q->rear = NULL;
    }

    free(temp);
    return 1;
}

int peek_queue(RunwayQueue *q, FlightRecord *out)
{
    if (q->front == NULL) {
        return 0;
    }
    *out = q->front->data;
    return 1;
}

int is_flight_in_queue(RunwayQueue *q, const char *flight_id)
{
    QueueNode *current = q->front;

    while (current != NULL) {
        if (strcmp(current->data.flight_id, flight_id) == 0) {
            return 1;
        }
        current = current->next;
    }
    return 0;
}

int queue_length(RunwayQueue *q)
{
    int count = 0;
    QueueNode *current = q->front;

    while (current != NULL) {
        count++;
        current = current->next;
    }
    return count;
}

void display_queue(RunwayQueue *q)
{
    QueueNode *current = q->front;
    int position = 1;

    if (current == NULL) {
        printf("\nThe runway queue is empty.\n");
        return;
    }

    printf("\n%-4s %-14s %-14s %-18s %-18s %s\n",
           "Pos", "Flight ID", "Aircraft", "Pilot", "Route", "Status");
    printf("--------------------------------------------------------------------------------------\n");

    while (current != NULL) {
        printf("%-4d %-14s %-14.14s %-18.18s %-18.18s %s\n",
               position,
               current->data.flight_id,
               current->data.aircraft,
               current->data.pilot_name,
               current->data.route,
               current->data.clearance_status);
        current = current->next;
        position++;
    }
}

void free_queue(RunwayQueue *q)
{
    while (dequeue(q, NULL)) {
        /* keep removing until the queue is empty */
    }
}

/* ---------- file handling ---------- */

void get_timestamp(char *buffer, int size)
{
    time_t now = time(NULL);
    struct tm *info = localtime(&now);

    if (info == NULL) {
        snprintf(buffer, size, "unknown");
        return;
    }
    strftime(buffer, size, "%Y-%m-%d %H:%M:%S", info);
}

int append_record(const FlightRecord *record)
{
    FILE *fp = fopen(LOG_FILE, "ab+");

    if (fp == NULL) {
        printf("Error: could not open %s\n", LOG_FILE);
        return 0;
    }

    if (fwrite(record, sizeof(FlightRecord), 1, fp) != 1) {
        printf("Error: could not write to %s\n", LOG_FILE);
        fclose(fp);
        return 0;
    }

    fclose(fp);
    return 1;
}

long read_all_records(void)
{
    FILE *fp = fopen(LOG_FILE, "rb");
    FlightRecord record;
    long count = 0;

    if (fp == NULL) {
        printf("\nNo audit log yet. Clear a flight for takeoff first.\n");
        return 0;
    }

    printf("\n%-4s %-14s %-14s %-16s %-16s %-9s %s\n",
           "No.", "Flight ID", "Aircraft", "Pilot", "Route", "Status", "Time");
    printf("-----------------------------------------------------------------------------------------------------\n");

    while (fread(&record, sizeof(FlightRecord), 1, fp) == 1) {
        count++;
        printf("%-4ld %-14s %-14.14s %-16.16s %-16.16s %-9s %s\n",
               count,
               record.flight_id,
               record.aircraft,
               record.pilot_name,
               record.route,
               record.clearance_status,
               record.timestamp);
    }

    fclose(fp);

    if (count == 0) {
        printf("The audit log is empty.\n");
    }
    return count;
}

long count_records(void)
{
    FILE *fp = fopen(LOG_FILE, "rb");
    long size;

    if (fp == NULL) {
        return 0;
    }

    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return 0;
    }

    size = ftell(fp);
    fclose(fp);

    if (size < 0) {
        return 0;
    }
    return size / (long)sizeof(FlightRecord);
}

/* index starts at 0, offset = index * sizeof(FlightRecord) */
int read_record_at(long index, FlightRecord *record)
{
    FILE *fp;
    long offset;
    int ok;

    if (index < 0) {
        return 0;
    }

    fp = fopen(LOG_FILE, "rb");
    if (fp == NULL) {
        return 0;
    }

    offset = index * (long)sizeof(FlightRecord);
    if (fseek(fp, offset, SEEK_SET) != 0) {
        fclose(fp);
        return 0;
    }

    ok = (fread(record, sizeof(FlightRecord), 1, fp) == 1);
    fclose(fp);
    return ok;
}

int update_record_at(long index, const FlightRecord *record)
{
    FILE *fp;
    long offset;
    long file_size;

    if (index < 0) {
        return 0;
    }

    /* rb+ is used here because append mode cannot overwrite in the middle */
    fp = fopen(LOG_FILE, "rb+");
    if (fp == NULL) {
        return 0;
    }

    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return 0;
    }
    file_size = ftell(fp);

    offset = index * (long)sizeof(FlightRecord);
    if (file_size < 0 || offset + (long)sizeof(FlightRecord) > file_size) {
        fclose(fp);
        return 0;
    }

    if (fseek(fp, offset, SEEK_SET) != 0) {
        fclose(fp);
        return 0;
    }

    if (fwrite(record, sizeof(FlightRecord), 1, fp) != 1) {
        fclose(fp);
        return 0;
    }

    fclose(fp);
    return 1;
}

void print_record(const FlightRecord *record)
{
    printf("  Flight ID : %s\n", record->flight_id);
    printf("  Aircraft  : %s\n", record->aircraft);
    printf("  Pilot     : %s\n", record->pilot_name);
    printf("  Route     : %s\n", record->route);
    printf("  Status    : %s\n", record->clearance_status);
    printf("  Time      : %s\n", record->timestamp);
}

/* ---------- menu and main ---------- */


const char *categories[CATEGORY_COUNT] = {"Trainer", "Transport", "Fighter"};

/* reads one line, removes the newline, throws away anything that does not fit */
int read_line(char *buffer, int size)
{
    int len;
    int c;

    if (fgets(buffer, size, stdin) == NULL) {
        buffer[0] = '\0';
        return 0;
    }

    len = (int)strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
    } else {
        while ((c = getchar()) != '\n' && c != EOF) {
        }
    }
    return 1;
}

/* returns the number in the text, or -1 if it is not a valid number */
int parse_number(const char *text)
{
    char *end;
    long value = strtol(text, &end, 10);

    if (end == text) {
        return -1;
    }
    while (*end == ' ') {
        end++;
    }
    if (*end != '\0') {
        return -1;
    }
    if (value < 0 || value > 1000000) {
        return -1;
    }
    return (int)value;
}

int ask_number(const char *prompt)
{
    char line[50];

    printf("%s", prompt);
    if (!read_line(line, sizeof(line))) {
        return -1;
    }
    return parse_number(line);
}

void print_menu(AircraftNode *current, ChecklistNode *checklist, RunwayQueue *queue)
{
    printf("\n========== FLIGHT LOG & PRE-FLIGHT CHECKLIST MANAGER ==========\n");
    if (current == NULL) {
        printf("Aircraft: none selected    Flights in queue: %d\n", queue_length(queue));
    } else {
        int total = count_checkpoints(checklist);
        int done = total - count_pending(checklist);
        printf("Aircraft: %s (%s)\n", current->name, current->category);
        printf("Checklist: %d/%d verified    Flights in queue: %d\n",
               done, total, queue_length(queue));
    }
    printf("---------------------------------------------------------------\n");
    printf("  1. Select aircraft\n");
    printf("  2. View pre-flight checklist\n");
    printf("  3. Run checklist step by step\n");
    printf("  4. Verify a single checkpoint\n");
    printf("  5. Reset checklist\n");
    printf("  6. Add flight to runway queue\n");
    printf("  7. Clear next flight for takeoff\n");
    printf("  8. View runway queue\n");
    printf("  9. View audit log\n");
    printf(" 10. Look up a log record by number\n");
    printf(" 11. Update a log record by number\n");
    printf("  0. Exit\n");
    printf("Choice: ");
}

int aircraft_is_selected(AircraftNode *current)
{
    if (current == NULL) {
        printf("\nSelect an aircraft first (option 1).\n");
        return 0;
    }
    return 1;
}

void select_aircraft(AircraftNode *db, AircraftNode **current, ChecklistNode **checklist)
{
    int i;
    int cat;
    int count;
    int pick;
    AircraftNode *chosen;
    ChecklistNode *loaded;

    printf("\nAircraft categories:\n");
    for (i = 0; i < CATEGORY_COUNT; i++) {
        printf(" %d. %s (%d aircraft)\n", i + 1, categories[i],
               count_in_category(db, categories[i]));
    }

    cat = ask_number("Select category (0 to cancel): ");
    if (cat == 0) {
        return;
    }
    if (cat < 1 || cat > CATEGORY_COUNT) {
        printf("Invalid category.\n");
        return;
    }

    count = count_in_category(db, categories[cat - 1]);
    if (count == 0) {
        printf("\nNo %s aircraft added yet. Add a line for it in %s.\n",
               categories[cat - 1], AIRCRAFT_FILE);
        return;
    }

    display_in_category(db, categories[cat - 1]);
    pick = ask_number("Select aircraft (0 to cancel): ");
    if (pick == 0) {
        return;
    }
    if (pick < 1 || pick > count) {
        printf("Invalid aircraft number.\n");
        return;
    }

    chosen = get_in_category(db, categories[cat - 1], pick);

    loaded = load_checklist(chosen->checklist_file);
    if (loaded == NULL) {
        printf("Could not load checkpoints from %s. Aircraft not changed.\n",
               chosen->checklist_file);
        return;
    }

    free_checklist(*checklist);
    *checklist = loaded;
    *current = chosen;
    reset_checklist(*checklist);

    printf("\n%s selected. %d checkpoints loaded from %s.\n",
           chosen->name, count_checkpoints(*checklist), chosen->checklist_file);
}

void run_checklist(ChecklistNode *checklist)
{
    ChecklistNode *current = checklist;
    char line[50];
    int pending = count_pending(checklist);

    if (pending == 0) {
        printf("\nEvery checkpoint is already verified.\n");
        return;
    }

    printf("\n%d checkpoint(s) to go through.\n", pending);
    printf("Press Enter or y to verify, n to leave it pending, q to stop.\n\n");

    while (current != NULL) {
        if (current->status != 1) {
            printf("[%d] %s (y/n/q): ", current->checkpoint_id, current->description);
            if (!read_line(line, sizeof(line))) {
                printf("\n");
                return;
            }
            if (line[0] == 'q' || line[0] == 'Q') {
                break;
            }
            if (line[0] == '\0' || line[0] == 'y' || line[0] == 'Y') {
                current->status = 1;
            }
        }
        current = current->next;
    }

    pending = count_pending(checklist);
    if (pending == 0) {
        printf("\nChecklist complete. All checkpoints verified.\n");
    } else {
        printf("\n%d checkpoint(s) still pending.\n", pending);
    }
}

void verify_menu(ChecklistNode *checklist)
{
    int id;
    int result;

    display_checklist(checklist);
    id = ask_number("\nEnter checkpoint ID to verify: ");

    if (id < 0) {
        printf("Invalid input.\n");
        return;
    }

    result = verify_checkpoint(checklist, id);
    if (result == 1) {
        printf("Checkpoint %d verified.\n", id);
    } else if (result == 2) {
        printf("Checkpoint %d was already verified.\n", id);
    } else {
        printf("No checkpoint with ID %d.\n", id);
    }
}

void add_flight(RunwayQueue *queue, ChecklistNode *checklist, AircraftNode *current)
{
    FlightRecord record;
    int result;

    if (!all_verified(checklist)) {
        printf("\nACCESS DENIED: the pre-flight checklist is not complete.\n");
        printf("%d checkpoint(s) still pending.\n", count_pending(checklist));
        return;
    }

    memset(&record, 0, sizeof(record));

    printf("\nFlight ID (max 14 characters): ");
    read_line(record.flight_id, sizeof(record.flight_id));
    if (record.flight_id[0] == '\0') {
        printf("Flight ID cannot be empty.\n");
        return;
    }
    if (is_flight_in_queue(queue, record.flight_id)) {
        printf("Flight %s is already in the queue.\n", record.flight_id);
        return;
    }

    printf("Pilot name (max 49 characters): ");
    read_line(record.pilot_name, sizeof(record.pilot_name));
    if (record.pilot_name[0] == '\0') {
        printf("Pilot name cannot be empty.\n");
        return;
    }

    printf("Route (max 29 characters): ");
    read_line(record.route, sizeof(record.route));
    if (record.route[0] == '\0') {
        printf("Route cannot be empty.\n");
        return;
    }

    strcpy(record.aircraft, current->name);
    strcpy(record.clearance_status, "CLEARED");
    get_timestamp(record.timestamp, sizeof(record.timestamp));

    result = enqueue(queue, &record, checklist);
    if (result == ENQUEUE_OK) {
        printf("\nFlight %s (%s) added to the runway queue (position %d).\n",
               record.flight_id, record.aircraft, queue_length(queue));
        reset_checklist(checklist);
        printf("Checklist reset for the next aircraft.\n");
    } else if (result == ENQUEUE_UNSAFE) {
        printf("\nACCESS DENIED: the pre-flight checklist is not complete.\n");
    } else {
        printf("\nError: out of memory, flight was not added.\n");
    }
}

void clear_flight(RunwayQueue *queue)
{
    FlightRecord record;

    if (!peek_queue(queue, &record)) {
        printf("\nThe runway queue is empty.\n");
        return;
    }

    strcpy(record.clearance_status, "DEPARTED");
    get_timestamp(record.timestamp, sizeof(record.timestamp));

    if (!append_record(&record)) {
        printf("Flight %s stays in the queue because it could not be logged.\n",
               record.flight_id);
        return;
    }

    dequeue(queue, NULL);
    printf("\nFlight %s is cleared for takeoff and saved to the audit log.\n",
           record.flight_id);
}

void lookup_record(void)
{
    FlightRecord record;
    long total = count_records();
    int number;

    if (total == 0) {
        printf("\nThe audit log is empty.\n");
        return;
    }

    printf("\nThere are %ld record(s) in the log.\n", total);
    number = ask_number("Record number to look up: ");

    if (number < 1 || number > total) {
        printf("Invalid record number.\n");
        return;
    }

    if (!read_record_at(number - 1, &record)) {
        printf("Could not read that record.\n");
        return;
    }

    printf("\nRecord %d (index %d, byte offset %ld):\n",
           number, number - 1, (long)(number - 1) * (long)sizeof(FlightRecord));
    print_record(&record);
}

void update_record(void)
{
    FlightRecord record;
    long total = count_records();
    int number;
    char pilot[50];
    char route[30];

    if (total == 0) {
        printf("\nThe audit log is empty.\n");
        return;
    }

    printf("\nThere are %ld record(s) in the log.\n", total);
    number = ask_number("Record number to update: ");

    if (number < 1 || number > total) {
        printf("Invalid record number.\n");
        return;
    }

    if (!read_record_at(number - 1, &record)) {
        printf("Could not read that record.\n");
        return;
    }

    printf("\nCurrent record:\n");
    print_record(&record);

    printf("\nNew pilot name (press Enter to keep): ");
    read_line(pilot, sizeof(pilot));
    if (pilot[0] != '\0') {
        strcpy(record.pilot_name, pilot);
    }

    printf("New route (press Enter to keep): ");
    read_line(route, sizeof(route));
    if (route[0] != '\0') {
        strcpy(record.route, route);
    }

    if (update_record_at(number - 1, &record)) {
        printf("\nRecord %d updated.\n", number);
    } else {
        printf("\nCould not update the record.\n");
    }
}

int main(void)
{
    AircraftNode *aircraft_list = load_aircraft(AIRCRAFT_FILE);
    AircraftNode *current = NULL;
    ChecklistNode *checklist = NULL;
    RunwayQueue queue;
    char line[50];
    int choice;
    int running = 1;

    if (aircraft_list == NULL) {
        printf("Could not load any aircraft from %s. Exiting.\n", AIRCRAFT_FILE);
        return 1;
    }

    init_queue(&queue);

    while (running) {
        print_menu(current, checklist, &queue);

        if (!read_line(line, sizeof(line))) {
            choice = 0;
        } else {
            choice = parse_number(line);
        }

        switch (choice) {
        case 1:
            select_aircraft(aircraft_list, &current, &checklist);
            break;
        case 2:
            if (aircraft_is_selected(current)) {
                display_checklist(checklist);
            }
            break;
        case 3:
            if (aircraft_is_selected(current)) {
                run_checklist(checklist);
            }
            break;
        case 4:
            if (aircraft_is_selected(current)) {
                verify_menu(checklist);
            }
            break;
        case 5:
            if (aircraft_is_selected(current)) {
                reset_checklist(checklist);
                printf("\nAll checkpoints set back to pending.\n");
            }
            break;
        case 6:
            if (aircraft_is_selected(current)) {
                add_flight(&queue, checklist, current);
            }
            break;
        case 7:
            clear_flight(&queue);
            break;
        case 8:
            display_queue(&queue);
            break;
        case 9:
            read_all_records();
            break;
        case 10:
            lookup_record();
            break;
        case 11:
            update_record();
            break;
        case 0:
            running = 0;
            break;
        default:
            printf("\nInvalid choice. Enter a number from 0 to 11.\n");
            break;
        }
    }

    if (!is_queue_empty(&queue)) {
        printf("\n%d flight(s) were still waiting in the queue and were not cleared.\n",
               queue_length(&queue));
    }

    free_queue(&queue);
    free_checklist(checklist);
    free_aircraft(aircraft_list);

    printf("Goodbye.\n");
    return 0;
}
