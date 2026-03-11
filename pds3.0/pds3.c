#include "pds3.h"
struct dbinfo db_info = {
    .rel_info.rel_status = DB_CLOSE,
    .db_status = DB_CLOSE
};
#define rel_info db_info.rel_info
struct tableInfo *get_table_info(char *tablename){
    char name[100];
    strcpy(name,tablename);
    strcat(name,".bin");
    for(int i = 0;i<db_info.num_table;i++){
        if(!strcmp(name,db_info.table[i].dbname)){
            return &db_info.table[i];
        }
    }
    return NULL;
}
int db_create(char *dbname1, char*dbname2){
    if(!dbname1 || !dbname2)return FAILURE;
    if(create_table(dbname1) == FAILURE)return FAILURE;
    if(create_table(dbname2) == FAILURE){close_table(&db_info.table[0]);return FAILURE;}
    return SUCCESS;
}
int db_open(char *tablename1, int rec_size1, char *tablename2, int rec_size2){
    if(!tablename1 || !tablename2)return FAILURE;
    int saved = db_info.num_table;
    if(open_table(tablename1, rec_size1) == FAILURE){
        db_info.num_table = saved;
        return FAILURE;
    }
    if(open_table(tablename2, rec_size2) == FAILURE){
        close_table(&db_info.table[db_info.num_table - 1]);
        db_info.num_table = saved;
        return FAILURE;
    }
    db_info.db_status = DB_OPEN;
    return SUCCESS;
}
int create_table(char *dbname){
    if(!dbname)return FAILURE;
    char dbfilename[50], ndxfilename[50];
    strcpy(dbfilename, dbname);
    strcpy(ndxfilename, dbname);
    strcat(dbfilename, ".bin");
    strcat(ndxfilename, ".ndx");
    FILE* temp = fopen(dbfilename,"wb");
    FILE* temp1 = fopen(ndxfilename,"wb");
    if(!temp || !temp1)return FAILURE;
    int rec_count = 0;
    fwrite(&rec_count,sizeof(int),1,temp1);
    fclose(temp);
    fclose(temp1);
    return SUCCESS;
}
int open_table(char *dbname, int rec_size){
    if (db_info.num_table >= MAXTABLES)
        return FAILURE;
    if(!dbname)return FAILURE;
    char *dbfilename = (char*)malloc(50*sizeof(char));
    char *ndxfilename = (char*)malloc(50*sizeof(char));
    // char dbfilename[50],ndxfilename[50];
    strcpy(dbfilename,dbname);
    strcpy(ndxfilename,dbname);
    strcat(dbfilename,".bin");
    strcat(ndxfilename,".ndx");
    int ind = db_info.num_table;
    db_info.table[ind].dbfile = fopen(dbfilename,"rb+");
    db_info.table[ind].ndxfile = fopen(ndxfilename,"rb+");
    if(db_info.table[ind].dbfile == NULL || db_info.table[ind].ndxfile == NULL){
        db_info.table[ind].dbfile = NULL;
        db_info.table[ind].ndxfile = NULL;
        db_info.table[ind].dbname = NULL;
        db_info.table[ind].ndxname = NULL;
        db_info.table[ind].statusdb = DB_CLOSE;
        free(dbfilename),free(ndxfilename);
        return FAILURE;
    }
    db_info.table[ind].dbname = dbfilename;
    db_info.table[ind].ndxname = ndxfilename;
    db_info.table[ind].statusdb = DB_OPEN;
    db_info.table[ind].statusndx = DB_OPEN;
    db_info.table[ind].rec_size = rec_size;
    fseek(db_info.table[ind].ndxfile,0,SEEK_SET);
    fread(&db_info.table[ind].rec_count,sizeof(int),1,db_info.table[ind].ndxfile);
    if (db_info.table[ind].rec_count >= MAXN){
        return FAILURE;
    }
    fread(db_info.table[ind].ndxarray, sizeof(struct table_ndx), db_info.table[ind].rec_count, db_info.table[ind].ndxfile);
    db_info.num_table++;
    return SUCCESS;
}
int store_table(int key, void*c,char* tablename){
    if (db_info.db_status == DB_CLOSE)
        return FAILURE;
    struct tableInfo *table = get_table_info(tablename);
    if(!table)return FAILURE;
    if (table->rec_count >= MAXN) return FAILURE;
    fseek(table->dbfile,0,SEEK_END);
    long long loc = ftell(table->dbfile);
    table->ndxarray[table->rec_count].key = key;
    table->ndxarray[table->rec_count].loc = loc;
    table->ndxarray[table->rec_count].is_deleted = 0;
    table->ndxarray[table->rec_count].old_key = -1;
    fwrite(&key,sizeof(int),1,table->dbfile);
    fwrite(c,table->rec_size,1,table->dbfile);
    table->rec_count++;
    return SUCCESS;
}

