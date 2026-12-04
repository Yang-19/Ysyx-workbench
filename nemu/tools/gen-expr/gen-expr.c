#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <time.h>
#include <assert.h>
#include <string.h>
#include <stdbool.h>

#define MAX_DEPTH 4

static char buf[65536] = {};
static char code_buf[65536 + 128] = {};
static bool overflow = false;

static char *code_format =
"#include <stdio.h>\n"
"int main() { "
"  unsigned result = %s; "
"  printf(\"%%u\", result); "
"  return 0; "
"}";

uint32_t choose(uint32_t n) {
	return rand() % n;
}

static void gen_num(void) {
	if (overflow) return ;

	size_t len = strlen(buf);
	size_t remaining = sizeof(buf) - len;

	int written = snprintf(buf + len, remaining,
			"%uu", choose(100));

	if (written < 0 || (size_t)written >= remaining) {
		overflow = true;
	}
}

static void gen(char n) {
	if (overflow) return;

	size_t len = strlen(buf);
	size_t remaining = sizeof(buf) - len;

	int written = snprintf(buf + len, remaining, "%c", n);

	if (written < 0 || (size_t)written >= remaining) {
		overflow = true;
	}
}

static void gen_rand_op(void) {
	switch (choose(4)) {
		case 0: gen('+'); break;
		case 1: gen('-'); break;
		case 2: gen('*'); break;
		case 3: gen('/'); break;
	}
}

static void gen_rand_space(void) {
	int n = choose(4);

	for (int i = 0; i < n; i++) {
		gen(' ');
	}
}

static void gen_rand_expr(int depth) {
	if (overflow) return;

	if (depth >= MAX_DEPTH) {
		gen_num();
		return;
	}

	switch (choose(4)) {
		case 0:
			gen_num();
		FILE *fp = fopen("/tmp/.code.c", "w");
			break;

		case 1:
			gen('(');
			gen_rand_space();
			gen_rand_expr(depth + 1);
			gen_rand_space();
			gen(')');
			break;

		case 2:
			gen_rand_expr(depth + 1);
			gen_rand_space();
			gen_rand_op();
			gen(' ');
			gen_rand_space();
			gen_rand_expr(depth + 1);
			break;

		case 3:
			gen('-');
			gen(' ');
			gen_rand_expr(depth + 1);
			break;
	}
}

int main(int argc, char *argv[]) {
	int seed = time(0);
	srand(seed);

	int loop = 1;

	if (argc > 1) {
		sscanf(argv[1], "%d", &loop);
	}

	for (int i = 0; i < loop; i++) {

		// Reset the buffer and overflow flag
		buf[0] = '\0';
		overflow = false;
		FILE *fp = fopen("/tmp/.code.c", "w");

		gen_rand_expr(0);

		// Discard incomplete expressions
		if (overflow) continue;

		int written = snprintf(code_buf, sizeof(code_buf),
				code_format, buf);

		if (written < 0 ||
				(size_t)written >= sizeof(code_buf)) {
			continue;
		}

		FILE *fp_1 = fopen("/tmp/.code.c", "w");
		assert(fp_1 != NULL);

		fputs(code_buf, fp_1);
		fclose(fp_1);

		int ret = system("gcc /tmp/.code.c -o /tmp/.expr");

		if (ret != 0) continue;

		fp = popen("/tmp/.expr", "r");
		assert(fp != NULL);

		unsigned int result;

		ret = fscanf(fp, "%u", &result);
		int status = pclose(fp);

		// Discard failed calculations
		if (ret != 1 || status != 0) continue;

		printf("%u %s\n", result, buf);
	}

	return 0;
}
