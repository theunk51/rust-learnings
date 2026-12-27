#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>

typedef unsigned char byte;
typedef int status;

#define OK  ((status)0)
#define ERR ((status)-1)

#define KV_KEY_LEN 16
#define KV_VAL_LEN 64

struct keyval {
    byte key[KV_KEY_LEN];
    byte value[KV_VAL_LEN];
};

#define KEYVAL_SIZE  sizeof(struct keyval)
#define KV_NAME_LEN 24
#define KV_NUM_ITEMS 17
#define KV_MAX_ITEMS 15

struct kvstore {
    char name[KV_NAME_LEN];
    struct keyval table[KV_NUM_ITEMS];
    int count;
};

static int num_failed = 0;
static int num_tests = 0;

#define verify(condition, format, ...) do { \
    num_tests++; \
    if (!(condition)) { \
        printf("[FAIL] " format "\n", ##__VA_ARGS__); \
        num_failed++; \
    } \
} while (0)

#define KV_EMPTY     ((byte)0x00)
#define KV_TOMBSTONE ((byte)0xFF)


bool is_bad_key(byte *key) {
    if (key == NULL) {
        return true;
    }

    bool found_null = false;
    int num_nonnull = 0;
    for (int i = 0; i < KV_KEY_LEN; i++) {
        if (found_null && (key[i] != 0)) {
            // once a null is found, all subsequent bytes must be null
            return true;
        } else if (key[i] == 0) {
            found_null = true;
        } else if (key[i] < 32 || key[i] > 126) {
            // not a printable character
            return true;
        } else {
            num_nonnull++;
        }
    }

    // either key is all 0s or there is no null terminator
    return (num_nonnull == 0 || !found_null) ? true : false;
}

bool is_key_empty(byte *key) {
    return key != NULL && key[0] == KV_EMPTY;
}

bool is_key_tombstone(byte *key) {
    return key != NULL && key[0] == KV_TOMBSTONE;
}

bool is_slot_unoccupied(byte *key) {
    for (int i = 0; i < KV_KEY_LEN; i++) {
        if (key[i] != KV_EMPTY && key[i] != KV_TOMBSTONE) {
            return false;
        }
    }
    return true;
}

bool keys_match(byte *a, byte *b) {
    return memcmp(a, b, KV_KEY_LEN) == 0;
}

void compute_hash(byte *key, int *hash, int *incr) {
    uint32_t sum = 0;
    uint16_t *sumptr = (uint16_t *)key;
    for (int i = 0; i < KV_KEY_LEN / sizeof(uint16_t); i++) {
        sum += *sumptr++;
    }
    *hash = (int)((659U * sum) % KV_NUM_ITEMS);
    *incr = (int)((661U * sum) % KV_NUM_ITEMS);
    if (*incr == 0) {
        *incr = 1;
    }
}


// ------------- KEYVAL functions --------------- //
status kvinit(struct kvstore *kvptr, char *name) {
    if (kvptr == NULL || name == NULL || *name == '\0' || strlen(name) >= KV_NAME_LEN) {
        return ERR;
    }
    memset(kvptr, 0, sizeof(struct kvstore));
    strcpy(kvptr->name, name);
    return OK;
}

status kvread(struct kvstore *kvptr, struct keyval *item) {
    if (kvptr == NULL || item == NULL || is_bad_key(item->key)) {
        return ERR;
    }

    int hash, incr;
    compute_hash(item->key, &hash, &incr);

    struct keyval *slot;
    for (int i = 0; i < KV_NUM_ITEMS; i++) {
        slot = &kvptr->table[hash];
        if (is_key_empty(slot->key)) {
            // slot was never used, thus key cannot exist further along in the
            // in the current probe chain
            break;
        } else if (keys_match(slot->key, item->key)) {
            memcpy(item->value, slot->value, KV_VAL_LEN);
            return OK;
        }

        hash = (hash + incr) % KV_NUM_ITEMS;
    }

    return ERR;
}

