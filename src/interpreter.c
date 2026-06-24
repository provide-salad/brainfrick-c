
struct interpreter_data {
	struct bf_insn idat_insn_buf[(size_t)UINT32_MAX + 1];
	uint8_t idat_memory[(size_t)UINT32_MAX + 1];
	union {
		uint32_t idat_branches[((size_t)UINT32_MAX + 1) / 2];
		uint8_t idat_scratch[(size_t)UINT32_MAX + 1];
	};
};

static inline int interp_exec_insn(uint32_t* const dp, uint8_t* const memory, uint8_t* const scratch, const struct bf_insn insn) {
	switch (insn.bf_insn) {
		case BF_ADD: {
			memory[*dp] += insn.bf_operand;
			break;
		}

		case BF_SEEK: {
			if (((int32_t)insn.bf_operand < 0) != ((int32_t)*dp < 0) && insn.bf_operand < -*dp) {
				fprintf(stderr, "Memory overflow. Stop\n");
				return 2;
			}

			*dp += insn.bf_operand;
			break;
		}

		case BF_READ: {
			if ((insn.bf_operand != 0 && read(0, scratch, insn.bf_operand) == -1) || read(0, &memory[*dp], 1) == -1) {
				perror("Failed to read");
				return 3;
			}

			break;
		}

		case BF_WRITE: {
			const size_t size = (size_t)insn.bf_operand + 1;
			const void *buf;
			if (insn.bf_operand == 0) {
				buf = &memory[*dp];
			} else {
				memset(scratch, memory[*dp], size);
				buf = scratch;
			}

			if (write(1, buf, size) == -1) {
				perror("Failed to write");
				return 4;
			}

			break;
		}
	}

	return 0;
}

static inline int interp_skip(const struct bf_insn_stream strm) {
	uint32_t branch_depth = 0;
	while (1) {
		const struct bf_insn insn = strm.istrm_next(strm.istrm_obj);
		switch (insn.bf_insn) {
			case BF_END: {
				fprintf(stderr, "EOF inside loop. This is impossible. Stop\n");
				return 1;
			}

			case BF_LOOP:
			case BF_JZ:
			case BF_JNZ: {
				branch_depth += 1;
				break;
			}

			case BF_ENDLOOP:
			case BF_JT: {
				if (branch_depth == 0) {
					return 0;
				}

				branch_depth -= 1;
				break;
			}
		}
	}
}

static inline int interp_scan(const struct bf_insn_stream strm, struct interpreter_data* const data, uint32_t* const nr_insn_p) {
	uint32_t branch_depth = 0, ip = 0;
	while (1) {
		struct bf_insn insn = strm.istrm_next(strm.istrm_obj);
		switch (insn.bf_insn) {
			case BF_END: {
				fprintf(stderr, "EOF inside loop. This is impossible. Stop\n");
				return 1;
			}

			case BF_ENDLOOP: {
				uint32_t backref;
				data->idat_insn_buf[ip].bf_insn = BF_JNZ;
				if (branch_depth == 0) {
					data->idat_insn_buf[ip++].bf_operand = 0;
					*nr_insn_p = ip;
					return 0;
				}
	
				backref = data->idat_branches[--branch_depth];
				data->idat_insn_buf[ip++].bf_operand = backref + 1;
				data->idat_insn_buf[backref].bf_operand = ip;
				break;
			}

			case BF_JT: {
				if (branch_depth == 0) {
					*nr_insn_p = ip;
					return 0;
				}

				const uint32_t backref = data->idat_branches[--branch_depth];
				data->idat_insn_buf[backref].bf_operand = ip;
				break;
			}

			case BF_LOOP: {
				insn.bf_insn = BF_JZ;
			}

			case BF_JZ:
			case BF_JNZ: {
				data->idat_branches[branch_depth++] = ip;
			}

			default: {
				data->idat_insn_buf[ip++] = insn;
			}
		}
	}
}

static inline int interpreter(const struct bf_insn_stream strm) {
	struct interpreter_data* const data = mmap(NULL, sizeof(struct interpreter_data),
		PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
	uint32_t dp = 0, ip = 0, nr_insn = 0;

	if (data == MAP_FAILED) {
		perror("Failed to allocate memory");
		return 1;
	}

	while (1) {
		while (1) {
			const struct bf_insn next_insn = strm.istrm_next(strm.istrm_obj);
			switch (next_insn.bf_insn) {
				case BF_END: {
					(void)munmap(data, sizeof(*data));
					if (next_insn.bf_operand != 0) {
						fprintf(stderr, "Failed to parse code\n");
						return 1;
					}

					return 0;
				}
				case BF_JZ:
				case BF_JNZ: {
					if ((data->idat_memory[dp] == 0) == (next_insn.bf_insn == BF_JZ)) {
						const int result = interp_skip(strm);
						if (result != 0) {
							return result;
						}
					}

					break;
				}
				case BF_LOOP: {
					int result;
					if (data->idat_memory[dp] == 0) {
						result = interp_skip(strm);
					} else {
						result = interp_scan(strm, data, &nr_insn);
						ip = 0;
					}

					if (result != 0) {
						return result;
					}

					goto exit_inner_loop;
				}
				default: {
					const int exec_status = interp_exec_insn(&dp, data->idat_memory, data->idat_scratch, next_insn);
					if (exec_status != 0) {
						return exec_status;
					}
				}
			}
		}

	exit_inner_loop:
		while (ip < nr_insn) {
			const struct bf_insn buf_insn = data->idat_insn_buf[ip++];
			int exec_status;

			if ((buf_insn.bf_insn == BF_JZ || buf_insn.bf_insn == BF_JNZ)
				&& (data->idat_memory[dp] == 0) == (buf_insn.bf_insn == BF_JZ))
			{
				ip = buf_insn.bf_operand;
				continue;
			}

			exec_status = interp_exec_insn(&dp, data->idat_memory, data->idat_scratch, buf_insn);
			if (exec_status != 0) {
				return exec_status;
			}
		}
	}
}

