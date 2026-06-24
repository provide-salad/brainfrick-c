
int main(const int argc, const char* const argv[const]) {
	if (argc != 2) {
		fprintf(stderr, "Usage: %s <file>\n", argv[0]);
		return 2;
	}

	const int fd = strcmp("-", argv[1]) == 0 ? 0 : open(argv[1], O_RDONLY);
	if (fd < 0) {
		perror("Could not open file");
		return 1;
	}

	lexer_fd = fd;
	return interpreter(parser_initial);
}

