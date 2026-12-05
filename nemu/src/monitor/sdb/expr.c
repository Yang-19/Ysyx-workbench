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
#include <memory/vaddr.h>
#include <regex.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_TOKENS 4096

enum {
    TK_NOTYPE = 256,
    TK_EQ,
    TK_NUM,
    TK_NEG,
    TK_NEQ,
    TK_AND,
    TK_HEX,
    TK_REG,
    TK_DEREFERENCE,
};

static struct rule {
    const char *regex;
    int token_type;
} rules[] = {

    {"[[:space:]]+", TK_NOTYPE},
    {"\\+", '+'},
    {"==", TK_EQ},
    {"-", '-'},
    {"\\*", '*'},
    {"/", '/'},
    {"\\(", '('},
    {"\\)", ')'},

    {"0x[0-9a-fA-F]+", TK_HEX},
    {"[0-9]+u?", TK_NUM},

    {"!=", TK_NEQ},
    {"&&", TK_AND},
    {"\\$[a-zA-Z0-9]+", TK_REG},
};

#define NR_REGEX ARRLEN(rules)

static regex_t re[NR_REGEX] = {};

/* Compile regular expressions before usage. */
void init_regex() {
    int i;
    char error_msg[128];
    int ret;

    for (i = 0; i < NR_REGEX; i++) {

        ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);

        if (ret != 0) {
            regerror(ret, &re[i], error_msg, 128);

            panic("regex compilation failed: %s\n%s",
                  error_msg, rules[i].regex);
        }
    }
}

typedef struct token {
    int type;
    char str[32];
} Token;

static Token tokens[MAX_TOKENS] = {};
static int nr_token = 0;


/* Convert the input expression into tokens. */
static bool make_token(char *e) {

    int position = 0;
    int i;
    regmatch_t pmatch;

    nr_token = 0;

    while (e[position] != '\0') {

        /* Try all rules one by one. */
        for (i = 0; i < NR_REGEX; i++) {

            if (regexec(&re[i], e + position,
                        1, &pmatch, 0) == 0 &&
                pmatch.rm_so == 0) {

                char *substr_start = e + position;
                int substr_len = pmatch.rm_eo;

                position += substr_len;

                /* Ignore whitespace tokens. */
                if (rules[i].token_type != TK_NOTYPE) {

                    /* Check token array capacity. */
                    if (nr_token >= MAX_TOKENS) {
                        printf("Error: too many tokens\n");
                        return false;
                    }

                    tokens[nr_token].type =
                        rules[i].token_type;

                    /* Store operand strings. */
                    if (rules[i].token_type == TK_NUM ||
                        rules[i].token_type == TK_HEX ||
                        rules[i].token_type == TK_REG) {

                        if (substr_len >=
                            sizeof(tokens[nr_token].str)) {

                            printf("Error: token is too long\n");
                            return false;
                        }

                        strncpy(tokens[nr_token].str,
                                substr_start,
                                substr_len);

                        tokens[nr_token].str[substr_len] = '\0';
                    }

                    nr_token++;
                }

                break;
            }
        }

        /* No matching regular expression. */
        if (i == NR_REGEX) {
            printf("no match at position %d\n%s\n%*.s^\n",
                   position, e, position, "");

            return false;
        }
    }

    return true;
}


/* Check whether parentheses are balanced and whether
 * the entire expression is enclosed by one outer pair.
 */
