#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>

#include "db.h"

#ifdef __APPLE__
#include <sys/types.h>
#endif


InputBuffer *new_input_buffer(void){
    InputBuffer *input_buffer = (InputBuffer*)malloc((sizeof(InputBuffer)));
    input_buffer->buffer = NULL;
    input_buffer->buffer_length = 0;
    input_buffer->input_length = 0;

    return input_buffer;
}

void close_input_buffer(InputBuffer *input_buffer){
    free(input_buffer->buffer);
    free(input_buffer);
}

#ifndef RUN_TESTS
int main(void){
    InputBuffer *input_buffer = new_input_buffer();
    Table* table = new_table();
    while(true){
        print_prompt();
        read_input(input_buffer);
        if(input_buffer->buffer[0] == '.'){
            switch(do_meta_command(input_buffer, table)){
                case(META_COMMAND_SUCCESS):
                    continue;
                case(META_COMMAND_UNRECOGNIZED_COMMAND):
                    printf("Unrecognized command %s \n", input_buffer->buffer);
                    continue;
            }
        }
        Statement statement;
        
        switch(prepare_statement(input_buffer, &statement)){
            case(PREPARE_SUCCESS):
                break;
            case(PREPARE_STATEMENT_TOO_LONG):
                printf("Username or email is too long.\n");
                continue;
            case(PREPARE_NEGATIVE_ID):
                printf("ID must be a positive integer.\n");
                continue;
            case(PREPARE_UNRECOGNIZED_STATEMENT):
                printf("Unrecognized keyword at start of %s ", input_buffer->buffer);
                continue;
            case(SYNTAX_ERROR):
                printf("Syntax error. Could not parse statement.\n");
                continue;
        }

        switch(execute_statement(&statement, table)){
            case(EXECUTE_SUCCESS):
                printf("Executed.\n");
                break;
            case(EXECUTE_TABLE_FULL):
                printf("Execution failed: table is full.\n");
                break;
            case(EXECUTE_TABLE_EMPTY):
                printf("Execution failed: table is empty.\n");
                break;
            case(EXECUTE_ROW_NOT_FOUND):
                printf("Execution failed: row not found with id %u.\n", statement.id_to_select);
                break;
            case(EXECUTE_TABLE_NOT_OPEN):
                printf("Execution failed: table is not open. Use .open <filename> to open a table.\n");
                break;
        }
    }
    
}
#endif

MetaCommand do_meta_command(InputBuffer *input_buffer, Table* table){
    char* cmd = strtok(input_buffer->buffer, " ");
    if(cmd == NULL) return META_COMMAND_UNRECOGNIZED_COMMAND;

    if(strcmp(cmd, ".exit") == 0){
        free(input_buffer->buffer);
        free_table(table);
        exit(EXIT_SUCCESS);
    }

    if(strcmp(cmd, ".open") == 0){
        char* arg = strtok(NULL, " ");
        if(arg == NULL){
            printf("Usage: .open <filename>\n");
            return META_COMMAND_UNRECOGNIZED_COMMAND;
        }
        if(table->number_of_rows > 0){
            printf("Table already has %u rows. Save and restart to open another.\n",
                   table->number_of_rows);
            return META_COMMAND_UNRECOGNIZED_COMMAND;
        }
        loadData(table, arg);
        snprintf(table->filename, sizeof(table->filename), "%s", arg);
        return META_COMMAND_SUCCESS;
    }

    if(strcmp(cmd, ".save") == 0){
        char* arg = strtok(NULL, " ");
        const char* name = arg ? arg : table->filename;
        if(name[0] == '\0'){
            printf("Usage: .save <filename>   (first save requires a name)\n");
            return META_COMMAND_UNRECOGNIZED_COMMAND;
        }
        saveData(table, name);
        snprintf(table->filename, sizeof(table->filename), "%s", name);
        return META_COMMAND_SUCCESS;
    }

    return META_COMMAND_UNRECOGNIZED_COMMAND;
}

PrepareResult prepare_insert(InputBuffer* input_buffer, Statement* statement){
    statement->type = STATEMENT_INSERT;

    strtok(input_buffer->buffer, " ");
    char* id_string = strtok(NULL, " ");
    char* username = strtok(NULL, " ");
    char* email = strtok(NULL, " ");

    if(id_string == NULL || username == NULL || email == NULL){
        return SYNTAX_ERROR;
    }

    int id = atoi(id_string);
    if(id < 0){
        return PREPARE_NEGATIVE_ID;
    }
    if(strlen(username) > COLUMN_USERNAME_SIZE || strlen(email) > COLUMN_EMAIL_SIZE){
        return PREPARE_STATEMENT_TOO_LONG;
    }
    statement->row_to_insert.id = (uint32_t)id;
    strcpy(statement->row_to_insert.username, username);
    strcpy(statement->row_to_insert.email, email);

    return PREPARE_SUCCESS;
}

