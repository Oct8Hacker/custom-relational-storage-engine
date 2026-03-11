#include "pds4.h"
struct dbinfo db_info;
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
int db_create(char *dbname){
    db_info.db_status=DB_CLOSE;
    db_info.num_table=0;
    db_info.num_rel=0;
    char schfilename[100];
    strcpy(schfilename,dbname);
    strcat(schfilename,".sch");
    strcpy(db_info.dbname,dbname);
    FILE* temp = fopen(schfilename,"rb");
    if(temp == NULL){
        temp = fopen(schfilename,"wb");
        fwrite(&db_info,sizeof(struct dbinfo),1,temp);
        fclose(temp);
        return SUCCESS;
    }
    fclose(temp);
    return FAILURE;
}
int db_open(char *tablename){
    if(!tablename)return FAILURE;
    char schfilename[100];
    strcpy(schfilename,tablename);
    strcat(schfilename,".sch");
    FILE* temp = fopen(schfilename,"rb+");
    if(temp == NULL){
        return FAILURE;
    }
    fread(&db_info,sizeof(struct dbinfo),1,temp);
    fclose(temp);
    db_info.db_status = DB_OPEN;
    for(int i = 0;i<db_info.num_table;i++){
        if(open_table(db_info.table[i].dbname,db_info.table[i].rec_size) == FAILURE){
            db_close();
            db_info.db_status = DB_CLOSE;
            return FAILURE;
        }
    }
    for(int i = 0;i<db_info.num_rel;i++){
        if(open_rel(rel_info[i].rel_name) == FAILURE){
            db_close();
            db_info.db_status = DB_CLOSE;
            return FAILURE;
        }
    }
    return SUCCESS;
}

