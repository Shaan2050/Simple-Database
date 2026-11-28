#include "db.h"

/**
 * If its a leaf node it will have a row, if its not it will have a child block
 */
typedef struct node{
    int key;
    struct block *childBlock;
    Row* row;
} node;

typedef struct block{
    int num_keys;
    int keys_limit;
    node* keys;
    struct block* next;
    struct block* previous;
} block_t;

typedef struct btree{
    block_t* root;
} btree;


block_t* createBlock(int keys){
    block_t* newBlock = (block_t*)malloc(sizeof(block_t));

    newBlock->num_keys = 0;
    newBlock->keys_limit = keys;
    newBlock->keys = (node*)calloc(keys + 1, sizeof(node));
    
    newBlock->next = NULL;
    newBlock->previous = NULL;
    return newBlock;
}


/**
 * Inserts a row into a block in sorted order based on the row's ID.
 * Finds the correct position for the new row and shifts existing rows to make space.
 * @param block The block into which to insert the row.
 * @param row The row to insert.
 */
void sortedInsertion(block_t* block, Row* row){
    int i = 1;
    int n = block->num_keys;
    while(i <= n && row->id > block->keys[i].key){
        i++;
    }

    for (int j = n + 1; j > i; j--) {
        block->keys[j] = block->keys[j - 1];
    }

    block->keys[i].key = row->id;
    block->keys[i].row = row;

    block->num_keys++;
}

block_t *splitLeafBlock(block_t *block){
    block_t *newBlock = createBlock(block->keys_limit);
    int midIndex = block->num_keys / 2; // 50-50 split

    block_t *tempNext = block->next;
    block->next = newBlock;

    newBlock->previous = block;
    newBlock->next = tempNext;
    tempNext->previous = newBlock;

    for(int i = 1; i <= midIndex; i++){
        memmove(&newBlock->keys[i], &block->keys[i + midIndex], sizeof(node));
        block->keys[i + midIndex].key = 0;
        block->keys[i + midIndex].row = NULL;
        block->keys[i + midIndex].childBlock = NULL;

        newBlock->num_keys++;
        block->num_keys--;
    }

    return newBlock;
}

block_t *splitInternalBlock(block_t *block, int *promotedKey){
    block_t *newBlock = createBlock(block->keys_limit);
    int midIndex = block->num_keys / 2; // 50-50 split
    *promotedKey = block->keys[midIndex].key; // Promote the middle key

    block_t *tempNext = block->next;
    block->next = newBlock;

    newBlock->previous = block;
    newBlock->next = tempNext;
    tempNext->previous = newBlock;

    for(int i = 1; i <= midIndex; i++){
        newBlock->keys[i].key = block->keys[i + midIndex].key;
        newBlock->keys[i].childBlock = block->keys[i + midIndex].childBlock;

        newBlock->num_keys++;
        block->num_keys--;
    }

    return newBlock;
}

btree* insertion(btree* btree, Row* row){
    if(btree->root == NULL){
        btree->root = createBlock(3); // Assuming a minimum degree of 3
        sortedInsertion(btree->root, row);
        return btree;
    }

    if(btree->root->num_keys == btree->root->keys_limit){
        block_t *newRoot = createBlock(btree->root->keys_limit);
        block_t *newBlock = splitBlock(btree->root);

        newRoot->keys[0].childBlock = btree->root;

        newRoot->keys[1].key = newBlock->keys[0].key;
        newRoot->keys[1].childBlock = newBlock;

        btree->root = newRoot;
    }

    block_t *currentBlock = btree->root;

    while(!isLeaf(currentBlock)){
        int i = 1;
        while(i <= currentBlock->num_keys && row->id > currentBlock->keys[i].key){
            i++;
        }
        currentBlock = currentBlock->keys[i-1].childBlock;
    }
    sortedInsertion(currentBlock, row);
    return btree;
}

int isLeaf(block_t* block){
    for(int i = 0; i < block->num_keys; i++){
        if(block->keys[i].childBlock != NULL){
            return 0; // Not a leaf
        }
    }
    return 1; // Is a leaf
}