PrepareResult prepare_select(InputBuffer* input_buffer, Statement* statement){
    statement->type = STATEMENT_SELECT;

    strtok(input_buffer->buffer, " ");
    char* filler = strtok(NULL, " ");
    char* database = strtok(NULL, " ");
    
    char* clause = strtok(NULL, " ");
    char* condition = strtok(NULL, " ");

    
    if(filler == NULL || strcmp(filler, "from") != 0 || database == NULL){
        return SYNTAX_ERROR;
    }
    strcpy(statement->database_name, database);

    if(clause != NULL){
        if(strcmp(clause, "where") != 0 || condition == NULL){
            return SYNTAX_ERROR;
        }

        int raw_id = atoi(condition);

        //fprintf(stderr, "[debug] clause='%s' condition='%s' raw_id=%d\n",
        //clause, condition, raw_id);

        if(raw_id < 0) return PREPARE_NEGATIVE_ID;

        statement->id_to_select = (uint32_t)raw_id;
        statement->type = STATEMENT_SELECT_WHERE;
    }

    return PREPARE_SUCCESS;

}

PrepareResult prepare_statement(InputBuffer *input_buffer, Statement *statement){
    if(strncmp(input_buffer->buffer, "insert", 6) == 0){
        return prepare_insert(input_buffer, statement);
    }
    if(strncmp(input_buffer->buffer, "select", 6) == 0){
        return prepare_select(input_buffer, statement);
    }

    return PREPARE_UNRECOGNIZED_STATEMENT;
}

#ifdef _WIN32
ssize_t getline(char **lineptr, size_t *n, FILE *stream) {
    if (!*lineptr) { *n = 128; *lineptr = malloc(*n); }
    int c; size_t len = 0;
    while ((c = fgetc(stream)) != EOF) {
        if (len + 1 >= *n) { *n *= 2; *lineptr = realloc(*lineptr, *n); }
        (*lineptr)[len++] = c;
        if (c == '\n') break;
    }
    if (len == 0) return -1;
    (*lineptr)[len] = '\0';
    return len;
}
#endif

ExecuteResult execute_statement(Statement *statement, Table* table){
    switch(statement->type){
        case(STATEMENT_INSERT):
            return execute_insert(statement, table);

        case(STATEMENT_SELECT):
            if(table->filename[0] == '\0'){
                return EXECUTE_TABLE_NOT_OPEN;
            }
            if(statement->database_name[0] != '\0' &&
               strcmp(statement->database_name, table->filename) != 0){
                return EXECUTE_TABLE_NOT_OPEN;
            }
            return execute_select(table);
        case(STATEMENT_SELECT_WHERE):
            if(table->filename[0] == '\0'){
                return EXECUTE_TABLE_NOT_OPEN;
            }
            if(statement->database_name[0] != '\0' &&
               strcmp(statement->database_name, table->filename) != 0){
                return EXECUTE_TABLE_NOT_OPEN;
            }
            return execute_select_where(table, statement->id_to_select);
    }
    return EXECUTE_SUCCESS;
}

void read_input(InputBuffer *input_buffer){
    ssize_t bytes_read =
        getline(&(input_buffer->buffer),
                &(input_buffer->buffer_length), stdin);

    if(bytes_read <= 0){
        printf("Error reading input");
        exit(EXIT_FAILURE);
    }

    // Ignore trailing newline
    input_buffer->buffer_length = bytes_read - 1;
    input_buffer->buffer[bytes_read - 1] = 0;
}

void serialize_row(Row* source, void* destination){
    memcpy((char*)destination + ID_OFFSET, &(source->id), ID_SIZE);
    memcpy((char*)destination + USERNAME_OFFSET, &(source->username), USERNAME_SIZE);
    memcpy((char*)destination + EMAIL_OFFSET, &(source->email), EMAIL_SIZE);
}

void deserialize_row(void* source, Row* destination){
    memcpy(&(destination->id), (char*)source + ID_OFFSET, ID_SIZE);
    memcpy(&(destination->username), (char*)source + USERNAME_OFFSET, USERNAME_SIZE);
    memcpy(&(destination->email), (char*)source + EMAIL_OFFSET, EMAIL_SIZE);
}

