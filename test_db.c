#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "db.h"
#include "btree.h"

static int ran = 0, passed = 0;

#define CHECK(cond, msg) do {                    \
    ran++;                                       \
    if (cond) passed++;                          \
    else printf("  FAIL: %s\n", (msg));          \
} while(0)

/* ---------- helpers ---------- */

static Row make_row(uint32_t id){
    Row r = {0};
    r.id = id;
    snprintf(r.username, COLUMN_USERNAME_SIZE, "u%u", id);
    snprintf(r.email,    COLUMN_EMAIL_SIZE,    "e%u@x", id);
    return r;
}

static block_t* leftmost(block_t* b){
    while(b && !isLeaf(b)) b = b->keys[0].childBlock;
    return b;
}

static int count_all_keys(block_t* b){
    if (!b) return 0;
    if (isLeaf(b)) return b->num_keys;
    int t = 0;
    for (int i = 0; i <= b->num_keys; i++)
        t += count_all_keys(b->keys[i].childBlock);
    return t;
}

static void walk_leaves(block_t* b, void (*fn)(block_t*, void*), void* ctx){
    if (!b) return;
    if (isLeaf(b)){ fn(b, ctx); return; }
    for (int i = 0; i <= b->num_keys; i++)
        walk_leaves(b->keys[i].childBlock, fn, ctx);
}

/* ---------- leaf chain check ---------- */

typedef struct {
    int count;
    uint32_t prev;
    int sorted_ok;
    int links_ok;
} chain_ctx;

static void chain_visit(block_t* leaf, void* vctx){
    chain_ctx* c = vctx;
    for (int i = 1; i <= leaf->num_keys; i++){
        if (leaf->keys[i].key < c->prev) c->sorted_ok = 0;
        c->prev = leaf->keys[i].key;
        c->count++;
    }
    if (leaf->next && leaf->next->previous != leaf) c->links_ok = 0;
}

static void check_chain(btree_t* t, int expected, const char* ctx){
    chain_ctx c = {0, 0, 1, 1};
    block_t* lf = leftmost(t->root);
    while (lf){
        for (int i = 1; i <= lf->num_keys; i++){
            if (lf->keys[i].key < c.prev) c.sorted_ok = 0;
            c.prev = lf->keys[i].key;
            c.count++;
        }
        if (lf->next && lf->next->previous != lf) c.links_ok = 0;
        lf = lf->next;
    }
    char msg[256];
    snprintf(msg, sizeof(msg), "%s: sorted", ctx);     CHECK(c.sorted_ok, msg);
    snprintf(msg, sizeof(msg), "%s: links", ctx);      CHECK(c.links_ok, msg);
    snprintf(msg, sizeof(msg), "%s: count=%d exp=%d", ctx, c.count, expected);
    CHECK(c.count == expected, msg);

    int dfs = count_all_keys(t->root);
    snprintf(msg, sizeof(msg), "%s: dfs(%d)==chain(%d)", ctx, dfs, c.count);
    CHECK(dfs == c.count, msg);
}

/* ---------- depth check ---------- */

static void depth_walk(block_t* b, int d, int* mn, int* mx){
    if (!b || isLeaf(b)){
        if (d < *mn) *mn = d;
        if (d > *mx) *mx = d;
        return;
    }
    for (int i = 0; i <= b->num_keys; i++)
        depth_walk(b->keys[i].childBlock, d+1, mn, mx);
}

/* ---------- separator check ---------- */

static int sep_ok = 1;
static void sep_walk(block_t* b){
    if (!b || isLeaf(b)) return;
    for (int i = 1; i <= b->num_keys; i++){
        block_t* r = leftmost(b->keys[i].childBlock);
        if (r && r->num_keys > 0 && r->keys[1].key < b->keys[i].key) sep_ok = 0;
    }
    for (int i = 0; i <= b->num_keys; i++) sep_walk(b->keys[i].childBlock);
}

/* ================= TESTS ================= */

static void test_tree_500_random(void){
    printf("[tree] 500 random inserts, all found, chain+invariants\n");
    btree_t* t = NULL;
    int N = 500;
    uint32_t* ids = malloc(N * sizeof(uint32_t));
    for (int i = 0; i < N; i++) ids[i] = (uint32_t)(i + 1);

    srand(42);
    for (int i = N-1; i > 0; i--){
        int j = rand() % (i+1);
        uint32_t tmp = ids[i]; ids[i] = ids[j]; ids[j] = tmp;
    }

    for (int i = 0; i < N; i++){
        RID rid = { (uint32_t)(i / 100), (uint32_t)(i % 100) };
        t = insertion(t, ids[i], rid);
    }

    check_chain(t, N, "500rand");

    int misses = 0;
    for (int i = 0; i < N; i++){
        int bv;
        RID* r = search(t, ids[i], &bv);
        if (!r) misses++;
        else free(r);
    }
    CHECK(misses == 0, "500rand: all ids found");

    int mn = 999, mx = 0;
    depth_walk(t->root, 0, &mn, &mx);
    CHECK(mn == mx, "500rand: uniform depth");
    printf("  depth = %d\n", mn);

    sep_ok = 1; sep_walk(t->root);
    CHECK(sep_ok, "500rand: separators");

    free(ids);
    freeBTree(t->root); free(t);
}

