#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pds4.h"

typedef struct Hospital
{
	int hospital_id;
	char name[100];
	char address[200];
	char email[50];
} Hospital;

#define TREPORT(a1, a2)                         \
	do                                          \
	{                                           \
		printf("Status: %s - %s\n\n", a1, a2); \
		fflush(stdout);                         \
	} while (0)

void process_line(char *test_case);

static int g_rec_size = 0;

int main(int argc, char *argv[])
{
	FILE *cfptr;
	char test_case[500];

	if (argc != 2)
	{
		fprintf(stderr, "Usage: %s testcasefile\n", argv[0]);
		exit(1);
	}

	cfptr = fopen(argv[1], "r");
	if (!cfptr)
	{
		fprintf(stderr, "Error opening file %s\n", argv[1]);
		exit(1);
	}

	g_rec_size = sizeof(Hospital);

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
	char tname1[100];
	char command[30], param1[30], param2[30], info[1024];
	int hospital_id, status, expected_status;
	Hospital testHospital;

	sscanf(test_case, "%s", command);
	printf("Test case: %s", test_case);
	fflush(stdout);

	if (!strcmp(command, "DB_CREATE"))
	{
		/* DB_CREATE dbname expected_status */
		sscanf(test_case, "%s %s %s", command, tname1, param1);
		expected_status = !strcmp(param1, "0") ? SUCCESS : FAILURE;

		status = db_create(tname1);

		if (status == expected_status)
			TREPORT("PASS", "");
		else
		{
			sprintf(info, "db_create returned status %d, expected %d", status, expected_status);
			TREPORT("FAIL", info);
		}
	}
	else if (!strcmp(command, "DB_OPEN"))
	{
		/* DB_OPEN dbname expected_status */
		sscanf(test_case, "%s %s %s", command, tname1, param1);
		expected_status = !strcmp(param1, "0") ? SUCCESS : FAILURE;

		status = db_open(tname1);

		if (status == expected_status)
			TREPORT("PASS", "");
		else
		{
			sprintf(info, "db_open returned status %d, expected %d", status, expected_status);
			TREPORT("FAIL", info);
		}
	}
	else if (!strcmp(command, "CREATE_TABLE"))
	{
		/* CREATE_TABLE tablename expected_status */
		sscanf(test_case, "%s %s %s", command, tname1, param1);
		expected_status = !strcmp(param1, "0") ? SUCCESS : FAILURE;

		status = create_table(tname1, g_rec_size);

		if (status == expected_status)
			TREPORT("PASS", "");
		else
		{
			sprintf(info, "create_table returned status %d, expected %d", status, expected_status);
			TREPORT("FAIL", info);
		}
	}
	else if (!strcmp(command, "STORE"))
	{
		/* STORE tablename key expected_status name address email */
		sscanf(test_case, "%s %s %s %s", command, tname1, param1, param2);
		expected_status = !strcmp(param2, "0") ? SUCCESS : FAILURE;

		sscanf(param1, "%d", &hospital_id);
		testHospital.hospital_id = hospital_id;

		char name[100], address[200], email[50];
		sscanf(test_case, "%*s %*s %*s %*s %s %s %s", name, address, email);

		strcpy(testHospital.name, name);
		strcpy(testHospital.address, address);
		strcpy(testHospital.email, email);

		status = store_table(hospital_id, &testHospital, tname1);

		if (status == expected_status)
			TREPORT("PASS", "");
		else
		{
			sprintf(info, "store_table returned status %d, expected %d", status, expected_status);
			TREPORT("FAIL", info);
		}
	}
	else if (!strcmp(command, "SEARCH"))
	{
		/* SEARCH tablename key expected_status [name address email] */
		sscanf(test_case, "%s %s %s %s", command, tname1, param1, param2);

		char expected_name[100], expected_address[200], expected_email[50];

		if (!strcmp(param2, "0"))
		{
			sscanf(test_case, "%*s %*s %*s %*s %s %s %s", expected_name, expected_address, expected_email);
			expected_status = SUCCESS;
		}
		else
		{
			expected_status = FAILURE;
		}

		sscanf(param1, "%d", &hospital_id);
		status = get_table(&testHospital, hospital_id, tname1);

		if (status != expected_status)
		{
			sprintf(info, "search key: %d; Got status %d, expected %d", hospital_id, status, expected_status);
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
					sprintf(info, "Data mismatch. Expected:{%d,%s,%s,%s} Got:{%d,%s,%s,%s}",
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
		/* UPDATE tablename key expected_status name address email */
		sscanf(test_case, "%s %s %s %s", command, tname1, param1, param2);
		expected_status = !strcmp(param2, "0") ? SUCCESS : FAILURE;

		sscanf(param1, "%d", &hospital_id);
		testHospital.hospital_id = hospital_id;

		char name[100], address[200], email[50];
		sscanf(test_case, "%*s %*s %*s %*s %s %s %s", name, address, email);

		strcpy(testHospital.name, name);
		strcpy(testHospital.address, address);
		strcpy(testHospital.email, email);

		status = update_table(&testHospital, hospital_id, tname1);

		if (status == expected_status)
			TREPORT("PASS", "");
		else
		{
			sprintf(info, "update_table returned status %d, expected %d", status, expected_status);
			TREPORT("FAIL", info);
		}
	}
	else if (!strcmp(command, "DELETE"))
	{
		/* DELETE tablename key expected_status */
		sscanf(test_case, "%s %s %s %s", command, tname1, param1, param2);
		expected_status = !strcmp(param2, "0") ? SUCCESS : FAILURE;

		sscanf(param1, "%d", &hospital_id);
		status = delete_table(hospital_id, tname1);

		if (status == expected_status)
			TREPORT("PASS", "");
		else
		{
			sprintf(info, "delete_table returned status %d, expected %d", status, expected_status);
			TREPORT("FAIL", info);
		}
	}
	else if (!strcmp(command, "UNDELETE"))
	{
		/* UNDELETE tablename key expected_status */
		sscanf(test_case, "%s %s %s %s", command, tname1, param1, param2);
		expected_status = !strcmp(param2, "0") ? SUCCESS : FAILURE;

		sscanf(param1, "%d", &hospital_id);
		status = undelete_table(hospital_id, tname1);

		if (status == expected_status)
			TREPORT("PASS", "");
		else
		{
			sprintf(info, "undelete_table returned status %d, expected %d", status, expected_status);
			TREPORT("FAIL", info);
		}
	}
	else if (!strcmp(command, "DB_CLOSE"))
	{
		/* DB_CLOSE expected_status */
		sscanf(test_case, "%s %s", command, param1);
		expected_status = !strcmp(param1, "0") ? SUCCESS : FAILURE;

		status = db_close();

		if (status == expected_status)
			TREPORT("PASS", "");
		else
		{
			sprintf(info, "db_close returned status %d, expected %d", status, expected_status);
			TREPORT("FAIL", info);
		}
	}
	else if (!strcmp(command, "CREATE_REL"))
	{
		/* CREATE_REL relname primary secondary expected_status */
		char relname[100], primary[100], secondary[100];
		sscanf(test_case, "%s %s %s %s %s", command, relname, primary, secondary, param1);
		expected_status = !strcmp(param1, "0") ? SUCCESS : FAILURE;

		status = create_rel(relname, primary, secondary);

		if (status == expected_status)
			TREPORT("PASS", "");
		else
		{
			sprintf(info, "create_rel returned status %d, expected %d", status, expected_status);
			TREPORT("FAIL", info);
		}
	}
	else if (!strcmp(command, "STORE_REL"))
	{
		/* STORE_REL key1 key2 relname expected_status */
		int key1, key2;
		char relname[100];
		sscanf(test_case, "%s %s %s %s %s", command, param1, param2, relname, info);
		key1 = atoi(param1);
		key2 = atoi(param2);
		expected_status = !strcmp(info, "0") ? SUCCESS : FAILURE;

		status = store_rel(key1, key2, relname);

		if (status == expected_status)
			TREPORT("PASS", "");
		else
		{
			sprintf(info, "store_rel(%d,%d) returned status %d", key1, key2, status);
			TREPORT("FAIL", info);
		}
	}
	else if (!strcmp(command, "GET_REL"))
	{
		/* GET_REL key1 relname expected_status [hospital_id name address email] */
		int key1;
		char relname[100];
		sscanf(test_case, "%s %s %s %s", command, param1, relname, param2);
		key1 = atoi(param1);
		expected_status = !strcmp(param2, "0") ? SUCCESS : FAILURE;

		Hospital relHospital;
		status = get_rel(&relHospital, key1, relname);

		if (status != expected_status)
		{
			sprintf(info, "get_rel(%d) returned status %d, expected %d", key1, status, expected_status);
			TREPORT("FAIL", info);
		}
		else if (expected_status == SUCCESS)
		{
			int exp_id;
			char exp_name[100], exp_addr[200], exp_email[50];
			sscanf(test_case, "%*s %*s %*s %*s %d %s %s %s", &exp_id, exp_name, exp_addr, exp_email);
			if (relHospital.hospital_id == exp_id &&
				strcmp(relHospital.name, exp_name) == 0 &&
				strcmp(relHospital.address, exp_addr) == 0 &&
				strcmp(relHospital.email, exp_email) == 0)
			{
				TREPORT("PASS", "");
			}
			else
			{
				sprintf(info, "Data mismatch. Expected:{%d,%s,%s,%s} Got:{%d,%s,%s,%s}",
						exp_id, exp_name, exp_addr, exp_email,
						relHospital.hospital_id, relHospital.name, relHospital.address, relHospital.email);
				TREPORT("FAIL", info);
			}
		}
		else
		{
			TREPORT("PASS", "");
		}
	}
	else
	{
		printf("Unknown command: %s\n", command);
		fflush(stdout);
	}
}
