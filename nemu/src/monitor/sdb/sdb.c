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

#include <isa.h>
#include <cpu/cpu.h>
#include <readline/readline.h>
#include <readline/history.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "sdb.h"
#include "common.h"
#include "utils.h"
#include <memory/paddr.h>
#include <memory/vaddr.h>
static int is_batch_mode = false;
word_t vaddr_read(paddr_t addr, int len); 



void init_regex();
void init_wp_pool();

/* We use the `readline' library to provide more flexibility to read from stdin. */
static char* rl_gets() {
	static char *line_read = NULL;

	if (line_read) {
		free(line_read);
		line_read = NULL;
	}

	line_read = readline("(nemu) ");

	if (line_read && *line_read) {
		add_history(line_read);
	}
	return line_read;
}

static int cmd_c(char *args) {
	cpu_exec(-1);
	return 0;
}


static int cmd_q(char *args) {
	nemu_state.state=NEMU_QUIT;
	return -1;
}

static int cmd_si(char *args){
	int steps =1;
	if (args != NULL) {
		steps = atoi(args);

	}

	if (steps<=0){
		printf("Wrong number of steps");
	}

	cpu_exec(steps);
	return 0;
}


static int cmd_info(char *args) {
	if (args == NULL) {
		printf("Please enter options:\n");
		printf("r: Register information\n");
		printf("w: Watchpoint information\n");
		return 0;
	}

	if (strcmp(args, "r") == 0) {
		isa_reg_display();
	}
	else if (strcmp(args, "w") == 0) {
		display_watchpoints();
	}
	else {
		printf("Unknown option: %s\n", args);
	}

	return 0;
}

static int cmd_scan(char * args){
	if (args == NULL){
		printf("Please enter a valid expression");
		return 0;
	}
	char *n = strtok(args, " ");
	char *addr = strtok(NULL, "");
	if (n == NULL || addr == NULL) {
		printf("Usage: x N EXPR\n");
		return 0;
	}
	// NULL means stop at first string, 16 means hex
	int count = strtoull(n, NULL , 10);
	bool success = true;
	vaddr_t address = expr(addr, &success);	
	for (int i=0; i < count; i++){
		word_t res = vaddr_read(address, 4);
		printf(FMT_WORD ":\t" FMT_WORD "\n", address, res);
		address += 4;
	}


	return 0;
}

static int cmd_w(char *args) {
	create_watchpoint(args);
	return 0;
}

static int cmd_help(char *args);

static struct {
	const char *name;
	const char *description;
	int (*handler) (char *);
} cmd_table [] = {
	{ "help", "Display information about all supported commands", cmd_help },
	{ "c", "Continue the execution of the program", cmd_c },
	{ "q", "Exit NEMU", cmd_q },
	{"si","execute instructions in single step",cmd_si},
	{"info","Print register(r)/watchpoint(w) information",cmd_info},
	{"x","Scan memory based on expression",cmd_scan},
	{"w","Create watch points",cmd_w},

	/* TODO: Add more commands */

};

#define NR_CMD ARRLEN(cmd_table)

static int cmd_help(char *args) {
    /* extract the first argument */
    char *arg = strtok(NULL, " ");
    int i;

    if (arg == NULL) {
        /* no argument given */
        for (i = 0; i < NR_CMD; i++) {
            printf("%s - %s\n",
                   cmd_table[i].name,
                   cmd_table[i].description);
        }
    }
    else {
        for (i = 0; i < NR_CMD; i++) {
            if (strcmp(arg, cmd_table[i].name) == 0) {
                printf("%s - %s\n",
                       cmd_table[i].name,
                       cmd_table[i].description);
                return 0;
            }
        }
        printf("Unknown command '%s'\n", arg);
    }

    return 0;
}
void sdb_set_batch_mode() {
	is_batch_mode = true;
}

void sdb_mainloop() {
	if (is_batch_mode) {
		cmd_c(NULL);
		return;
	}

	for (char *str; (str = rl_gets()) != NULL; ) {
		char *str_end = str + strlen(str);

		/* extract the first token as the command */
		char *cmd = strtok(str, " ");
		if (cmd == NULL) { continue; }

		/* treat the remaining string as the arguments,
		 * which may need further parsing
		 */
		char *args = cmd + strlen(cmd) + 1;
		if (args >= str_end) {
			args = NULL;
		}

#ifdef CONFIG_DEVICE
		extern void sdl_clear_event_queue();
		sdl_clear_event_queue();
#endif

		int i;
		for (i = 0; i < NR_CMD; i ++) {
			if (strcmp(cmd, cmd_table[i].name) == 0) {
				if (cmd_table[i].handler(args) < 0) { return; }
				break;
			}
		}

		if (i == NR_CMD) { printf("Unknown command '%s'\n", cmd); }
	}
}

void init_sdb() {
	/* Compile the regular expressions. */
	init_regex();

	/* Initialize the watchpoint pool. */
	init_wp_pool();
}
