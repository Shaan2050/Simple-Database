#include <stdlib.h>

#include <stdio.h>
#include "btree.h"



int main(void){
    btree_t *t = NULL;
    Row rows[40];

    srand(42);
    for (int i = 0; i < 40; i++){
        rows[i] = (Row){ (i+1), "user", "u@x" };
        t = insertion(t, &rows[i]);
    }

    int ok = 0;
    for (int i = 0; i < 40; i++){
        int visited = 0;
        Row* r = search(t, (i+1), &visited);
        if (r && r->id == (i+1)) ok++;
        else printf("MISS id=%d visited=%d\n", i+1, visited);
    }
    printf("%d/%d found\n", ok, 40);
    return ok == 40 ? 0 : 1;

}