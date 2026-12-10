#include "btree.h"

/**
 * If its a leaf node it will have a row, if its not it will have a child block
 */


block_t* createBlock(int keys){
    block_t* newBlock = (block_t*)malloc(sizeof(block_t));

    newBlock->num_keys = 0;
    newBlock->keys_limit = keys;
    newBlock->keys = (node*)calloc(keys + 1, sizeof(node));
    
    newBlock->keys[0].key = UINT32_MAX; // Sentinel value for the leftmost child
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
void insertLeaf(block_t* block, uint32_t rowId, RID rid){
    int i = 1;
    int n = block->num_keys;
    while(i <= n && rowId > block->keys[i].key){
        i++;
    }

    for (int j = n + 1; j > i; j--) {
        block->keys[j] = block->keys[j - 1];
    }

    block->keys[i].key = rowId;
    block->keys[i].row_page_id = rid.row_page_id;
    block->keys[i].row_slot_id = rid.row_slot_id;

    block->num_keys++;
}

void insertInternal(block_t *block, uint32_t key, block_t *childBlock){
    int i = 1;
    int n = block->num_keys;
    while(i <= n && key > block->keys[i].key){
        i++;
    }

    for (int j = n + 1; j > i; j--) {
        block->keys[j] = block->keys[j - 1];
    }

    block->keys[i].key = key;
    block->keys[i].childBlock = childBlock;

    block->num_keys++;

}

block_t *splitLeafBlock(block_t *block, uint32_t *promotedKey){
    block_t *newBlock = createBlock(block->keys_limit);
    int numKeys = block->num_keys;
    int midIndex = numKeys / 2; // 50-50 split

    block_t *tempNext = block->next;
    block->next = newBlock;

    newBlock->previous = block;
    newBlock->next = tempNext;
    if(tempNext != NULL){
        tempNext->previous = newBlock;
    }

    int rightCount = numKeys - midIndex;
    for(int i = 1; i <= rightCount; i++){
        memmove(&newBlock->keys[i], &block->keys[i + midIndex], sizeof(node));
        block->keys[i + midIndex].key = 0;
        block->keys[i + midIndex].row_page_id = 0;
        block->keys[i + midIndex].row_slot_id = 0;
        block->keys[i + midIndex].childBlock = NULL;

        newBlock->num_keys++;
        block->num_keys--;
    }

    *promotedKey = newBlock->keys[1].key; // Promote the first key of the new block
    return newBlock;
}

block_t *splitInternalBlock(block_t *block, uint32_t *promotedKey){
    block_t *newBlock = createBlock(block->keys_limit);
    int numKeys = block->num_keys;
    int midIndex = numKeys / 2; // 50-50 split
    *promotedKey = block->keys[midIndex].key; // Promote the middle key

    newBlock->keys[0].childBlock = block->keys[midIndex].childBlock;

    int rightCount = numKeys - midIndex;
    for(int i = 1; i <= rightCount; i++){
        newBlock->keys[i].key = block->keys[i + midIndex].key;
        newBlock->keys[i].childBlock = block->keys[i + midIndex].childBlock;

        block->keys[i + midIndex].key = 0;
        block->keys[i + midIndex].childBlock = NULL;

        newBlock->num_keys++;
    }

    block->keys[midIndex] = (node){0}; // Clear the promoted key from the original block
    block->num_keys = midIndex - 1; // Adjust the number of keys in the original block

    return newBlock;
}

btree_t* insertion(btree_t* btree, uint32_t rowId, RID rid){
    if(btree == NULL){
        btree = (btree_t*)malloc(sizeof(btree_t));
        btree->root = NULL;
    }
    if(btree->root == NULL){
        btree->root = createBlock(4); // Assuming a minimum degree of 4
        insertLeaf(btree->root, rowId, rid);
        return btree;
    }

    uint32_t promoted;
    block_t* newRight = insert(btree->root, rowId, rid, &promoted);
    if(newRight != NULL){
        block_t* newRoot = createBlock(btree->root->keys_limit);
        newRoot->keys[0].childBlock = btree->root;   // leftmost child, no key
        newRoot->keys[1].key        = promoted;
        newRoot->keys[1].childBlock = newRight;
        newRoot->num_keys = 1;
        btree->root = newRoot;
    }
    
    
    return btree;
}

/**
 * Inserts a row into B+ tree.
 * Recursively finds the correct block to insert the row,
 * @param promotedKey Pointer that is update with the key to be promoted if a split occurs.
 * @return Returns a pointer to the new block if a split occurs, otherwise returns NULL.
 */
block_t *insert(block_t *block, uint32_t rowId, RID rid, uint32_t *promotedKey){
    if(isLeaf(block)){
        if(block->num_keys < block->keys_limit){
            insertLeaf(block, rowId, rid);
            return NULL;
        } else{
            
            block_t *newLeaf = splitLeafBlock(block, promotedKey);
            if(rowId >= *promotedKey){
                insertLeaf(newLeaf, rowId, rid);
            } else{
                insertLeaf(block, rowId, rid);
            }

            return newLeaf;
        }
    } else{
        int i = 1;
        while(i <= block->num_keys && rowId >= block->keys[i].key) i++;
        block_t *newBlock = insert(block->keys[i - 1].childBlock, rowId, rid, promotedKey);

        if(newBlock != NULL){
            uint32_t childKey = *promotedKey;
            if(block->num_keys < block->keys_limit){
                insertInternal(block, childKey, newBlock);
                return NULL;
            } else{
                uint32_t thisPromotedKey; // This will hold the key to be promoted after splitting the internal block
                block_t *splitBlock = splitInternalBlock(block, &thisPromotedKey);

                // Determines if new row should go to the left or right block after the split
                if(childKey >= thisPromotedKey){
                    insertInternal(splitBlock, childKey, newBlock);
                } else{
                    insertInternal(block, childKey, newBlock);
                }
                *promotedKey = thisPromotedKey; // update the promoted key for the parent after splitting internal block
                return splitBlock;
            }
        }

        return NULL;
    }
}

block_t *leftmostLeaf(block_t *block){
    while(block && !isLeaf(block)){
        block = block->keys[0].childBlock;
    }
    return block;
}


RID *search(btree_t* btree, uint32_t id, int *blocksVisited){
    block_t* currentBlock = btree->root;
    *blocksVisited = 0;
    while(currentBlock != NULL){
        int i = 1;
        (*blocksVisited)++;
        while(i <= currentBlock->num_keys && id >= currentBlock->keys[i].key){
            i++;
        }

        if(isLeaf(currentBlock)){
            int checlkIndex = i - 1;
            if(checlkIndex >= 1 && checlkIndex <= currentBlock->num_keys && currentBlock->keys[checlkIndex].key == id){
                RID *rid = (RID*)malloc(sizeof(RID));
                rid->row_page_id = currentBlock->keys[checlkIndex].row_page_id;
                rid->row_slot_id = currentBlock->keys[checlkIndex].row_slot_id;
                return rid; // Found the row
            } else{
                return NULL; // Not found
            }
        } else{
            currentBlock = currentBlock->keys[i - 1].childBlock;
        }

        
    }
    return NULL; // Not found
}

int isLeaf(block_t* block){
    if(block == NULL){
        return 0; // NULL block is not a leaf
    }
    for(int i = 0; i < block->num_keys; i++){
        if(block->keys[i].childBlock != NULL){
            return 0; // Not a leaf
        }
    }
    return 1; // Is a leaf
}

void freeBTree(block_t *block){
    if(block == NULL){
        return;
    }
    if(!isLeaf(block)){
        for(int i = 0; i <= block->num_keys; i++){
            freeBTree(block->keys[i].childBlock);
        }
    }
    free(block->keys);
    free(block);
}