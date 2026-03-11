#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#define SUCCESS 0
#define FAILURE 1
#define REC_NOT_FOUND 1
#define DB_OPEN 0
#define DB_CLOSE 1
#define MAXN 100
#define MAXTABLES 2
struct table_ndx{
    int key;
    long long loc;
    int is_deleted;
    int old_key;
};
struct tableInfo{
    FILE*dbfile;//file ptr to iterate on actual file
    FILE*ndxfile;//file ptr to iterate on index file
    char *dbname;
    char *ndxname;
    int statusdb;
    int statusndx ;
    struct table_ndx ndxarray[MAXN];
    int rec_size;
    int rec_count;
};
struct dbinfo{
    struct tableInfo table[MAXTABLES];
    int num_table;
    int db_status;
};
extern struct dbinfo db_info;
struct tableInfo* get_table_info(char* name);
int create_table(char *tablename);
int open_table(char *tablename, int rec_size);
int store_table(int key ,void*c, char* tablename);
int get_table(void*c, int key, char *tablename);
int close_table(struct tableInfo* table);
int update_table(void*c,int key, char*tablename);
int delete_table(int key, char*tablename);
int undelete_table(int key, char*tablename);
int db_create(char *tablename1, char* tablename2);
int db_open(char *tablename1, int rec_size1, char *tablename2, int rec_size2);
int db_close();