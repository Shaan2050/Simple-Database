# Bplus Database

A single-table, disk-backed database with a B+ tree index, written in C. This project started as a follow-along of Connor Stack's "Let's Build a Simple Database" tutorial
then extended well beyond it.

## Features
- B+ tree index: insert, search, range scan via leaf chain
- Heap storage: rows in pages, index stores (page_id, slot_id) locators
- Persistence: `.save <name>` / `.open <name>` round-trip
- REPL: `insert`, `select from <t>`, `select from <t> where <id>`, `.open`, `.save`, `.exit`

## Build
    gcc -std=c11 -Wall -Wextra -o bplus_db db.c btree.c

## Test
    gcc -std=c11 -Wall -Wextra -DRUN_TESTS -o test_db db.c btree.c test_db.c
    ./test_db

## Design notes
- Block layout: `keys[0]` reserved as leftmost child; keys at `keys[1..n]`
- Leaf split promotes a *copy* of the smallest right key; internal split *removes* the middle key
- Split protocol: recursive `insert` returns `(new_sibling, promoted_key)` via an out-parameter
- Heap writes `Row` at `page_id * ROWS_PER_PAGE + slot_id` — the same address the tree stores

## Limitations
- No delete
- No update
- No transactions or concurrency
- Single table, fixed row format

## Next Steps
- Implementing proper deletion by catching underflow so the tree remains balanced
- Supporting multiple tables
- A proper interface instead of terminal controls

## Acknowledgements
The tutorial from cstack forms the basis of the REPL. I implemented the B+ tree on my own, added heap storage and designed the persistence layer. I used DeepSeek for debugging and for writing a test case