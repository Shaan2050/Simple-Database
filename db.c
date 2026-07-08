#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>

#ifdef __APPLE__
#include <sys/types.h>
#endif

#ifdef _WIN32
typedef long long ssize_t;
#endif

#define COLUMN_USERNAME_SIZE 32
#define COLUMN_EMAIL_SIZE 255
#define TABLE_MAX_PAGES 100

#define size_of_attribute(Struct, Attribute) sizeof(((Struct*)0) -> Attribute)

typedef struct{
    char *buffer;
    size_t buffer_length;
    size_t input_length;
} InputBuffer;

typedef enum{
    META_COMMAND_SUCCESS,
    META_COMMAND_UNRECOGNIZED_COMMAND
} MetaCommand;

typedef enum{
    PREPARE_SUCCESS,
    PREPARE_NEGATIVE_ID,
    PREPARE_UNRECOGNIZED_STATEMENT,
    PREPARE_STATEMENT_TOO_LONG,
    SYNTAX_ERROR
} PrepareResult;

typedef enum{
    STATEMENT_INSERT,
    STATEMENT_SELECT
} StatementType;

typedef enum{
    EXECUTE_SUCCESS,
    EXECUTE_TABLE_FULL,
    EXECUTE_TABLE_EMPTY
} ExecuteResult;

typedef struct{
    uint32_t id;
    char username[COLUMN_USERNAME_SIZE + 1];
    char email[COLUMN_EMAIL_SIZE + 1];
} Row;

typedef struct{
    StatementType type;
    Row row_to_insert;
    char database_name[100];
} Statement;

#define ID_SIZE        size_of_attribute(Row, id)
#define USERNAME_SIZE  size_of_attribute(Row, username)
#define EMAIL_SIZE     size_of_attribute(Row, email)
#define ID_OFFSET      0
#define USERNAME_OFFSET (ID_OFFSET + ID_SIZE)
#define EMAIL_OFFSET    (USERNAME_OFFSET + USERNAME_SIZE)

#define PAGE_SIZE 4096
#define ROW_SIZE        (ID_SIZE + USERNAME_SIZE + EMAIL_SIZE)
#define ROWS_PER_PAGE   (PAGE_SIZE / ROW_SIZE)
#define TABLE_MAX_ROWS  (TABLE_MAX_PAGES * ROWS_PER_PAGE)

typedef struct{
    uint32_t number_of_rows;
    void* pages[TABLE_MAX_PAGES];
} Table;

void read_input(InputBuffer *input_buffer);
void print_row(Row* row);
void print_prompt(void);
ExecuteResult execute_insert(Statement* statement, Table* table);
ExecuteResult execute_select(Statement* statement, Table* table);
ExecuteResult execute_statement(Statement* statement, Table* table);
void* row_slot(Table* table, uint32_t row_num);
Table* new_table();
void free_table(Table* table);
void saveData(Table* table, const char* filename);
void loadData(Table* table, const char* filename);
MetaCommand do_meta_command(InputBuffer *input_buffer, Table* table);
PrepareResult prepare_statement(InputBuffer *input_buffer, Statement *statement);
PrepareResult prepare_insert(InputBuffer* input_buffer, Statement* statement);
PrepareResult prepare_select(InputBuffer* input_buffer, Statement* statement);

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

int main(int argc, char *argv[]){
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
        }
    }
}

MetaCommand do_meta_command(InputBuffer *input_buffer, Table* table){
     if(strcmp(input_buffer->buffer, ".exit") == 0){
            exit(EXIT_SUCCESS);
     } else if(strcmp(input_buffer->buffer, ".save") == 0){
            saveData(table, "data.db");
            return META_COMMAND_SUCCESS;
     } else{
        return META_COMMAND_UNRECOGNIZED_COMMAND;
     }
}

PrepareResult prepare_insert(InputBuffer* input_buffer, Statement* statement){
    statement->type = STATEMENT_INSERT;

    char* keyword = strtok(input_buffer->buffer, " ");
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

    char* keyword = strtok(input_buffer->buffer, " ");
    char* filler = strtok(NULL, " ");
    char* database = strtok(NULL, " ");

    if(filler == NULL || database == NULL){
        return SYNTAX_ERROR;
    }
    strcpy(statement->database_name, database);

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
            loadData(table, statement->database_name);
            return execute_select(statement, table);
    }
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
    FILE* file = fopen(filename, "ab");
    if(file == NULL){
        printf("Error opening file.\n");
        return;
    }
    for(int i = 0;i < table->number_of_rows; i++){
        Row row;
        deserialize_row(row_slot(table, i), &row);
        fwrite(&row, sizeof(Row), 1, file);
    }
    fclose(file);
}

void loadData(Table* table, const char* filename){
    strncat(filename, ".db", 3);
    FILE* file = fopen(filename, "rb");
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
}

Table* new_table(){
    Table* table = (Table*)malloc(sizeof(Table));
    table->number_of_rows = 0;
    for(uint32_t i = 0; i < TABLE_MAX_PAGES; i++){
        table->pages[i] = NULL;
    }
    return table;
}

void free_table(Table* table){
    for(uint32_t i = 0; i < TABLE_MAX_PAGES; i++){
        free(table->pages[i]);
    }
    free(table);
}

ExecuteResult execute_insert(Statement* statement, Table* table){
    if(table->number_of_rows >= TABLE_MAX_ROWS){
        return EXECUTE_TABLE_FULL;
    }

    Row* row_to_insert = &(statement->row_to_insert);

    serialize_row(row_to_insert, row_slot(table, table->number_of_rows));
    table->number_of_rows++;

    return EXECUTE_SUCCESS;
}

ExecuteResult execute_select(Statement* statement, Table* table){
    if(table->number_of_rows == 0){
        return EXECUTE_TABLE_EMPTY;
    }
    Row row;
    for(uint32_t i = 0; i < table->number_of_rows;i++){
        deserialize_row(row_slot(table, i), &row);
        print_row(&row);
    }
    return EXECUTE_SUCCESS;
}

void print_row(Row* row){
    printf("%d, %s, %s\n", row->id, row->username, row->email);
}

void print_prompt(void){
    printf("db > ");
}