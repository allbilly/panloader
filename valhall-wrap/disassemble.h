#ifndef __DISASM_H
#define __DISASM_H

#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#define BIT(b) (1ull << (b))
#define MASK(count) ((1ull << (count)) - 1)
#define SEXT(b, count) ((b ^ BIT(count - 1)) - BIT(count - 1))
static inline float fui(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }

#define VA_SRC_UNIFORM_TYPE 0x2
#define VA_SRC_IMM_TYPE 0x3

/* Byte 7 specifies metadata for the instruction. It plays a similar role to
 * the clause header on Bifrost. TODO: possibly here based on bifrost clause
 * header are flush-to-zero (DX11 mode) and wait on barrier slot #7 */
struct va_metadata {
	bool opcode_high : 1;
	bool loads_thread_storage : 1;
	bool unk2 : 1;

	/* Wait on general dependency slots after this instruction completes */
	bool wait_0 : 1;
	bool wait_1 : 1;
	bool wait_2 : 1;

	/* Wait on slot #6 (presumed, via Bifrost) for ATEST */
	bool wait_6 : 1;

	bool unk3 : 1;
} __attribute__((packed));

static inline void
va_print_metadata(FILE *fp, uint8_t meta)
{
	struct va_metadata m;
	memcpy(&m, &meta, 1);

	if (m.loads_thread_storage)
		fprintf(fp, ".ts");

	if (m.unk2)
		fprintf(fp, ".unk2");

	if (m.wait_0 && m.wait_1 && m.wait_2 && m.wait_6) {
		fprintf(fp, ".return");
	} else if (!m.wait_0 && m.wait_1 && !m.wait_2 && m.wait_6) {
		fprintf(fp, ".reconverge");
	} else if (m.wait_0 | m.wait_1 | m.wait_2 | m.wait_6) {
		fprintf(fp, ".wait%s%s%s%s",
				m.wait_0 ? "0" : "",
				m.wait_1 ? "1" : "",
				m.wait_2 ? "2" : "",
				m.wait_6 ? "6" : "");
	}

	if (m.unk3)
		fprintf(fp, ".unk3");
}

static inline void
va_print_dest(FILE *fp, uint8_t dest, bool can_mask)
{
	unsigned mask = (dest >> 6);
	unsigned value = (dest & 0x3F);
	fprintf(fp, "r%u", value);

	/* Should write at least one component */
	assert(mask != 0);
	assert(mask == 0x3 || can_mask);

	if (mask != 0x3)
		fprintf(fp, ".h%u", (mask == 1) ? 0 : 1);
}

void va_disasm_instr(FILE *fp, uint64_t instr);

static inline void
disassemble_valhall(FILE *fp, const uint64_t *code, unsigned size)
{
	assert((size & 7) == 0);

	/* Segment into 8-byte instructions */
	for (unsigned i = 0; i < (size / 8); ++i) {
		uint64_t instr = code[i];

		/* TODO: is there a stop-bit? or does all-0's mean stop? */
		if (instr == 0)
			return;

		/* Print byte pattern */
		for (unsigned j = 0; j < 8; ++j)
			fprintf(fp, "%02x ", (uint8_t) (instr >> (j * 8)));

		fprintf(fp, "   ");

		va_disasm_instr(fp, instr);
		fprintf(fp, "\n");
	}
}

#endif
