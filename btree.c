#include "db.h"

typedef struct node{
    int* key;
    struct node* child;
    Row* row;
} node;

typedef struct block{
    int num_keys;
    int keys_limit;
    int blockSize;
    node* keys;
    struct block* next;
} block;

typedef struct btree{
    block* root;
} btree;


block* createBlock(int keys){
    block* newBlock = (block*)malloc(sizeof(block));
    newBlock->num_keys = 0;
    newBlock->keys_limit = keys;
    newBlock->blockSize = keys*2 + 1;
    newBlock->keys = (node*)malloc(newBlock->blockSize * sizeof(node));
    for(int i = 0; i < newBlock->blockSize; i++){
        newBlock->keys[i].key = NULL;
        newBlock->keys[i].child = NULL;
        newBlock->keys[i].row = NULL;
    }
    newBlock->next = NULL;
    return newBlock;
}
* 1 * 2 * 3 * 4 *
int splitBlock(block* callingBlock, block* fullBlock){
    block* block2 = createBlock(fullBlock->keys_limit);

    int midIndex =(int) round(((fullBlock->num_keys + 1) / 2.0));
    midIndex = 2 * midIndex - 1;

    for(int i = midIndex; i < fullBlock->blockSize; i++){
        block2->keys[i - midIndex] = fullBlock->keys[i];
        fullBlock->keys[i].key = NULL;
        fullBlock->keys[i].child = NULL;
        fullBlock->keys[i].row = NULL;
    }

    block2->num_keys = fullBlock->num_keys - (midIndex / 2);
    fullBlock->num_keys = midIndex / 2;

    fullBlock->next = block2;
    return midIndex;
}

/**
 * Inserts a row into a block in sorted order based on the row's ID.
 * Finds the correct position for the new row and shifts existing rows to make space.
 * @param block The block into which to insert the row.
 * @param row The row to insert.
 */
void sortedInsertion(block* block, Row* row){
    int i = 1;
    while(i < 2 * block->num_keys && row->id > *(block->keys[i].key)){
        i+=2;
    }
    int keyIndex = 2 * block->num_keys + 1;
    int pointerIndex = keyIndex - 1;

    for(; keyIndex > i; keyIndex-=2, pointerIndex-=2){
        block->keys[keyIndex] = block->keys[keyIndex-2];
        block->keys[pointerIndex] = block->keys[pointerIndex-2];
    }

    block->keys[i].key = &(row->id);
    block->keys[i].row = row;
    block->keys[i-1].child = NULL; // Assuming no child for the new key

    block->num_keys++;
}

btree* insertion(btree* btree, Row* row){
    if(btree->root == NULL){
        btree->root = createBlock(3); // Assuming a minimum degree of 3
        btree->root->keys[1].key = &(row->id);
        btree->root->keys[1].row = row;
        (btree->root->num_keys)++;
        return btree;
    }

    if(btree->root->num_keys == btree->root->keys_limit){

    }
    
}