int get_table(void*c,int key,char* tablename){    
    if(db_info.db_status == DB_CLOSE)return FAILURE;
    struct tableInfo *table = get_table_info(tablename);
    if(!table)return FAILURE;
    bool flag = false;
    for(int i = 0;i<table->rec_count;i++){
        if(table->ndxarray[i].key == key){
            fseek(table->dbfile,table->ndxarray[i].loc + sizeof(int),SEEK_SET);
            flag = true;
            break;
        }
    }
    if(!flag)return FAILURE;
    fread(c,table->rec_size,1,table->dbfile);
    return SUCCESS;
}

int close_table(struct tableInfo* table){
    if(table->statusdb == DB_CLOSE){ return FAILURE; }
    fseek(table->ndxfile,0,SEEK_SET);
    fwrite(&table->rec_count,sizeof(int),1,table->ndxfile);
    fwrite(table->ndxarray, sizeof(struct table_ndx), table->rec_count, table->ndxfile);
    fclose(table->ndxfile);
    fclose(table->dbfile);
    table->statusdb = DB_CLOSE;
    table->statusndx = DB_CLOSE;
    return SUCCESS;
}

int db_close(){
    if(db_info.db_status == DB_CLOSE)return FAILURE;
    for(int i = 0;i<db_info.num_table;i++){
        if(close_table(&db_info.table[i]) == FAILURE)return FAILURE;
    }
    db_info.num_table = 0;
    db_info.db_status = DB_CLOSE;
    return SUCCESS;
}
int update_table(void *c,int key, char* tablename){
    struct tableInfo *table = get_table_info(tablename);
    if (!table)return FAILURE;
    if(table->statusdb == DB_CLOSE || key< 0)return FAILURE;
    bool flag = false;
    for(int i = 0;i<table->rec_count;i++){
        if(table->ndxarray[i].key == key){
            fseek(table->dbfile,table->ndxarray[i].loc + sizeof(int),SEEK_SET);
            flag = true;
            break;
        }
    }
    if(!flag)return FAILURE;
    fwrite(c,table->rec_size,1,table->dbfile);
    return SUCCESS;
}
int delete_table(int key, char*tablename){
    struct tableInfo * table = get_table_info(tablename);
    if (!table)
        return FAILURE;

    if(table->statusdb == DB_CLOSE)return FAILURE;
    for(int i = 0;i<table->rec_count;i++){
        if(table->ndxarray[i].key == key){
            table->ndxarray[i].key = -1;
            table->ndxarray[i].is_deleted = 1;
            table->ndxarray[i].old_key = key;
            return delete_rel(key,tablename);
        }
    }
    return FAILURE;
}
int undelete_table(int key,char *tablename){
    struct tableInfo* table = get_table_info(tablename);
    if(!table)return FAILURE;
    if(table->dbfile ==NULL){
        return FAILURE;
    }
    for(int i = 0;i<table->rec_count;i++){
        if(table->ndxarray[i].is_deleted == 1 && table->ndxarray[i].old_key == key){
            table->ndxarray[i].is_deleted = 0;
            table->ndxarray[i].key = key;
            table->ndxarray[i].old_key = -1;
            return SUCCESS;
        }
    }
    return FAILURE;
}



