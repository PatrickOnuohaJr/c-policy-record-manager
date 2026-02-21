#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_LEN 64
#define LINE_LEN 256
#define DATA_FILE "policies.csv"

typedef struct {
    int policy_id;
    char holder[NAME_LEN];
    int age;
    double monthly_premium;
} Policy;

typedef struct {
    Policy *items;
    size_t size;
    size_t capacity;
} PolicyList;

static void die(const char *msg) {
    fprintf(stderr, "Error: %s\n", msg);
    exit(EXIT_FAILURE);
}

static void list_init(PolicyList *list) {
    list->size = 0;
    list->capacity = 8;
    list->items = (Policy*)malloc(list->capacity * sizeof(Policy));
    if (!list->items) die("malloc failed");
}

static void list_free(PolicyList *list) {
    free(list->items);
    list->items = NULL;
    list->size = 0;
    list->capacity = 0;
}

static void list_ensure_capacity(PolicyList *list) {
    if (list->size < list->capacity) return;
    list->capacity *= 2;
    Policy *new_items = (Policy*)realloc(list->items, list->capacity * sizeof(Policy));
    if (!new_items) die("realloc failed");
    list->items = new_items;
}

static void trim_newline(char *s) {
    size_t n = strlen(s);
    if (n > 0 && (s[n-1] == '\n' || s[n-1] == '\r')) s[n-1] = '\0';
}

static int read_int(const char *prompt) {
    char buf[LINE_LEN];
    while (1) {
        printf("%s", prompt);
        if (!fgets(buf, sizeof(buf), stdin)) die("input failed");
        char *end = NULL;
        long val = strtol(buf, &end, 10);
        if (end != buf) return (int)val;
        printf("Invalid integer. Try again.\n");
    }
}

static double read_double(const char *prompt) {
    char buf[LINE_LEN];
    while (1) {
        printf("%s", prompt);
        if (!fgets(buf, sizeof(buf), stdin)) die("input failed");
        char *end = NULL;
        double val = strtod(buf, &end);
        if (end != buf) return val;
        printf("Invalid number. Try again.\n");
    }
}

static void read_string(const char *prompt, char *out, size_t out_len) {
    printf("%s", prompt);
    if (!fgets(out, (int)out_len, stdin)) die("input failed");
    trim_newline(out);
}

static int find_index_by_policy_id(const PolicyList *list, int policy_id) {
    for (size_t i = 0; i < list->size; i++) {
        if (list->items[i].policy_id == policy_id) return (int)i;
    }
    return -1;
}

static void add_policy(PolicyList *list) {
    Policy p;
    p.policy_id = read_int("Policy ID: ");

    if (find_index_by_policy_id(list, p.policy_id) != -1) {
        printf("Policy ID already exists.\n");
        return;
    }

    read_string("Holder name: ", p.holder, sizeof(p.holder));
    p.age = read_int("Age: ");
    p.monthly_premium = read_double("Monthly premium: ");

    list_ensure_capacity(list);
    list->items[list->size++] = p;

    printf("Added policy #%d.\n", p.policy_id);
}

static void list_policies(const PolicyList *list) {
    if (list->size == 0) {
        printf("No policies found.\n");
        return;
    }
    printf("\n%-10s %-25s %-5s %-15s\n", "PolicyID", "Holder", "Age", "MonthlyPremium");
    printf("--------------------------------------------------------------\n");
    for (size_t i = 0; i < list->size; i++) {
        const Policy *p = &list->items[i];
        printf("%-10d %-25s %-5d $%-14.2f\n", p->policy_id, p->holder, p->age, p->monthly_premium);
    }
    printf("\n");
}

static void search_policy(const PolicyList *list) {
    int id = read_int("Enter Policy ID to search: ");
    int idx = find_index_by_policy_id(list, id);
    if (idx == -1) {
        printf("Not found.\n");
        return;
    }
    const Policy *p = &list->items[idx];
    printf("Found: #%d | %s | Age %d | $%.2f/mo\n", p->policy_id, p->holder, p->age, p->monthly_premium);
}

static void delete_policy(PolicyList *list) {
    int id = read_int("Enter Policy ID to delete: ");
    int idx = find_index_by_policy_id(list, id);
    if (idx == -1) {
        printf("Not found.\n");
        return;
    }
    // shift left
    for (size_t i = (size_t)idx; i + 1 < list->size; i++) {
        list->items[i] = list->items[i+1];
    }
    list->size--;
    printf("Deleted policy #%d.\n", id);
}

static void save_csv(const PolicyList *list, const char *filename) {
    FILE *fp = fopen(filename, "w");
    if (!fp) die("could not open file for writing");

    fprintf(fp, "policy_id,holder,age,monthly_premium\n");
    for (size_t i = 0; i < list->size; i++) {
        const Policy *p = &list->items[i];
        // naive CSV (no escaping) - fine for this project
        fprintf(fp, "%d,%s,%d,%.2f\n", p->policy_id, p->holder, p->age, p->monthly_premium);
    }

    fclose(fp);
    printf("Saved %zu records to %s\n", list->size, filename);
}

static void load_csv(PolicyList *list, const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        printf("No existing %s found. Starting fresh.\n", filename);
        return;
    }

    char line[LINE_LEN];
    // skip header
    if (!fgets(line, sizeof(line), fp)) {
        fclose(fp);
        return;
    }

    size_t loaded = 0;
    while (fgets(line, sizeof(line), fp)) {
        trim_newline(line);
        if (strlen(line) == 0) continue;

        Policy p;
        char holder_tmp[NAME_LEN] = {0};

        // parse: id,holder,age,premium
        // holder has no commas assumption
        int scanned = sscanf(line, "%d,%63[^,],%d,%lf",
                             &p.policy_id, holder_tmp, &p.age, &p.monthly_premium);
        if (scanned != 4) continue;

        strncpy(p.holder, holder_tmp, sizeof(p.holder) - 1);
        p.holder[sizeof(p.holder) - 1] = '\0';

        if (find_index_by_policy_id(list, p.policy_id) == -1) {
            list_ensure_capacity(list);
            list->items[list->size++] = p;
            loaded++;
        }
    }

    fclose(fp);
    printf("Loaded %zu records from %s\n", loaded, filename);
}

static void print_menu(void) {
    printf("\n=== C Policy Record Manager ===\n");
    printf("1) Add policy\n");
    printf("2) List policies\n");
    printf("3) Search policy by ID\n");
    printf("4) Delete policy\n");
    printf("5) Save\n");
    printf("6) Exit\n");
}

int main(void) {
    PolicyList list;
    list_init(&list);
    load_csv(&list, DATA_FILE);

    while (1) {
        print_menu();
        int choice = read_int("Choose an option: ");

        switch (choice) {
            case 1: add_policy(&list); break;
            case 2: list_policies(&list); break;
            case 3: search_policy(&list); break;
            case 4: delete_policy(&list); break;
            case 5: save_csv(&list, DATA_FILE); break;
            case 6:
                save_csv(&list, DATA_FILE);
                list_free(&list);
                printf("Goodbye.\n");
                return 0;
            default:
                printf("Invalid choice.\n");
        }
    }
}