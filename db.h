#include <stdint.h>
#include "btree.h"

#define COLUMN_USERNAME_SIZE 32
#define COLUMN_EMAIL_SIZE 255
#define TABLE_MAX_PAGES 100

#ifdef _WIN32
typedef long long ssize_t;
#endif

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
    STATEMENT_SELECT,
    STATEMENT_SELECT_WHERE
} StatementType;

typedef enum{
    EXECUTE_SUCCESS,
    EXECUTE_TABLE_FULL,
    EXECUTE_TABLE_EMPTY,
    EXECUTE_TABLE_NOT_OPEN,
    EXECUTE_ROW_NOT_FOUND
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
    uint32_t id_to_select; // For SELECT statements with WHERE clause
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
    btree_t* btree;
    char filename[256];
} Table;

void read_input(InputBuffer *input_buffer);
void print_row(Row* row);
void print_prompt(void);
ExecuteResult execute_insert(Statement* statement, Table* table);
ExecuteResult execute_select(Table* table);
ExecuteResult execute_select_where(Table *table, uint32_t id);
ExecuteResult execute_statement(Statement* statement, Table* table);

void* row_slot(Table* table, uint32_t row_num);
void serialize_row(Row* source, void* destination);
void deserialize_row(void* source, Row* destination);

Table* new_table();
void free_table(Table* table);
void saveData(Table* table, const char* filename);
void loadData(Table* table, const char* filename);
MetaCommand do_meta_command(InputBuffer *input_buffer, Table* table);
PrepareResult prepare_statement(InputBuffer *input_buffer, Statement *statement);
PrepareResult prepare_insert(InputBuffer* input_buffer, Statement* statement);
PrepareResult prepare_select(InputBuffer* input_buffer, Statement* statement);