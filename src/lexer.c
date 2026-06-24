
#define LEXER_BUF_SIZE 8192

unsigned lexer_buf_idx, lexer_buf_size = 0;
int lexer_fd;
char lexer_buf[LEXER_BUF_SIZE];

enum token {
	TOK_UND = -1,
	TOK_END = 0,
	TOK_INCR = '+',
	TOK_DECR = '-',
	TOK_SEEKB = '<',
	TOK_SEEKF = '>',
	TOK_JZ = '[',
	TOK_JNZ = ']',
	TOK_READ = ',',
	TOK_WRITE = '.',
};

static inline enum token lexer_next(void) {
	while (1) {
		if (lexer_buf_size == 0) {
			const ssize_t size = read(lexer_fd, &lexer_buf, sizeof(lexer_buf));
			if (size == -1) {
				return TOK_END;
			}

			if (size == 0) {
				errno = 0;
				return TOK_END;
			}

			lexer_buf_size = (unsigned)size;
			lexer_buf_idx = 0;
		}

		int c = lexer_buf[lexer_buf_idx++];
		lexer_buf_size -= 1;
		if (c == (int)TOK_INCR
			|| c == (int)TOK_DECR
			|| c == (int)TOK_SEEKB
			|| c == (int)TOK_SEEKF
			|| c == (int)TOK_JZ
			|| c == (int)TOK_JNZ
			|| c == (int)TOK_READ
			|| c == (int)TOK_WRITE)
		{
			return (enum token)c;
		}
	}
}

