#include <stdlib.h>
#include <stdio.h>
#include "btree.h"


int main(void){
    Row row1 = {1, "user1", "email1@example.com"};
    Row row2 = {2, "user2", "email2@example.com"};
    Row row3 = {3, "user3", "email3@gmail.com"};
    Row row4 = {4, "user4", "email4@yahoo.com"};
    Row row5 = {5, "user5", "email5@hotmail.com"};

    Row rows[] = {row1, row2, row3, row4, row5};

    btree_t *tree = NULL;
    for(size_t i = 0; i < sizeof(rows)/sizeof(rows[0]); i++){
        tree = insertion(tree, &rows[i]);
    }

    int blocksVisited = 0;
    Row* foundRow = search(tree, 3, &blocksVisited);
    if(foundRow != NULL){
        printf("Row found: ID=%d, Name=%s, Email=%s\n", foundRow->id, foundRow->username, foundRow->email);
    } else {
        printf("Row not found.\n");
    }
    printf("Blocks visited: %d\n", blocksVisited);

}