int create_table(char *dbname, int rec_size){
    if(!dbname || rec_size <= 0)return FAILURE;
    char dbfilename[50], ndxfilename[50];
    strcpy(dbfilename, dbname);
    strcpy(ndxfilename, dbname);
    strcat(dbfilename, ".bin");
    strcat(ndxfilename, ".ndx");
    FILE* temp = fopen(dbfilename,"wb");
    FILE* temp1 = fopen(ndxfilename,"wb");
    if(!temp || !temp1){
        fclose(temp);
        fclose(temp1);
        return FAILURE;
    }
    int rec_count = 0;
    fwrite(&rec_count,sizeof(int),1,temp1);
    fclose(temp);
    fclose(temp1);
    if(open_table(dbname, rec_size) == SUCCESS){
        db_info.num_table++;
        return SUCCESS;
    }
    return FAILURE;
}
int open_table(char *dbname, int rec_size){
    if (db_info.num_table >= MAXTABLES)
        return FAILURE;
    if(!dbname)return FAILURE;
    char *dbfilename = (char*)malloc(50*sizeof(char));
    char *ndxfilename = (char*)malloc(50*sizeof(char));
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
        db_info.table[ind].statusdb = DB_CLOSE;
        free(dbfilename),free(ndxfilename);
        return FAILURE;
    }
    strcpy(db_info.table[ind].dbname,dbfilename);
    strcpy(db_info.table[ind].ndxname,ndxfilename);
    db_info.table[ind].statusdb = DB_OPEN;
    db_info.table[ind].statusndx = DB_OPEN;
    db_info.table[ind].rec_size = rec_size;
    fseek(db_info.table[ind].ndxfile,0,SEEK_SET);
    fread(&db_info.table[ind].rec_count,sizeof(int),1,db_info.table[ind].ndxfile);
    if (db_info.table[ind].rec_count >= MAXN){
        fclose(db_info.table[ind].dbfile);
        fclose(db_info.table[ind].ndxfile);
        free(dbfilename);
        free(ndxfilename);
        return FAILURE;
    }
    fread(db_info.table[ind].ndxarray, sizeof(struct table_ndx), db_info.table[ind].rec_count, db_info.table[ind].ndxfile);
    free(dbfilename);
    free(ndxfilename);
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
        if(table->ndxarray[i].key == key && table->ndxarray[i].is_deleted == 0){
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
    for(int i = 0;i<db_info.num_rel;i++){
        if(close_rel(&rel_info[i]) == FAILURE)return FAILURE;
    }
    char dbfilename[100];
    strccpy(dbfilename,db_info.dbname);
    strcat(dbfilename,".sch");
    FILE *temp = fopen(dbfilename,"wb");
    fwrite(&db_info,sizeof(struct dbinfo),1,temp);
    fclose(temp);
    db_info.db_status = DB_CLOSE;
    return SUCCESS;
}
int update_table(void *c,int key, char* tablename){
    struct tableInfo *table = get_table_info(tablename);
    if (!table)return FAILURE;
    if(table->statusdb == DB_CLOSE || key< 0)return FAILURE;
    bool flag = false;
    for(int i = 0;i<table->rec_count;i++){
        if(table->ndxarray[i].key == key && table->ndxarray[i].is_deleted == 0){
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
        if(table->ndxarray[i].key == key && table->ndxarray[i].is_deleted == 0){
            table->ndxarray[i].key = -1;
            table->ndxarray[i].is_deleted = 1;
            table->ndxarray[i].old_key = key;
            for(int j = 0;j<db_info.num_rel;j++){
                delete_rel(key,tablename,rel_info[j].rel_name);
            }
            return SUCCESS;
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
struct relInfo *get_relation_info(char *relname){
    char name[100];
    strcpy(name, relname);
    strcat(name, ".rel");
    for (int i = 0; i < db_info.num_rel; i++){
        if (!strcmp(name, rel_info[i].rel_name)){
            return &rel_info[i];
        }
    }
    return NULL;
}
int create_rel(char *relfilename,char* primarytable, char *secondarytable){
    if(!primarytable || !secondarytable || db_info.num_rel >= MAXRELATIONS)return FAILURE;
    char primary[100],secondary[100],rel[100];
    strcpy(primary,primarytable);
    strcpy(rel_info[db_info.num_rel].primary_table, primary);
    strcat(primary,".bin");
    strcpy(secondary,secondarytable);
    strcpy(rel_info[db_info.num_rel].secondary_table, secondary);
    strcat(secondary,".bin");
    strcpy(rel,relfilename);
    strcpy(rel_info[db_info.num_rel].rel_name,rel);
    strcat(rel,".rel");
    FILE* temp = fopen(rel,"wb");
    if(!temp)return FAILURE;
    rel_info[db_info.num_rel].rel_status = DB_CLOSE;
    fclose(temp);
    db_info.num_rel++;
    if(open_rel(relfilename) == SUCCESS){
       return SUCCESS;
    }
    db_info.num_rel--;
    return FAILURE;
}
int open_rel(char *relname){
    char relfilename[100];
    strcpy(relfilename,relname);
    strcat(relfilename,".rel");
    struct relInfo* relinfo = get_relation_info(relname);
    if(!relinfo)return FAILURE;
    if(db_info.db_status == DB_CLOSE || relinfo->rel_status == DB_OPEN)return FAILURE;
    relinfo->relfile = fopen(relfilename,"rb+");
    if(!relinfo->relfile)return FAILURE;
    if(get_table_info(relinfo->primary_table) == NULL || get_table_info(relinfo->secondary_table) ==NULL){
        return FAILURE;
    }
    relinfo->rel_status = DB_OPEN;
    return SUCCESS;
}
int store_rel(int key1, int key2, char*relname){
    struct relInfo* relinfo = get_relation_info(relname);
    if (relinfo == NULL || db_info.db_status == DB_CLOSE || relinfo->rel_status == DB_CLOSE)
        return FAILURE;
    struct tableInfo* pt = get_table_info(relinfo->primary_table);
    struct tableInfo* st = get_table_info(relinfo->secondary_table);
    if(!pt || !st) return FAILURE;
    void *temp1 = malloc(pt->rec_size);
    void *temp2 = malloc(st->rec_size);
    if(!temp1 || !temp2){free(temp1);free(temp2);return FAILURE;}
    if(get_table(temp1,key1,relinfo->primary_table) == FAILURE || get_table(temp2,key2,relinfo->secondary_table) == FAILURE){free(temp1),free(temp2);return FAILURE;}
    free(temp1), free(temp2);
    struct relEntry *entry = malloc(sizeof(struct relEntry));
    if(key1 < 0 || key2 < 0 || !entry)return FAILURE;
    entry->key1 = key1;
    entry->key2 = key2;
    entry->is_deleted = 0;
    fseek(relinfo->relfile,0,SEEK_END);
    fwrite(entry,sizeof(struct relEntry),1,relinfo->relfile);
    free(entry);
    return SUCCESS;
}
int get_rel(void *related_rec, int search_rel_key, char*relname){
    struct relInfo* relinfo = get_relation_info(relname);
    if(relinfo == NULL || relinfo->rel_status == DB_CLOSE)return FAILURE;
    int key = -1;
    struct relEntry* entry = malloc(sizeof(struct relEntry));
    fseek(relinfo->relfile,0,SEEK_SET);
    while(fread(entry,sizeof(struct relEntry),1,relinfo->relfile)){
        if(entry->key1 == search_rel_key && entry->is_deleted == 0){
            key = entry->key2;
            break;
        }
    }   
    free(entry);
    if(key == -1)return FAILURE;
    int val = get_table(related_rec,key,relinfo->secondary_table);
    return val;
}
int delete_rel(int key,char *tname, char*relname){
    struct relInfo* relinfo = get_relation_info(relname);
    if(relinfo == NULL || key < 0 || !tname)return FAILURE;
    if(relinfo->rel_status == DB_CLOSE)return SUCCESS;
    bool index = 0;
    if(strcmp(relinfo->primary_table,tname) == 0 || strcmp(relinfo->secondary_table,tname) == 0){
        if(strcmp(relinfo->secondary_table,tname) == 0){
            index = 1;
        }
    }else{
        return FAILURE;
    }
    struct relEntry* entry = malloc(sizeof(struct relEntry));
    fseek(relinfo->relfile,0,SEEK_SET);
    while(fread(entry,sizeof(struct relEntry),1,relinfo->relfile)){
        if(index == 0){
            if(entry->key1 == key && entry->is_deleted == 0){
                entry->is_deleted = 1;
                fseek(relinfo->relfile,-sizeof(struct relEntry),SEEK_CUR);
                fwrite(entry,sizeof(struct relEntry),1,relinfo->relfile);
                free(entry);
                return SUCCESS;
            }
        }else{
            if(entry->key2 == key && entry->is_deleted == 0){
                entry->is_deleted = 1;
                fseek(relinfo->relfile, -sizeof(struct relEntry), SEEK_CUR);
                fwrite(entry, sizeof(struct relEntry), 1, relinfo->relfile);
                free(entry);
                return SUCCESS;
            }
        }
    }
    free(entry);
    return FAILURE;
}
int close_rel(struct relInfo* relinfo){
    if(!relinfo || relinfo->rel_status == DB_CLOSE)return FAILURE;
    fclose(relinfo->relfile);
    relinfo->rel_status = DB_CLOSE;
    return SUCCESS;
}