void* row_slot(Table* table, uint32_t row_num){
    uint32_t page_num = row_num / ROWS_PER_PAGE; 
    void* page = table->pages[page_num];
    if(page == NULL){
        page = table->pages[page_num] = malloc(PAGE_SIZE);
    }
    uint32_t row_offset = row_num % ROWS_PER_PAGE;
    uint32_t byte_offset = row_offset * ROW_SIZE;
    return (char*)page + byte_offset;
}

void saveData(Table* table, const char* filename){
    char path[256];
    snprintf(path, sizeof(path), "%s.db", filename);
    FILE* file = fopen(path, "wb");
    if(file == NULL){
        printf("Error opening file.\n");
        return;
    }
    for(uint32_t i = 0;i < table->number_of_rows; i++){
        Row row;
        deserialize_row(row_slot(table, i), &row);
        fwrite(&row, sizeof(Row), 1, file);
    }
    fclose(file);
    printf("Saved %u rows to %s\n", table->number_of_rows, filename);
}

void loadData(Table* table, const char* filename){
    char path[256];
    snprintf(path, sizeof(path), "%s.db", filename);
    FILE* file = fopen(path, "rb");
    if(file == NULL){
        printf("Error opening file.\n");
        return;
    }
    Row row;
    while(fread(&row, sizeof(Row), 1, file) == 1){
        Statement statement;
        statement.type = STATEMENT_INSERT;
        statement.row_to_insert = row;
        execute_insert(&statement, table);
    }
    fclose(file);
    printf("Loaded %u rows from %s\n", table->number_of_rows, filename);
}


Table* new_table(){
    Table* table = (Table*)malloc(sizeof(Table));
    table->number_of_rows = 0;
    table->btree = NULL;
    table->filename[0] = '\0'; // Initialize filename to an empty string
    for(uint32_t i = 0; i < TABLE_MAX_PAGES; i++){
        table->pages[i] = NULL;
    }
    return table;
}

void free_table(Table* table){
    for(uint32_t i = 0; i < TABLE_MAX_PAGES; i++){
        free(table->pages[i]);
    }
    if(table->btree != NULL){
        freeBTree(table->btree->root);
    }
    free(table->btree);
    free(table);
}

ExecuteResult execute_insert(Statement* statement, Table* table){
    if(table->number_of_rows >= TABLE_MAX_ROWS){
        return EXECUTE_TABLE_FULL;
    }

    Row* row_to_insert = &(statement->row_to_insert);

    serialize_row(row_to_insert, row_slot(table, table->number_of_rows));

    RID rid = {table->number_of_rows / ROWS_PER_PAGE, table->number_of_rows % ROWS_PER_PAGE};
    table->btree = insertion(table->btree, row_to_insert->id, rid);
    table->number_of_rows++;

    return EXECUTE_SUCCESS;
}

ExecuteResult execute_select(Table* table){
    if(table->number_of_rows == 0){
        return EXECUTE_TABLE_EMPTY;
    }
    block_t* leftMost = leftmostLeaf(table->btree->root);
    RID rid;
    Row row;
    while(leftMost != NULL && isLeaf(leftMost)){
        for(int i = 1; i <= leftMost->num_keys; i++){
            rid.row_page_id = leftMost->keys[i].row_page_id;
            rid.row_slot_id = leftMost->keys[i].row_slot_id;
            deserialize_row(row_slot(table, rid.row_page_id * ROWS_PER_PAGE + rid.row_slot_id), &row);
            print_row(&row);
        }
        leftMost = leftMost->next;
    }
    return EXECUTE_SUCCESS;
}

ExecuteResult execute_select_where(Table *table, uint32_t id){
    // fprintf(stderr, "[debug] execute_select_where(id=%u)\n", id);
    if(table->btree == NULL || table->number_of_rows == 0){
        return EXECUTE_TABLE_EMPTY;
    }
    int blocksVisited = 0;
    RID *rid = search(table->btree, id, &blocksVisited);

    if(rid == NULL){
        return EXECUTE_ROW_NOT_FOUND;
    }
    Row row;
    deserialize_row(row_slot(table, rid->row_page_id * ROWS_PER_PAGE + rid->row_slot_id), &row);
    print_row(&row);
    free(rid);
    return EXECUTE_SUCCESS;
}

void print_row(Row* row){
    printf("%u, %s, %s\n", row->id, row->username, row->email);
}

void print_prompt(void){
    printf("db > ");
}