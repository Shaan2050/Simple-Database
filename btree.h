#ifndef BTREE_H
#define BTREE_H

#include <stdlib.h>
#include <string.h>
//#include "db.h"   /* for Row, COLUMN_USERNAME_SIZE, etc. */

#define COLUMN_USERNAME_SIZE 32
#define COLUMN_EMAIL_SIZE 255

/*
 * B+ tree index over Row objects.
 *
 * Layout convention for a block:
 *
 *   keys[0].childBlock   -- leftmost child (internal blocks only; NULL for leaves)
 *   keys[1..num_keys]    -- the keys, sorted ascending
 *   keys[i].childBlock   -- child whose range is [keys[i].key, keys[i+1].key)
 *                           (internal blocks only; NULL for leaves)
 *   keys[i].row          -- Row for this key (leaf blocks only; NULL for internal)
 *
 *   keys[0].key and keys[0].row are never read or written.
 *
 * Leaf chain:
 *   block->next / block->previous link leaves only, in key order.
 *   Internal blocks have both set to NULL.
 *
 * Split protocol:
 *   splitLeafBlock / splitInternalBlock write the separator that must go into
 *   the parent to *promotedKey and return the new right sibling.
 *   A leaf split promotes a *copy* of the smallest right-side key.
 *   An internal split *removes* the middle key from both halves.
 */

 typedef struct{
    int id;
    char username[COLUMN_USERNAME_SIZE + 1];
    char email[COLUMN_EMAIL_SIZE + 1];
} Row;


typedef struct node {
    int key;
    struct block *childBlock;
    Row* row;
} node;

typedef struct block {
    int num_keys;
    int keys_limit;
    node* keys;
    struct block* next;
    struct block* previous;
} block_t;

typedef struct btree {
    block_t* root;
} btree_t;

/* ---------- Public API ---------- */

/* Create an empty B+ tree. keys_limit should be >= 4 and ideally even. */
btree_t*  createBTree(int keys_limit);

/* Free every block in the tree (does NOT free the Row objects). */
void    destroyBTree(btree_t* tree);

/* Insert a row. Returns the (possibly unchanged) tree for chaining. */
btree_t*  insertion(btree_t* tree, Row* row);

/* Search by id. If blocksVisited is non-NULL, increments it once per block
   entered (including the leaf). Returns the Row on success, NULL otherwise. */
Row*    search(btree_t* tree, int id, int* blocksVisited);

/* Leaf test: true iff keys[0].childBlock is NULL. */
int     isLeaf(block_t* block);

/* ---------- Internal helpers (exposed for testing) ---------- */

block_t* createBlock(int keys);

void     insertLeaf(block_t* block, Row* row);
void     insertInternal(block_t* block, int key, block_t* childBlock);

block_t* splitLeafBlock(block_t* block, int* promotedKey);
block_t* splitInternalBlock(block_t* block, int* promotedKey);

/* Recursive insert. Returns NULL if no split, otherwise the new right sibling
   and writes the separator into *promotedKey. */
block_t* insert(block_t* block, Row* row, int* promotedKey);

#endif /* BTREE_H */