status kvwrite(struct kvstore *kvptr, struct keyval *item) {
    if (kvptr == NULL || item == NULL || is_bad_key(item->key)) {
        return ERR;
    }

    int hash, incr;
    compute_hash(item->key, &hash, &incr);

    struct keyval *slot;
    int first_tombstone = -1;
    for (int i = 0; i < KV_NUM_ITEMS; i++) {
        slot = &kvptr->table[hash];

        if (is_key_tombstone(slot->key)) {
            if (first_tombstone == -1) {
                first_tombstone = hash;
            }
            // continue probing for an empty slot or match so that a duplicate 
            // key is not entered. 
        } else if (is_key_empty(slot->key)) {
            if (kvptr->count >= KV_MAX_ITEMS) {
                printf("Warning: Object store '%s' is full (%d items)\n", 
                        kvptr->name, kvptr->count);
                return ERR;
            }

            // reuse the first tombstone if possible
            int target = (first_tombstone != -1) ? first_tombstone : hash;
            memcpy(&kvptr->table[target], item, sizeof(struct keyval));
            kvptr->count++;
            return OK;
        } else if (keys_match(slot->key, item->key)) {
            memcpy(slot->value, item->value, KV_VAL_LEN);
            return OK;
        }
        
        hash = (hash + incr) % KV_NUM_ITEMS;
    }

    // if there is no empty slot, reuse the tombstone
    if (first_tombstone != -1 && kvptr->count < KV_MAX_ITEMS) {
        memcpy(&kvptr->table[first_tombstone], item, sizeof(struct keyval));
        kvptr->count++;
        return OK;
    }
    return ERR;
}

status kvdelete(struct kvstore *kvptr, byte *key) {
    if (kvptr == NULL || key == NULL || is_bad_key(key)) {
        return ERR;
    }

    int hash, incr;
    compute_hash(key, &hash, &incr);

    struct keyval *slot;
    for (int i = 0; i < KV_NUM_ITEMS; i++) {
        slot = &kvptr->table[hash];
        if (is_key_empty(slot->key)) {
            // slot was never used, thus key cannot exist further along in the
            // in the current probe chain
            break;
        } else if (keys_match(slot->key, key)) {
            memset(slot->key, KV_TOMBSTONE, KV_KEY_LEN);
            memset(slot->value, 0, KV_VAL_LEN);
            kvptr->count--;
            return OK;
        }

        hash = (hash + incr) % KV_NUM_ITEMS;
    }
    return ERR;
}

status kvclose(struct kvstore *kvptr) {
    if (kvptr == NULL) {
        return ERR;
    }
    free(kvptr);
    return OK;
}

void make_item(struct keyval *item, char *key, char *value) {
    memset(item, 0, sizeof(struct keyval));
    if (key != NULL) {
        snprintf((char *)item->key, KV_KEY_LEN, "%s", key);
    }
    if (value != NULL) {
        snprintf((char *)item->value, KV_VAL_LEN, "%s", value);
    }
}

