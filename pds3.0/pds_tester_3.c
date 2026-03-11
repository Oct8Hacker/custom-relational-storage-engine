#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pds3.h" // Modify this if your filename is different

typedef struct Hospital
{
	int hospital_id;
	char name[100];
	char address[200];
	char email[50];
} Hospital;

// FIXED: Added curly braces so it acts as a single block in if-else statements
#define TREPORT(a1, a2)                        \
	do                                         \
	{                                          \
		printf("Status: %s - %s\n\n", a1, a2); \
		fflush(stdout);                        \
	} while (0)
void process_line(char *test_case);

// PDS function wrappers mapped to your new parameter order
int pds_create(char *tname1, char *tname2)
{
	return db_create(tname1, tname2);
}

int pds_open(char *tname1, int rec_size1, char *tname2, int rec_size2)
{
	return db_open(tname1, rec_size1, tname2, rec_size2);
}

int add_record(char *tname, int key, void *record)
{
	return store_table(key, record, tname);
}

int search_record(char *tname, int key, void *record)
{
	return get_table(record,key,tname);
}

int update_record(char *tname, int key, void *record)
{
	return update_table(record,key,tname);
}

int delete_record(char *tname, int key)
{
	return delete_table(key, tname);
}

int undelete_record(char *tname, int key)
{
	return undelete_table(key, tname);
}

int pds_close()
{
	return db_close();
}

int rel_create(char *primary, char *secondary)
{
	return create_rel(primary, secondary);
}

int rel_open(char *primary, char *secondary)
{
	/* filename is constructed the same way create_rel does it */
	char filename[110];
	strcpy(filename, primary);
	strcat(filename, "_");
	strcat(filename, secondary);
	strcat(filename, ".dat");
	return open_rel(filename);
}

int rel_store(int key1, int key2)
{
	return store_rel(key1, key2);
}

int rel_search(int key1, void *record)
{
	return get_rel(record, key1);
}

int rel_delete(int key, char *tname)
{
	return delete_rel(key, tname);
}

int rel_close()
{
	return close_rel();
}

// Main
int main(int argc, char *argv[])
{
	FILE *cfptr;
	char test_case[500];

	if (argc != 2)
	{
		fprintf(stderr, "Usage: %s testcasefile\n", argv[0]);
		exit(1);
	}

	cfptr = (FILE *)fopen(argv[1], "r");
	if (!cfptr)
	{
		fprintf(stderr, "Error opening file %s\n", argv[1]);
		exit(1);
	}

	while (fgets(test_case, sizeof(test_case) - 1, cfptr))
	{
		if (!strcmp(test_case, "\n") || !strcmp(test_case, ""))
			continue;
		process_line(test_case);
	}

	fclose(cfptr);
	return 0;
}

