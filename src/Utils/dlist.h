#ifndef DLIST_H
#define DLIST_H

struct pool_t;

typedef struct dlist_t {
    int key;
    void *data;
    struct dlist_t *prev;
    struct dlist_t *next;
} dlist_t;

dlist_t *dlist_init(pool_t *pool_allocator);
dlist_t *dlist_find_and_update(int key);
dlist_t *dlist_create_node();
void dlist_reload(dlist_t *root, pool_t *pool_allocator);
void dlist_insert_head(dlist_t *node);

dlist_t *dlist_get_tail(dlist_t *node);
void dlist_insert_tail(dlist_t *node);

#endif // !DLIST_H
