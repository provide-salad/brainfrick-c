
enum bf_insn_type {
	BF_END = 0,
	BF_ADD,
	BF_SEEK,
	BF_LOOP,
	BF_ENDLOOP,
	BF_READ,
	BF_WRITE,
	BF_JZ,
	BF_JNZ,
	BF_JT, /* unused for now */
};

#if USE_DEBUG
const char* const insn_type_strings[] = {
	"BF_END",
	"BF_ADD",
	"BF_SEEK",
	"BF_LOOPZ",
	"BF_LOOPNZ",
	"BF_READ",
	"BF_WRITE",
	"BF_JZ",
	"BF_JNZ",
};
#endif

struct bf_insn {
	enum bf_insn_type bf_insn;
	uint32_t bf_operand;
};

struct bf_insn_stream {
	struct bf_insn (*istrm_next) (void*);
	void *istrm_obj;
};