void process_line(char *test_case)
{
	char tname1[30], tname2[30];
	char command[15], param1[15], param2[15], info[1024];
	int hospital_id, status, rec_size, expected_status;
	Hospital testHospital;

	rec_size = sizeof(Hospital);

	sscanf(test_case, "%s", command);
	printf("Test case: %s", test_case);
	fflush(stdout);

	if (!strcmp(command, "CREATE"))
	{
		sscanf(test_case, "%s %s %s %s", command, tname1, tname2, param1);
		if (!strcmp(param1, "0"))
			expected_status = SUCCESS;
		else
			expected_status = FAILURE;

		status = pds_create(tname1, tname2);

		if (status == expected_status)
			TREPORT("PASS", "");
		else
		{
			sprintf(info, "pds_create returned status %d", status);
			TREPORT("FAIL", info);
		}
	}
	else if (!strcmp(command, "OPEN"))
	{
		sscanf(test_case, "%s %s %s %s", command, tname1, tname2, param1);
		if (!strcmp(param1, "0"))
			expected_status = SUCCESS;
		else
			expected_status = FAILURE;

		status = pds_open(tname1, rec_size, tname2, rec_size);

		if (status == expected_status)
			TREPORT("PASS", "");
		else
		{
			sprintf(info, "pds_open returned status %d", status);
			TREPORT("FAIL", info);
		}
	}
	else if (!strcmp(command, "STORE"))
	{
		sscanf(test_case, "%s %s %s %s", command, tname1, param1, param2);
		if (!strcmp(param2, "0"))
			expected_status = SUCCESS;
		else
			expected_status = FAILURE;

		sscanf(param1, "%d", &hospital_id);
		testHospital.hospital_id = hospital_id;

		char name[100], address[200], email[50];
		sscanf(test_case, "%*s %*s %*s %*s %s %s %s", name, address, email);

		strcpy(testHospital.name, name);
		strcpy(testHospital.address, address);
		strcpy(testHospital.email, email);

		status = add_record(tname1, hospital_id, &testHospital);

		if (status == expected_status)
			TREPORT("PASS", "");
		else
		{
			sprintf(info, "add_record returned status %d", status);
			TREPORT("FAIL", info);
		}
	}
	else if (!strcmp(command, "SEARCH"))
	{
		sscanf(test_case, "%s %s %s %s", command, tname1, param1, param2);

		char expected_name[100], expected_address[200], expected_email[50];

		if (!strcmp(param2, "0"))
		{
			sscanf(test_case, "%*s %*s %*s %*s %s %s %s", expected_name, expected_address, expected_email);
			expected_status = SUCCESS;
		}
		else
		{
			expected_status = REC_NOT_FOUND;
		}

		sscanf(param1, "%d", &hospital_id);
		status = search_record(tname1, hospital_id, &testHospital);

		if (status != expected_status)
		{
			sprintf(info, "search key: %d; Got status %d", hospital_id, status);
			TREPORT("FAIL", info);
		}
		else
		{
			if (expected_status == SUCCESS)
			{
				if (testHospital.hospital_id == hospital_id &&
					strcmp(testHospital.name, expected_name) == 0 &&
					strcmp(testHospital.address, expected_address) == 0 &&
					strcmp(testHospital.email, expected_email) == 0)
				{
					TREPORT("PASS", "");
				}
				else
				{
					sprintf(info, "Data mismatch... Expected:{%d,%s,%s,%s} Got:{%d,%s,%s,%s}\n",
							hospital_id, expected_name, expected_address, expected_email,
							testHospital.hospital_id, testHospital.name, testHospital.address, testHospital.email);
					TREPORT("FAIL", info);
				}
			}
			else
			{
				TREPORT("PASS", "");
			}
		}
	}
	else if (!strcmp(command, "UPDATE"))
	{
		sscanf(test_case, "%s %s %s %s", command, tname1, param1, param2);
		if (!strcmp(param2, "0"))
			expected_status = SUCCESS;
		else
			expected_status = FAILURE;

		sscanf(param1, "%d", &hospital_id);
		testHospital.hospital_id = hospital_id;

		char name[100], address[200], email[50];
		sscanf(test_case, "%*s %*s %*s %*s %s %s %s", name, address, email);

		strcpy(testHospital.name, name);
		strcpy(testHospital.address, address);
		strcpy(testHospital.email, email);

		status = update_record(tname1, hospital_id, &testHospital);

		if (status == expected_status)
			TREPORT("PASS", "");
		else
		{
			sprintf(info, "update_record returned status %d", status);
			TREPORT("FAIL", info);
		}
	}
	else if (!strcmp(command, "DELETE"))
	{
		sscanf(test_case, "%s %s %s %s", command, tname1, param1, param2);
		if (!strcmp(param2, "0"))
			expected_status = SUCCESS;
		else
			expected_status = FAILURE;

		sscanf(param1, "%d", &hospital_id);
		status = delete_record(tname1, hospital_id);

		if (status == expected_status)
			TREPORT("PASS", "");
		else
		{
			sprintf(info, "delete_record returned status %d", status);
			TREPORT("FAIL", info);
		}
	}
	else if (!strcmp(command, "UNDELETE"))
	{
		sscanf(test_case, "%s %s %s %s", command, tname1, param1, param2);
		if (!strcmp(param2, "0"))
			expected_status = SUCCESS;
		else
			expected_status = FAILURE;

		sscanf(param1, "%d", &hospital_id);
		status = undelete_record(tname1, hospital_id);

		if (status == expected_status)
			TREPORT("PASS", "");
		else
		{
			sprintf(info, "undelete_record returned status %d", status);
			TREPORT("FAIL", info);
		}
	}
	else if (!strcmp(command, "CLOSE"))
	{
		sscanf(test_case, "%s %s", command, param1);
		if (!strcmp(param1, "0"))
			expected_status = SUCCESS;
		else
			expected_status = FAILURE;

		status = pds_close();

		if (status == expected_status)
			TREPORT("PASS", "");
		else
		{
			sprintf(info, "pds_close returned status %d", status);
			TREPORT("FAIL", info);
		}
	}
	else if (!strcmp(command, "REL_CREATE"))
	{
		sscanf(test_case, "%s %s %s %s", command, tname1, tname2, param1);
		expected_status = (!strcmp(param1, "0")) ? SUCCESS : FAILURE;
		status = rel_create(tname1, tname2);
		if (status == expected_status)
			TREPORT("PASS", "");
		else
		{
			sprintf(info, "rel_create returned status %d", status);
			TREPORT("FAIL", info);
		}
	}
	else if (!strcmp(command, "REL_OPEN"))
	{
		sscanf(test_case, "%s %s %s %s", command, tname1, tname2, param1);
		expected_status = (!strcmp(param1, "0")) ? SUCCESS : FAILURE;
		status = rel_open(tname1, tname2);
		if (status == expected_status)
			TREPORT("PASS", "");
		else
		{
			sprintf(info, "rel_open returned status %d", status);
			TREPORT("FAIL", info);
		}
	}
	else if (!strcmp(command, "REL_STORE"))
	{
		int k1, k2;
		sscanf(test_case, "%s %d %d %s", command, &k1, &k2, param1);
		expected_status = (!strcmp(param1, "0")) ? SUCCESS : FAILURE;
		status = rel_store(k1, k2);
		if (status == expected_status)
			TREPORT("PASS", "");
		else
		{
			sprintf(info, "rel_store(%d,%d) returned status %d", k1, k2, status);
			TREPORT("FAIL", info);
		}
	}
	else if (!strcmp(command, "REL_SEARCH"))
	{
		int search_key;
		sscanf(test_case, "%s %d %s", command, &search_key, param1);
		expected_status = (!strcmp(param1, "0")) ? SUCCESS : FAILURE;
		status = rel_search(search_key, &testHospital);
		if (status != expected_status)
		{
			sprintf(info, "rel_search(%d) returned status %d", search_key, status);
			TREPORT("FAIL", info);
		}
		else if (expected_status == SUCCESS)
		{
			char exp_name[100], exp_addr[200], exp_email[50];
			int exp_id;
			sscanf(test_case, "%*s %*s %*s %d %s %s %s", &exp_id, exp_name, exp_addr, exp_email);
			if (testHospital.hospital_id == exp_id &&
				strcmp(testHospital.name,    exp_name)  == 0 &&
				strcmp(testHospital.address, exp_addr)  == 0 &&
				strcmp(testHospital.email,   exp_email) == 0)
			{
				TREPORT("PASS", "");
			}
			else
			{
				sprintf(info, "Data mismatch... Expected:{%d,%s,%s,%s} Got:{%d,%s,%s,%s}",
					exp_id, exp_name, exp_addr, exp_email,
					testHospital.hospital_id, testHospital.name,
					testHospital.address, testHospital.email);
				TREPORT("FAIL", info);
			}
		}
		else
		{
			TREPORT("PASS", "");
		}
	}
	else if (!strcmp(command, "REL_DELETE"))
	{
		/* REL_DELETE <key> <tname> <expected_status> */
		sscanf(test_case, "%s %s %s %s", command, param1, tname1, param2);
		expected_status = (!strcmp(param2, "0")) ? SUCCESS : FAILURE;
		int del_key;
		sscanf(param1, "%d", &del_key);
		status = rel_delete(del_key, tname1);
		if (status == expected_status)
			TREPORT("PASS", "");
		else
		{
			sprintf(info, "rel_delete(%d,%s) returned status %d", del_key, tname1, status);
			TREPORT("FAIL", info);
		}
	}
	else if (!strcmp(command, "REL_CLOSE"))
	{
		sscanf(test_case, "%s %s", command, param1);
		expected_status = (!strcmp(param1, "0")) ? SUCCESS : FAILURE;
		status = rel_close();
		if (status == expected_status)
			TREPORT("PASS", "");
		else
		{
			sprintf(info, "rel_close returned status %d", status);
			TREPORT("FAIL", info);
		}
	}
}