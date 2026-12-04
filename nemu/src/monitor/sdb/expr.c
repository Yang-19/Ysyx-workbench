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

#include "debug.h"
#include <isa.h>

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <regex.h>
#include <stdbool.h>
#include <stdio.h>
#define MAX_TOKENS 4096
enum {
	TK_NOTYPE = 256, TK_EQ, TK_NUM, TK_NEG, 
	/* TODO: Add more token types */

};

static struct rule {
	const char *regex;
	int token_type;
} rules[] = {

	/* TODO: Add more rules.
	 * Pay attention to the precedence level of different rules.
	 */

	{" +", TK_NOTYPE},    // spaces
	{"\\+", '+'},         // plus
	{"==", TK_EQ},        // equal
	{"-" , '-'},			    //minus
	{"\\*" , '*'},			//multiplication
	{"/" , '/' },			  //Division
	{"\\(", '('},	      //left paranthesis
	{"\\)", ')'},			  //right paranthesis
	{"[0-9]+u?",  TK_NUM}, //NUmber from 0-9
};

#define NR_REGEX ARRLEN(rules)

static regex_t re[NR_REGEX] = {};

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex() {
	int i;
	char error_msg[128];
	int ret;

	for (i = 0; i < NR_REGEX; i ++) {
		ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
		if (ret != 0) {
			regerror(ret, &re[i], error_msg, 128);
			panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
		}
	}
}

typedef struct token {
	int type;
	char str[32];
} Token;

static Token tokens[MAX_TOKENS] __attribute__((used)) = {};
static int nr_token __attribute__((used))  = 0;

static bool make_token(char *e) {
	int position = 0;
	int i;
	regmatch_t pmatch;

	nr_token = 0;

	while (e[position] != '\0') {
		/* Try all rules one by one. */
		for (i = 0; i < NR_REGEX; i ++) {
			if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
				char *substr_start = e + position;
				int substr_len = pmatch.rm_eo;

			//	Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
					//	i, rules[i].regex, position, substr_len, substr_len, substr_start);

				position += substr_len;
				//to fill in the token type and str if its numbers
				if (rules[i].token_type != TK_NOTYPE) {
					//To check if the nr_token is outside of the index range of the token.
					assert(nr_token < sizeof(tokens) / sizeof(tokens[0])); 
					tokens[nr_token].type = rules[i].token_type;

					if (rules[i].token_type == TK_NUM) {
						// check if the matched string is less than the resvered str space in that position
						if (substr_len >= sizeof(tokens[nr_token].str)) {
							printf("Error: token is too long\n");
							return false;
						}
						strncpy(tokens[nr_token].str, substr_start, substr_len);
						tokens[nr_token].str[substr_len] = '\0';
					}

					nr_token++;
				} 
				break;
			}
		}

		if (i == NR_REGEX) {
			printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
			return false;
		}
	}

	return true;
}
static bool check_parentheses(Token *p, Token *q, bool *success) {
	bool outer_pair = (p->type == '(' && q->type == ')');

	int left_paren = 0;
	int right_paren = 0;

	for (Token *ptr = p; ptr <= q; ptr++) {
		if (ptr->type == '(') {
			left_paren++;
		}
		else if (ptr->type == ')') {
			right_paren++;
		}

		if (left_paren < right_paren) {
			printf("Invalid expression\n");
			*success = false;
			return false;
		}

		if (left_paren == right_paren && ptr < q) {
			outer_pair = false;
		}
	}

	if (left_paren != right_paren) {
		printf("Invalid expression\n");
		*success = false;
		return false;
	}

	return outer_pair;
}



//check depth, if depth=0, means its not inside both parenthesis. Then check the priority and distance to the end of char
static Token*find_main_operator(Token *p, Token*q){
	int left_paren = 0;
	int right_paren =0;
	int priority=0;
	int min_priority = 3;
	Token *main_op = NULL;
	for (Token *ptr = p; ptr<=q; ptr++){
		if (ptr -> type == '('){
			left_paren+=1;
		}
		else if (ptr -> type == ')'){
			right_paren+=1;
		}
		int depth = left_paren - right_paren;
		if (depth == 0 &&
				(ptr->type == '+' || ptr->type == '-' ||
				 ptr->type == '*' || ptr->type == '/' 
				 || ptr->type == TK_NEG)){
			if (ptr->type == '+' || ptr->type == '-') {
				priority = 1;
			}
			else if (ptr->type == '*' || ptr->type == '/') {
				priority = 2;
			}
			else {
				priority =3 ;
			}
			// check for additional cases
			if (main_op == NULL ||
					priority < min_priority ||
					(priority == min_priority && ptr->type != TK_NEG)) {
				min_priority = priority;
				main_op = ptr;
			}

		}
	}

	return main_op;
}


word_t eval (Token *p, Token *q){
	Token *main_op = NULL ;
	bool success = true;
	if ( p >  q ){
		printf("This is an invalid expression");
		assert(0);	
	} 
	else if (p == q ){
		if (p ->type  == TK_NUM){
			return strtoul(p->str, NULL, 10);
		}
		else 
			printf ("Invalid expression");
		return 0;
	}
	bool outer_pair = check_parentheses(p, q, &success);
	if (!success) {
		return 0;
	}
	if (outer_pair) {
		return eval(p + 1, q - 1);
	}
	else {
		main_op = find_main_operator(p, q);
		if (main_op == NULL || main_op == q) {
			printf("Invalid expression\n");
			return 0;
		}

		if (main_op->type == TK_NEG) {
			if (main_op != p) {
				printf("Invalid expression\n");
				return 0;
			}

			return -eval(main_op + 1, q);
		}

		if (main_op == p) {
			printf("Invalid expression\n");
			return 0;
		}
		word_t val1=eval(p,main_op-1);
		word_t val2=eval(main_op+1, q);

		switch (main_op -> type) {
			case '+': return val1+ val2;
			case '-': return val1-val2;
			case '*': return val1 * val2;
			case '/':
			if (val2==0){
			printf ("Error : division by zero\n");
			}				 
			return val1 / val2;
			default: assert (0);
		}
	}
}
//check for negative inputs
void Check_negative (void){

	for (int i = 0; i < nr_token; i++) {
		if (tokens[i].type == '-' && i == 0) {
			tokens[i].type = TK_NEG;
		}
		else if(tokens[i].type == '-' && 
				( tokens[i-1].type == '+' ||
					tokens[i-1].type == '*' ||
					tokens[i-1].type == '/' ||
					tokens[i-1].type == '(' ||
					tokens[i-1].type == '-' ||
					tokens[i-1].type == TK_NEG) 
				) {
			tokens[i].type = TK_NEG;
		}
	}
}

word_t expr(char *e, bool *success) {
	*success = true;
	if (!make_token(e)) {
		*success = false;
		return 0;
	}
	if (nr_token == 0) {
		*success = false;
		return 0;
	}
	Check_negative();
	Token *p = &tokens[0];
	Token *q = &tokens[nr_token - 1];

	word_t res = eval(p, q);
	return res;
}