//relation table;
int create_rel(char *relfilename,char* primarytable, char *secondarytable){
    if(!primarytable || !secondarytable)return FAILURE;
    char primary[100],secondary[100];
    strcpy(primary,primarytable);
    strcpy(secondary,secondarytable);
    FILE* temp = fopen(relfilename,"wb");
    if(!temp)return FAILURE;
    fwrite(primary,sizeof(primary),1,temp);
    fwrite(secondary,sizeof(secondary),1,temp);
    fclose(temp);
    return SUCCESS;
}
int open_rel(char *relname){
    if(db_info.db_status == DB_CLOSE || rel_info.rel_status == DB_OPEN)return FAILURE;
    rel_info.relfile = fopen(relname,"rb+");
    if(!rel_info.relfile)return FAILURE;
    rel_info.rel_name = relname;
    rel_info.primary_table = (char *)(malloc(100*sizeof(char)));
    rel_info.secondary_table = (char *)(malloc(100 * sizeof(char)));
    fread(rel_info.primary_table,100,1,rel_info.relfile);
    fread(rel_info.secondary_table,100,1,rel_info.relfile);
    if(get_table_info(rel_info.primary_table) == NULL || get_table_info(rel_info.secondary_table) ==NULL)
    {
        free(rel_info.primary_table),free(rel_info.secondary_table);
        return FAILURE;
    }
    rel_info.rel_status = DB_OPEN;
    return SUCCESS;
}
int store_rel(int key1, int key2){
    if (db_info.db_status == DB_CLOSE || rel_info.rel_status == DB_CLOSE)
        return FAILURE;
    void *temp1 = malloc(db_info.table[0].rec_size);
    void *temp2 = malloc(db_info.table[1].rec_size);
    if(!temp1 || !temp2)return FAILURE;
    if(get_table(temp1,key1,rel_info.primary_table) == FAILURE || get_table(temp2,key2,rel_info.secondary_table) == FAILURE){free(temp1),free(temp2);return FAILURE;}
    free(temp1), free(temp2);
    struct relEntry *entry = malloc(sizeof(struct relEntry));
    if(key1 < 0 || key2 < 0 || !entry)return FAILURE;
    entry->key1 = key1;
    entry->key2 = key2;
    entry->is_deleted = 0;
    fseek(rel_info.relfile,0,SEEK_END);
    fwrite(entry,sizeof(struct relEntry),1,rel_info.relfile);
    free(entry);
    return SUCCESS;
}
int get_rel(void *related_rec, int search_rel_key){
    if(rel_info.rel_status == DB_CLOSE)return FAILURE;
    fseek(rel_info.relfile,200,SEEK_SET);
    int key = -1;
    struct relEntry* entry = malloc(sizeof(struct relEntry));
    while(fread(entry,sizeof(struct relEntry),1,rel_info.relfile)){
        if(entry->key1 == search_rel_key && entry->is_deleted == 0){
            key = entry->key2;
            break;
        }
    }   
    free(entry);
    if(key == -1)return FAILURE;
    int val = get_table(related_rec,key,rel_info.secondary_table);
    return val;
}
int delete_rel(int key,char *tname){
    if(key < 0 || !tname)return FAILURE;
    if(rel_info.rel_status == DB_CLOSE)return SUCCESS;
    bool index = 0;
    if(strcmp(rel_info.primary_table,tname) == 0 || strcmp(rel_info.secondary_table,tname) == 0){
        if(strcmp(rel_info.secondary_table,tname) == 0){
            index = 1;
        }
    }else{
        return FAILURE;
    } 
    fseek(rel_info.relfile,200,SEEK_SET);
    struct relEntry* entry = malloc(sizeof(struct relEntry));
    while(fread(entry,sizeof(struct relEntry),1,rel_info.relfile)){
        if(index == 0){
            if(entry->key1 == key){
                entry->is_deleted = 1;
                fseek(rel_info.relfile,-sizeof(struct relEntry),SEEK_CUR);
                fwrite(entry,sizeof(struct relEntry),1,rel_info.relfile);
                free(entry);
                return SUCCESS;
            }
        }else{
            if(entry->key2 == key){
                entry->is_deleted = 1;
                fseek(rel_info.relfile, -sizeof(struct relEntry), SEEK_CUR);
                fwrite(entry, sizeof(struct relEntry), 1, rel_info.relfile);
                free(entry);
                return SUCCESS;
            }
        }
    }
    free(entry);
    return FAILURE;
}
int close_rel(){
    if(rel_info.rel_status == DB_CLOSE)return FAILURE;
    fclose(rel_info.relfile);
    rel_info.rel_status = DB_CLOSE;
    free(rel_info.primary_table);
    free(rel_info.secondary_table);
    return SUCCESS;
}