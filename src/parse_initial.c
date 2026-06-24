
static struct bf_insn parser_initial_generator(void*);

enum token parser_initial_next_tok = TOK_END;
int parser_initial_errno_number = 0;
uint32_t parser_initial_branch_depth = 0;

const struct bf_insn_stream parser_initial = { &parser_initial_generator, NULL };

static inline struct bf_insn parser_initial_generator(void* const _) {
	enum token tok = parser_initial_next_tok != TOK_END ? parser_initial_next_tok : lexer_next();
	struct bf_insn end_insn = { BF_END };

	(void)_;
	parser_initial_next_tok = TOK_END;
	switch (tok) {
		case TOK_END: {
			end_insn.bf_operand = parser_initial_errno_number != 0 ? parser_initial_errno_number : errno;
			if ((parser_initial_errno_number == 0 || errno == 0) && parser_initial_branch_depth != 0) {
				fprintf(stderr, "Unmatched `[`\n");
				end_insn.bf_operand = EINVAL;
			}

			return end_insn;
		}
		case TOK_INCR:
		case TOK_DECR: {
			uint8_t data = 0;
			struct bf_insn insn = { BF_ADD };

			do {
				data += tok == TOK_INCR ? 1 : -1;
				tok = lexer_next();
			} while (tok == TOK_INCR || tok == TOK_DECR);

			insn.bf_operand = (uint64_t)data;
			parser_initial_next_tok = tok;
			if unlikely (tok == TOK_END) {
				parser_initial_errno_number = errno;
			}

			return insn;
		}
		case TOK_SEEKB:
		case TOK_SEEKF: {
			struct bf_insn insn = { BF_SEEK };

			do {
				insn.bf_operand += tok == TOK_SEEKF ? 1 : -1;
				tok = lexer_next();
			} while (tok == TOK_SEEKB || tok == TOK_SEEKF);

			parser_initial_next_tok = tok;
			if unlikely (tok == TOK_END) {
				parser_initial_errno_number = errno;
			}

			return insn;
		}
		case TOK_LOOP: {
			const struct bf_insn insn = { BF_LOOP };
			if (parser_initial_branch_depth >= UINT32_MAX / 2) {
				fprintf(stderr, "Loop nesting too deep for VM.\n");
				end_insn.bf_operand = ELOOP;
				return end_insn;
			}

			parser_initial_branch_depth += 1;
			return insn;
		}
		case TOK_ENDLOOP: {
			const struct bf_insn insn = { BF_ENDLOOP };
			if (parser_initial_branch_depth == 0) {
				fprintf(stderr, "Unmatched `]`\n");
				end_insn.bf_operand = EINVAL;
				return end_insn;
			}

			parser_initial_branch_depth -= 1;
			return insn;
		}
		case TOK_READ: {
			struct bf_insn insn = { BF_READ, -1 };
			
			do {
				insn.bf_operand += 1;
				tok = lexer_next();
			} while (tok == TOK_READ);

			parser_initial_next_tok = tok;
			if unlikely (tok == TOK_END) {
				parser_initial_errno_number = errno;
			}

			return insn;
		}
		case TOK_WRITE: {
			struct bf_insn insn = { BF_WRITE, -1 };
			
			do {
				insn.bf_operand += 1;
				tok = lexer_next();
			} while (tok == TOK_WRITE);

			parser_initial_next_tok = tok;
			if unlikely (tok == TOK_END) {
				parser_initial_errno_number = errno;
			}

			return insn;
		}
	}
}