static bool check_parentheses(Token *p, Token *q,
                              bool *success) {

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


/* Find the lowest-precedence operator outside parentheses.
 *
 * Binary operators: select the rightmost operator
 * when priorities are equal.
 *
 * Unary operators: select the leftmost operator
 * when priorities are equal.
 */
static Token *find_main_operator(Token *p, Token *q) {

    int left_paren = 0;
    int right_paren = 0;

    int priority = 0;
    int min_priority = 6;

    Token *main_op = NULL;

    for (Token *ptr = p; ptr <= q; ptr++) {

        if (ptr->type == '(') {
            left_paren++;
        }
        else if (ptr->type == ')') {
            right_paren++;
        }

        int depth = left_paren - right_paren;

        /* Ignore operators inside parentheses. */
        if (depth != 0) {
            continue;
        }

        /* Determine operator priority. */
        switch (ptr->type) {

            case TK_AND:
                priority = 1;
                break;

            case TK_EQ:
            case TK_NEQ:
                priority = 2;
                break;

            case '+':
            case '-':
                priority = 3;
                break;

            case '*':
            case '/':
                priority = 4;
                break;

            case TK_NEG:
            case TK_DEREFERENCE:
                priority = 5;
                break;

            default:
                continue;
        }

        /* Select the main operator. */
        if (main_op == NULL ||
            priority < min_priority ||
            (priority == min_priority &&
             ptr->type != TK_NEG &&
             ptr->type != TK_DEREFERENCE)) {

            min_priority = priority;
            main_op = ptr;
        }
    }

    return main_op;
}


/* Recursively evaluate the expression. */
static word_t eval(Token *p, Token *q, bool *success) {

    Token *main_op = NULL;

    /* Case 1: Invalid expression. */
    if (p > q) {
        printf("Invalid expression\n");
        *success = false;
        return 0;
    }

    /* Case 2: Single operand. */
    else if (p == q) {

        switch (p->type) {

            case TK_NUM:
                return strtoul(p->str, NULL, 10);

            case TK_HEX:
                return strtoul(p->str, NULL, 16);

            case TK_REG:
                return isa_reg_str2val(p->str + 1,
                                       success);

            default:
                printf("Invalid expression\n");
                *success = false;
                return 0;
        }
    }

    /* Case 3: Check parentheses. */
    bool outer_pair = check_parentheses(p, q, success);

    if (!*success) {
        return 0;
    }

    if (outer_pair) {
        return eval(p + 1, q - 1, success);
    }

    /* Case 4: Find main operator. */
    main_op = find_main_operator(p, q);

    if (main_op == NULL || main_op == q) {
        printf("Invalid expression\n");
        *success = false;
        return 0;
    }

    /* Case 5: Unary operators. */
    if (main_op->type == TK_NEG ||
        main_op->type == TK_DEREFERENCE) {

        /* A prefix unary main operator must be
         * the first token of the subexpression.
         */
        if (main_op != p) {
            printf("Invalid expression\n");
            *success = false;
            return 0;
        }

        word_t val = eval(main_op + 1, q, success);

        if (!*success) {
            return 0;
        }

        switch (main_op->type) {

            case TK_NEG:
                return -val;

            case TK_DEREFERENCE:
                return vaddr_read(val, 4);

            default:
                *success = false;
                return 0;
        }
    }

    /* Case 6: Binary operators. */
    if (main_op == p) {
        printf("Invalid expression\n");
        *success = false;
        return 0;
    }

    /* Evaluate the left operand. */
    word_t val1 = eval(p, main_op - 1, success);

    if (!*success) {
        return 0;
    }

    /* Short-circuit evaluation for logical AND. */
    if (main_op->type == TK_AND && val1 == 0) {
        return 0;
    }

    /* Evaluate the right operand. */
    word_t val2 = eval(main_op + 1, q, success);

    if (!*success) {
        return 0;
    }

    /* Perform the binary operation. */
    switch (main_op->type) {

        case '+':
            return val1 + val2;

        case '-':
            return val1 - val2;

        case '*':
            return val1 * val2;

        case '/':
            if (val2 == 0) {
                printf("Error: division by zero\n");
                *success = false;
                return 0;
            }

            return val1 / val2;

        case TK_EQ:
            return val1 == val2;

        case TK_NEQ:
            return val1 != val2;

        case TK_AND:
            return val1 && val2;

        default:
            printf("Unknown operator\n");
            *success = false;
            return 0;
    }
}


/* Distinguish unary negation and dereference
 * from binary subtraction and multiplication.
 */
static void Check_unary(void) {

    for (int i = 0; i < nr_token; i++) {

        if (tokens[i].type != '-' &&
            tokens[i].type != '*') {

            continue;
        }

        /* An operator is unary if it is the first token
         * or the preceding token cannot end an operand.
         */
        if (i == 0 ||
            (tokens[i - 1].type != TK_NUM &&
             tokens[i - 1].type != TK_HEX &&
             tokens[i - 1].type != TK_REG &&
             tokens[i - 1].type != ')')) {

            if (tokens[i].type == '-') {
                tokens[i].type = TK_NEG;
            }
            else {
                tokens[i].type = TK_DEREFERENCE;
            }
        }
    }
}


/* Public expression evaluation API. */
word_t expr(char *e, bool *success) {

    *success = true;

    /* Tokenization. */
    if (!make_token(e)) {
        *success = false;
        return 0;
    }

    /* Reject empty expressions. */
    if (nr_token == 0) {
        *success = false;
        return 0;
    }

    /* Classify unary operators. */
    Check_unary();

    Token *p = &tokens[0];
    Token *q = &tokens[nr_token - 1];

    /* Recursively evaluate the expression. */
    return eval(p, q, success);
}
