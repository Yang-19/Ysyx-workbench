/***************************************************************************************
 * Copyright (c) 2014-2024 Zihao Yu, Nanjing University
 *
 * NEMU is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan PSL v2.
 * You may obtain a copy of Mulan PSL v2 at:
 *          http://license.coscl.org.cn/MulanPSL2
 *
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
 * EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
 * MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 *
 * See the Mulan PSL v2 for more details.
 ***************************************************************************************/

#include <common.h>

void init_monitor(int, char *[]);
void am_init_monitor();
void engine_start();
int is_exit_status_bad();
word_t expr(char *e, bool *success);
static void test_expr(void) {
	FILE *fp = fopen("tools/gen-expr/input", "r");

	if (fp == NULL) {
		printf("Error: cannot open input file\n");
		return;
	}

	static char line[65536 + 128];
	static char expression[65536];

	unsigned int expected;

	int total = 0;
	int passed = 0;
	int failed = 0;

	while (fgets(line, sizeof(line), fp) != NULL) {

		if (sscanf(line, "%u %65535[^\n]",
					&expected, expression) != 2) {
			printf("Invalid input line\n");
			continue;
		}

		bool success = true;

		word_t actual = expr(expression, &success);

		total++;

		if (success && actual == expected) {
			passed++;
		}
		else {
			failed++;

			printf("\nTest %d failed\n", total);
			printf("Expression: %s\n", expression);
			printf("Expected:   %u\n", expected);
			printf("Actual:     %u\n", (unsigned int)actual);
			printf("Success:    %d\n", success);
		}
	}

	fclose(fp);

	printf("\n========== Expression Test ==========\n");
	printf("Total:     %d\n", total);
	printf("Passed:    %d\n", passed);
	printf("Failed:    %d\n", failed);

	if (total > 0) {
		printf("Pass rate: %.2f%%\n",
				100.0 * passed / total);
	}

	printf("=====================================\n");
}
int main(int argc, char *argv[]) {
	/* Initialize the monitor. */
#ifdef CONFIG_TARGET_AM
	am_init_monitor();
#else
	init_monitor(argc, argv);
#endif
	test_expr();
	/* Start engine. */
	engine_start();



	return is_exit_status_bad();
}
