#ifndef TABLE_H
#define TABLE_H

struct table_entry
{
    int id;
    void *value;
};

#define TABLE_ENTRY_EMPTY ((struct table_entry){0})

/*
 * Validates raw id and value arguments against core table invariants
 * (id > 0 and value != NULL). Returns 1 if valid, 0 otherwise.
 */
static inline int table_entry_check(int id, const void *value)
{
    return id > 0 && value != NULL;
}

/*
 * Validates a populated table_entry structure (non-NULL pointer, id > 0, and
 * value != NULL). Returns 1 if valid, 0 otherwise.
 */
static inline int table_entry_ok(const struct table_entry *entry)
{
    return entry && entry->id > 0 && entry->value;
}

typedef struct Table Table;

/*
 * Creates a new table and returns it.
 */
Table *table_create(void);

/*
 * Destroys the table and all of its resources.
 */
void table_destroy(Table *table);

/*
 * Inserts the entry into the table with id. Returns 0 on success, and -1 on
 * failure.
 */
int table_insert(Table *table, int id, void *entry);

/*
 * Deletes the entry by its id.
 */
void table_delete(Table *table, int id);

/*
 * Looks up the entry by its id and returns it if found. Otherwise, returns
 * TABLE_ENTRY_EMPTY.
 */
struct table_entry table_lookup(Table *table, int id);

/*
 * Gets the table value associated with id and returns it, or NULL if not found.
 */
void *table_get(Table *table, int id);

/*
 * Starts the table iterator.
 */
void table_init_iter(Table *table);

/*
 * Gets the next iterator entry and returns it. Returns TABLE_ENTRY_EMPTY when
 * there are no more entries.
 */
struct table_entry table_next_iter(Table *table);

#endif
