#include "pds1.h"
struct dbInfo db_info;
int size = 0;
int create_db(char *dbname){
    if(!dbname)return FAILURE;
    db_info.statusdb = DB_CLOSE;
    db_info.statusndx = DB_CLOSE;
    char dbfilename[50], ndxfilename[50];
    strcpy(dbfilename, dbname);
    strcpy(ndxfilename, dbname);
    strcat(dbfilename, ".bin");
    strcat(ndxfilename, ".ndx");
    FILE* temp = fopen(dbfilename,"wb");
    FILE* temp1 = fopen(ndxfilename,"wb");
    fclose(temp);
    fclose(temp1);
    return SUCCESS;
}
int open_db(char *dbname, int rec_size){
    if(db_info.statusdb == DB_OPEN|| db_info.statusndx == DB_OPEN)return FAILURE;
    char dbfilename[50],ndxfilename[50];
    strcpy(dbfilename,dbname);
    strcpy(ndxfilename,dbname);
    strcat(dbfilename,".bin");
    strcat(ndxfilename,".ndx");
    db_info.dbfile = fopen(dbfilename,"rb+");
    db_info.ndxfile = fopen(ndxfilename,"rb+");
    if(db_info.dbfile == NULL || db_info.ndxfile == NULL){
        db_info.dbfile = NULL;
        db_info.ndxfile = NULL;
        db_info.dbname = NULL;
        db_info.ndxname = NULL;
        db_info.statusdb = DB_CLOSE;
        return FAILURE;
    }
    db_info.dbname = dbfilename;
    db_info.ndxname = ndxfilename;
    db_info.statusdb = DB_OPEN;
    db_info.statusndx = DB_OPEN;
    db_info.rec_size = rec_size;
    fread(&size,sizeof(size),1,db_info.ndxfile);
    if (size >= MAXN){
        return FAILURE;
    }
    fread(db_info.ndxarray, sizeof(struct db_ndx), size, db_info.ndxfile);
    return SUCCESS;
}
int store_db(int key, void*c){
    if (db_info.statusdb == DB_CLOSE)
        return FAILURE;
    if (size >= MAXN) return FAILURE;
    fseek(db_info.dbfile,0,SEEK_END);
    long long loc = ftell(db_info.dbfile);
    db_info.ndxarray[size].key = key;
    db_info.ndxarray[size].loc = loc;
    db_info.ndxarray[size].is_deleted = 0;
    db_info.ndxarray[size].old_key = -1;
    fwrite(&key,sizeof(int),1,db_info.dbfile);
    fwrite(c,db_info.rec_size,1,db_info.dbfile);
    size++;
    return SUCCESS;
}
int get_db(void*c,int coursecode){    
    if(db_info.statusdb == DB_CLOSE)return FAILURE;
    bool flag = false;
    for(int i = 0;i<size;i++){
        if(db_info.ndxarray[i].key == coursecode){
            fseek(db_info.dbfile,db_info.ndxarray[i].loc + sizeof(int),SEEK_SET);
            flag = true;
            break;
        }
    }
    if(!flag)return FAILURE;
    fread(c,db_info.rec_size,1,db_info.dbfile);
    return SUCCESS;
}
int close_db(){
    if(db_info.statusdb == DB_CLOSE || db_info.statusndx == DB_CLOSE){ return FAILURE; }
    fseek(db_info.ndxfile,0,SEEK_SET);
    fwrite(&size,sizeof(int),1,db_info.ndxfile);
    fwrite(db_info.ndxarray, sizeof(struct db_ndx), size, db_info.ndxfile);
    fclose(db_info.ndxfile);
    fclose(db_info.dbfile);
    db_info.statusdb = DB_CLOSE;
    db_info.statusndx = DB_CLOSE;
    return SUCCESS;
}

int update_db(void *c,int coursecode){
    if(db_info.statusdb == DB_CLOSE || coursecode < 0)return FAILURE;
    bool flag = false;
    for(int i = 0;i<size;i++){
        if(db_info.ndxarray[i].key == coursecode){
            fseek(db_info.dbfile,db_info.ndxarray[i].loc + sizeof(int),SEEK_SET);
            flag = true;
            break;
        }
    }
    if(!flag)return FAILURE;
    fwrite(c,db_info.rec_size,1,db_info.dbfile);
    return SUCCESS;
}
int is_deleted(int key){
    if(db_info.statusdb == DB_CLOSE)return FAILURE;
    for(int i = 0;i<size;i++){
        if(db_info.ndxarray[i].key == key){
            db_info.ndxarray[i].key = -1;
            db_info.ndxarray[i].is_deleted = 1;
            db_info.ndxarray[i].old_key = key;
            return SUCCESS;
        }
    }
    return FAILURE;
}
int undelete_db(int key){

    if(db_info.dbfile ==NULL){
        return FAILURE;
    }
    for(int i = 0;i<size;i++){
        if(db_info.ndxarray[i].is_deleted != -1 && db_info.ndxarray[i].old_key == key){
            db_info.ndxarray[i].is_deleted = 0;
            db_info.ndxarray[i].key = key;
            db_info.ndxarray[i].old_key = -1;
            return SUCCESS;
        }
    }
    return FAILURE;
}