void run_kv_tests(void) {
    struct kvstore *store;
    struct keyval entry, lookup;
    
    store = malloc(sizeof(struct kvstore));
    verify(store != NULL, "Failed to allocate struct kvstore");
    if (store == NULL) {
        return;
    }

    // kvinit validation
    verify(kvinit(NULL, "test") == ERR, "kvinit() should reject NULL store");
    verify(kvinit(store, NULL) == ERR, "kvinit() should reject NULL name");
    verify(kvinit(store, "") == ERR, "kvinit() should reject empty name");
    verify(kvinit(store, "this_name_is_way_too_long_for_buffer") == ERR,
           "kvinit() should reject name >= KV_NAME_LEN");
    verify(kvinit(store, "basic_test") == OK, "kvinit() failed for valid name");
    verify(store->count == 0, "Newly initialized store should have count == 0");

    // rejects bad keys
    memset(&entry, 0, sizeof(struct keyval));
    verify(kvwrite(store, &entry) == ERR, "kvwrite() should reject all-zeros key");
    verify(kvread(store, &entry) == ERR, "kvread() should reject all-zeros key");
    verify(kvdelete(store, entry.key) == ERR, "kvdelete() should reject all-zeros key");

    memset(&entry, 0, sizeof(struct keyval));
    entry.key[0] = 'A';
    entry.key[1] = 12; // non-printable
    entry.key[2] = 'B';
    verify(kvwrite(store, &entry) == ERR, "kvwrite() should reject non-printable key");
    verify(kvread(store, &entry) == ERR, "kvread() should reject non-printable key");

    memset(&entry, 0, sizeof(struct keyval));
    memcpy(entry.key, "abc\0def\0", 8);
    verify(kvwrite(store, &entry) == ERR, "kvwrite() should reject key with embedded nulls");
    verify(kvread(store, &entry) == ERR, "kvread() should reject key with embedded nulls");

    memset(&entry, 0, sizeof(struct keyval));
    memcpy(entry.key, "123456789012345\0", KV_KEY_LEN);
    verify(is_bad_key(entry.key) == false, "is_bad_key() should accept valid 15-char key");

    // read & write
    for (int i = 0; i < 10; i++) {
        memset(&entry, 0, sizeof(struct keyval));
        memset(&lookup, 0, sizeof(struct keyval));
        snprintf((char *)entry.key, KV_KEY_LEN, "key_%d", i);
        entry.value[0]  = (byte)((i * 64) % 255);
        entry.value[31] = (byte)((i * 32) % 255);
        entry.value[63] = (byte)((i * 64 + 63) % 255);

        verify(kvwrite(store, &entry) == OK, "kvwrite() failed for object %d", i);
        memcpy(lookup.key, entry.key, KV_KEY_LEN);
        verify(kvread(store, &lookup) == OK, "kvread() failed for object %d", i);
        verify(keys_match(lookup.key, entry.key), "Key mismatch for object %d", i);
        verify(lookup.value[0] == entry.value[0] &&
               lookup.value[31] == entry.value[31] &&
               lookup.value[63] == entry.value[63],
               "Value mismatch for object %d", i);
    }
    verify(store->count == 10, "Expected count == 10 after 10 inserts, got %d", store->count);

    // update item
    entry.value[0]  = 32;
    entry.value[31] = 31;
    verify(kvwrite(store, &entry) == OK, "kvwrite() should update existing object");
    verify(store->count == 10, "update should not increment count (got %d)", store->count);

     memset(&lookup, 0, sizeof(struct keyval));
    memcpy(lookup.key, entry.key, KV_KEY_LEN);
    verify(kvread(store, &lookup) == OK, "kvread() failed after update");
    verify(lookup.value[0] == 32 && lookup.value[31] == 31, "Value was not updated in place");

    // missing key
    make_item(&lookup, "missing_key", NULL);
    verify(kvread(store, &lookup) == ERR, "kvread() should return ERR for missing key");

    // delete & tombstone
     make_item(&lookup, "key_3", NULL);
    verify(kvdelete(store, lookup.key) == OK, "kvdelete() failed for 'key_3'");
    verify(store->count == 9, "Expected count == 9 after delete, got %d", store->count);
    verify(kvread(store, &lookup) == ERR, "kvread() should fail for deleted key 'key_3'");
    verify(kvdelete(store, lookup.key) == ERR, "kvdelete() should return ERR on already-deleted key");

    // ensure other keys are still reachable past any tombstone
    for (int i = 0; i < 10; i++) {
        if (i == 3) continue;
        memset(&lookup, 0, sizeof(struct keyval));
        snprintf((char *)lookup.key, KV_KEY_LEN, "key_%d", i);
        verify(kvread(store, &lookup) == OK, "Probe chain broken for 'key_%d' after deleting 'key_3'", i);
    }

    make_item(&entry, "key_3", "reinserted_value");
    verify(kvwrite(store, &entry) == OK, "kvwrite() failed to re-insert 'key_3'");
    verify(store->count == 10, "Expected count == 10 after re-insert, got %d", store->count);

    make_item(&lookup, "key_3", NULL);
    verify(kvread(store, &lookup) == OK, "kvread() failed for re-inserted 'key_3'");
    verify(strcmp((char *)lookup.value, "reinserted_value") == 0, 
            "Re-inserted value mismatch: got '%s'", lookup.value);
    
    for (int i = 10; i < KV_MAX_ITEMS; i++) {
        char kbuf[KV_KEY_LEN];
        snprintf(kbuf, KV_KEY_LEN, "kfill_%d", i);
        make_item(&entry, kbuf, "filler");
        verify(kvwrite(store, &entry) == OK, "kvwrite() failed while filling slot %d/%d", i + 1, KV_MAX_ITEMS);
    }

    verify(store->count == KV_MAX_ITEMS, "Expected count == KV_MAX_ITEMS (%d), got %d",
           KV_MAX_ITEMS, store->count);
    
    make_item(&entry, "overflow_key", "nope");
    verify(kvwrite(store, &entry) == ERR, "kvwrite() should reject new key when at KV_MAX_ITEMS");
    
    make_item(&entry, "key_0", "updated_while_full");
    verify(kvwrite(store, &entry) == OK, "kvwrite() should still update existing key when table is full");
    make_item(&lookup, "key_0", NULL);
    verify(kvread(store, &lookup) == OK && strcmp((char *)lookup.value, "updated_while_full") == 0,
           "Failed to read updated value while table is full");

    verify(kvclose(store) == OK, "kvclose() failed");
}

int main(int argc, char const *argv[]) {
    run_kv_tests();
    if (num_failed != 0) {
        printf("\nFAILED %d / %d tests.\n", num_failed, num_tests);
    } else {
        printf("\nAll %d tests passed!\n", num_tests);
    }
    return 0;
}
