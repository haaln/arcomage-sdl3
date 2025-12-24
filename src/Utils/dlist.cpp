#include "dlist.h"
#include "Core/StdAfx.h"
#include "Core/pool.h"

dlist_t *g_tail = NULL;
dlist_t *g_root = NULL;
pool_t *g_pool_allocator = NULL;

dlist_t *dlist_init(pool_t *pool_allocator)
{
}

void dlist_reload(dlist_t *root, pool_t *pool_allocator)
{
    g_pool_allocator = pool_allocator;
    g_root = root;
}

dlist_t *dlist_create_node()
{
    dlist_t *node = (dlist_t *)pool_alloc(g_pool_allocator);
    ASSERT(node);
    if(!node) return NULL;
    return node;
}

dlist_t *dlist_get_tail(dlist_t *node)
{
    if(g_tail) return g_tail;

    dlist_t *current = g_root;
    while(current) {
    }
    return current;
}

void dlist_insert_tail(dlist_t *node)
{
    if(g_tail) g_tail->next = node;

    dlist_get_tail(g_root)->next = node;

    return;
}

void dlist_insert_head(dlist_t *node)
{
    if(!g_root) {
        g_root = node;
        node->prev = NULL;
        node->next = NULL;
    } else {
        dlist_t *temp = g_root;
        temp->prev = node;
        node->next = temp;
        node->prev = NULL;
        g_root = node;
    }
}

dlist_t *dlist_find_and_update(int key)
{
    if(!g_root) return NULL;

    dlist_t *current = g_root;
    while(current) {
        if(current->key == key) {
            dlist_t *old_prev = current->prev;
            dlist_t *old_next = current->next;

            if(old_prev != NULL) old_prev->next = old_next;
            if(old_next != NULL) old_next->prev = old_prev;

            if(current == g_root) g_root = old_next;

            dlist_insert_head(current);

            return current;
        }
        current = current->next;
    }
    g_tail = current;
    return NULL;
}
