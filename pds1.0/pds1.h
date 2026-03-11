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
struct db_ndx{
    int key;
    long long loc;
    int is_deleted;
    int old_key;
};
struct dbInfo{
    FILE*dbfile;//file ptr to iterate on actual file
    FILE*ndxfile;//file ptr to iterate on index file
    char *dbname;
    char *ndxname;
    int statusdb;
    int statusndx ;
    struct db_ndx ndxarray[MAXN];
    int rec_size;
};
extern struct dbInfo cdb_info;
int create_db(char *dbname);
int open_db(char *dbnamee, int rec_size);
int store_db(int key ,void*c);
int get_db(void*c, int coursecode);
int close_db();
int update_db(void*c,int coursecode);
int is_deleted(int key);
int undelete_db(int key);
// void print_index_array(void);//debugging
/*int create_coursedb(char *dbname) fopen wb mode */
/*int open_coursedb(char *dbname)* fopen in rb+/
/*int store_coursedb(struct course*c) fseek ,fwrite*/
/*int getcoursedb(struct course*coutput, int ocursecode)*/
/*int close_coursedb(char *dbname) fclose*/
/*0 is success and 1 for failure*/