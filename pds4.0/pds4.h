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
#define MAXTABLES 100
#define MAXRELATIONS 100
struct table_ndx{
    int key;
    long long loc;
    int is_deleted;
    int old_key;
};
struct tableInfo{
    FILE*dbfile;//file ptr to iterate on actual file
    FILE*ndxfile;//file ptr to iterate on index file
    char dbname[50];
    char ndxname[50];
    int statusdb;
    int statusndx ;
    struct table_ndx ndxarray[MAXN];
    int rec_size;
    int rec_count;
};
struct relEntry{
    int key1;
    int key2;
    int is_deleted;
};
struct relInfo{
    FILE* relfile;
    char rel_name[100];
    char primary_table[100];
    char secondary_table[100];
    int rel_status;
};
struct dbinfo{
    struct relInfo rel_info[MAXRELATIONS];
    struct tableInfo table[MAXTABLES];
    int num_table;
    int num_rel;
    char dbname[100];
    int db_status;
};
extern struct dbinfo db_info;
struct tableInfo* get_table_info(char* name);
int create_table(char *tablename, int rec_size);
int open_table(char *tablename, int rec_size);
int store_table(int key ,void*c, char* tablename);
int get_table(void*c, int key, char *tablename);
int close_table(struct tableInfo* table);
int update_table(void*c,int key, char*tablename);
int delete_table(int key, char*tablename);
int undelete_table(int key, char*tablename);
int db_create(char *dbname);
int db_open(char *tablename);
int db_close();

//functions for relationship table
int create_rel(char*relname,char *primarytable, char*secondarytable);
int open_rel(char *relname);
int store_rel(int key1,int key2,char* relname);
int get_rel(void *related_rec, int search_rel_key, char*relname);
int delete_rel(int key1,char *tname,char*relname);
int close_rel(struct relInfo* relinfo);