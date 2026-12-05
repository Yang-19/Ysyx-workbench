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

#include "sdb.h"
#include <stdio.h>
#include <stdlib.h>

#define NR_WP 32

typedef struct watchpoint {
	int NO;
	struct watchpoint *next;
	char expression[256];
	word_t old_value;

} WP;

static WP wp_pool[NR_WP] = {};
static WP *head = NULL, *free_ = NULL;

void init_wp_pool() {
	int i;
	for (i = 0; i < NR_WP; i ++) {
		wp_pool[i].NO = i;
		wp_pool[i].next = (i == NR_WP - 1 ? NULL : &wp_pool[i + 1]);
	}

	head = NULL;
	free_ = wp_pool;
}

/* TODO: Implement the functionality of watchpoint */
WP* new_wp(){
	if (free_ == NULL){
		printf("NO avilable watch points");
		return NULL;
	}
	WP *wp=free_;
	free_ = free_ -> next;
	wp -> next = head;
	head = wp;
	return wp;
};

void free_wp(WP *wp) {
	if (wp == NULL) {
		return;
	}

	if (wp == head) {
		// Case 1: Remove the first active node.
		head = head->next;
	} else {
		// Case 2: Find the node before wp.
		WP *prev = head;

		while (prev != NULL && prev->next != wp) {
			prev = prev->next;
		}

		// Case 3: Watchpoint not found.
		if (prev == NULL) {
			printf("Watchpoint not found\n");
			return;
		}

		// Remove wp from the active list.
		prev->next = wp->next;
	}

	// Insert wp into the available list.
	wp->next = free_;
	free_ = wp;
}
// Create a watchpoint for an expression.
void create_watchpoint(char *args) {
	if (args == NULL || args[0] == '\0') {
		printf("Usage: w EXPR\n");
		return;
	}

	if (strlen(args) >= sizeof(wp_pool[0].expression)) {
		printf("Expression is too long\n");
		return;
	}

	bool success = true;
	word_t value = expr(args, &success);

	if (!success) {
		printf("Invalid expression\n");
		return;
	}

	WP *wp = new_wp();

	if (wp == NULL) {
		return;
	}

	strcpy(wp->expression, args);
	wp->old_value = value;

	printf("Watchpoint %d: %s\n",
			wp->NO, wp->expression);

	printf("Initial value: " FMT_WORD "\n",
			wp->old_value);
}


// Display all active watchpoints.
void display_watchpoints(void) {
	if (head == NULL) {
		printf("No active watchpoints\n");
		return;
	}

	printf("%-6s %-32s %s\n",
			"NO", "Expression", "Value");

	for (WP *ptr = head; ptr != NULL; ptr = ptr->next) {
		printf("%-6d %-32s " FMT_WORD "\n",
				ptr->NO,
				ptr->expression,
				ptr->old_value);
	}
}


// Delete a watchpoint by its number.
void delete_watchpoint(int no) {
	for (WP *ptr = head; ptr != NULL; ptr = ptr->next) {
		if (ptr->NO == no) {
			free_wp(ptr);

			printf("Watchpoint %d deleted\n", no);
			return;
		}
	}

	printf("Watchpoint %d not found\n", no);
}


// Check whether any watchpoint has changed.
bool check_watchpoints(void) {
	bool triggered = false;

	for (WP *ptr = head; ptr != NULL; ptr = ptr->next) {

		bool success = true;

		word_t new_value =
			expr(ptr->expression, &success);

		if (!success) {
			printf("Failed to evaluate watchpoint %d\n",
					ptr->NO);
			triggered = true;
			continue;
		}

		if (new_value != ptr->old_value) {
			printf("\nWatchpoint %d triggered: %s\n",
					ptr->NO, ptr->expression);

			printf("Old value: " FMT_WORD "\n",
					ptr->old_value);

			printf("New value: " FMT_WORD "\n",
					new_value);

			ptr->old_value = new_value;

			triggered = true;
		}
	}

	return triggered;
}