static void test_tree_sequential(void){
    printf("[tree] 200 sequential inserts (append pattern)\n");
    btree_t* t = NULL;
    for (uint32_t i = 1; i <= 200; i++){
        RID rid = { i / 100, i % 100 };
        t = insertion(t, i, rid);
    }
    check_chain(t, 200, "seq");

    int mn = 999, mx = 0;
    depth_walk(t->root, 0, &mn, &mx);
    CHECK(mn == mx, "seq: uniform depth");

    freeBTree(t->root); free(t);
}

static void test_tree_reverse(void){
    printf("[tree] 200 reverse inserts\n");
    btree_t* t = NULL;
    for (uint32_t i = 200; i >= 1; i--){
        RID rid = { i / 100, i % 100 };
        t = insertion(t, i, rid);
        if (i == 1) break;
    }
    check_chain(t, 200, "rev");
    freeBTree(t->root); free(t);
}

static void test_where_zero_not_matched(void){
    printf("[db] where 0 must not match row 0 (sentinel test)\n");
    Table* table = new_table();
    snprintf(table->filename, sizeof(table->filename), "test");
    Statement s = { .type = STATEMENT_INSERT, .row_to_insert = make_row(42) };
    execute_insert(&s, table);

    ExecuteResult r = execute_select_where(table, 0);
    CHECK(r == EXECUTE_ROW_NOT_FOUND, "where 0 -> ROW_NOT_FOUND");
    free_table(table);
}

static void test_db_basic(void){
    printf("[db] insert 8, select all, select where each, missing id\n");
    Table* table = new_table();
    snprintf(table->filename, sizeof(table->filename), "test");

    uint32_t ids[] = {5, 2, 8, 1, 7, 3, 6, 4};
    for (int i = 0; i < 8; i++){
        Statement s = { .type = STATEMENT_INSERT, .row_to_insert = make_row(ids[i]) };
        execute_insert(&s, table);
    }
    CHECK(table->number_of_rows == 8, "8 rows after 8 inserts");

    int misses = 0;
    for (int i = 0; i < 8; i++)
        if (execute_select_where(table, ids[i]) != EXECUTE_SUCCESS) misses++;
    CHECK(misses == 0, "every id found by select_where");

    CHECK(execute_select_where(table, 999) == EXECUTE_ROW_NOT_FOUND,
          "missing id -> ROW_NOT_FOUND");

    free_table(table);
}

static void test_empty_table(void){
    printf("[db] empty table behavior\n");
    Table* table = new_table();
    snprintf(table->filename, sizeof(table->filename), "test");
    CHECK(execute_select(table)              == EXECUTE_TABLE_EMPTY, "select empty");
    CHECK(execute_select_where(table, 1)     == EXECUTE_TABLE_EMPTY, "where empty");
    free_table(table);
}

static void test_persistence(void){
    printf("[db] save/load round-trip (20 rows)\n");
    const char* name = "test_persist";

    Table* t1 = new_table();
    snprintf(t1->filename, sizeof(t1->filename), "%s", name);
    for (uint32_t i = 1; i <= 20; i++){
        Statement s = { .type = STATEMENT_INSERT, .row_to_insert = make_row(i) };
        execute_insert(&s, t1);
    }
    saveData(t1, name);
    free_table(t1);

    Table* t2 = new_table();
    snprintf(t2->filename, sizeof(t2->filename), "%s", name);
    loadData(t2, name);
    CHECK(t2->number_of_rows == 20, "load: 20 rows restored");

    int bad = 0;
    for (uint32_t i = 1; i <= 20; i++)
        if (execute_select_where(t2, i) != EXECUTE_SUCCESS) bad++;
    CHECK(bad == 0, "load: every row searchable after reload");

    free_table(t2);
    remove("test_persist.db");
}

/* ---------- main ---------- */

int main(void){
    printf("=== Tree invariants ===\n");
    test_tree_500_random();
    test_tree_sequential();
    test_tree_reverse();

    printf("\n=== DB layer ===\n");
    test_where_zero_not_matched();
    test_db_basic();
    test_empty_table();

    printf("\n=== Persistence ===\n");
    test_persistence();

    printf("\n%d/%d passed\n", passed, ran);
    return passed == ran ? 0 : 1;
}