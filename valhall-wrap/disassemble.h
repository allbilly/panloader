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
static inline float fui(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }

#define VA_SRC_UNIFORM_TYPE 0x2
#define VA_SRC_IMM_TYPE 0x3

enum va_round_mode {
	VA_ROUND_RTE = 0,
	VA_ROUND_RTP = 1,
	VA_ROUND_RTN = 2,
	VA_ROUND_RTZ = 3,
};

static const char *valhall_round_modes[4] = { ".rte", ".rtp", ".rtn", ".rtz" };

/* Same as Bifrost */
enum va_result_type {
	VA_RESULT_TYPE_I1 = 0,
	VA_RESULT_TYPE_F1 = 1,
	VA_RESULT_TYPE_M1 = 2,
};

static const char *valhall_result_types[4] = { ".i1", ".f1", ".m1", ".unk3" };

/* Same as Bifrost */
enum va_widen {
	VA_WIDEN_NONE = 0,
	VA_WIDEN_H0 = 1,
	VA_WIDEN_H1 = 2,
};

static const char *va_swizzles[4] = { ".h00", ".h10", ".h01", ".h11" };

/* Byte 4 of Valhall ALU instructions */
struct va_float_mods {
	/* Set both together for clamp_0_1 */
	bool clamp_0_inf : 1;
	bool clamp_m1_1 : 1;

	/* Indexed by source */
	bool neg2 : 1;
	bool abs2 : 1;
	bool neg1 : 1;
	bool abs1 : 1;
	bool neg0 : 1;
	bool abs0 : 1;
} __attribute__((packed));

/* 8-bit instructions have other stuff in byte 5 */
// on one arg only
// 0x00 -- s0123
// 0x10 -- s3210
// 0x80 -- s2301
// 0x90 -- s1032
// 0xA0 -- s0011, s2233

enum va_op_size {
	VA_OP_SIZE_32 = 0,
	VA_OP_SIZE_16 = 1,
	VA_OP_SIZE_8 = 2,
	VA_OP_SIZE_64 = 3,
};

/* Byte 4 of CSEL. Same as Bifrost. */
enum va_cond {
	VA_COND_EQ = 0x0,
	VA_COND_GT = 0x1,
	VA_COND_GE = 0x2,
	VA_COND_NE = 0x3,
	VA_COND_LT = 0x4,
	VA_COND_LE = 0x5,
	VA_COND_GTLT = 0x6,
	/* VA_COND_TOTAL = 0x7, */
};

static const char *va_conditions[8] = { ".eq", ".gt", ".ge", ".ne", ".lt", ".le", ".gtlt", ".total" };

/* Same interpretation as Bifrost, different ordering */
enum va_dim {
	VA_DIM_1D = 0,
	VA_DIM_2D = 1,
	VA_DIM_3D = 2,
	VA_DIM_CUBE = 3,
};

enum va_lod_mode {
	VA_LOD_ZERO = 0x0,
	VA_LOD_COMPUTED = 0x1,
	VA_LOD_EXPLICIT = 0x4,
	VA_LOD_COMPUTED_BIAS = 0x5,
	VA_LOD_GRDESC = 0x6,
};

static const char *valhall_lod_modes[8] = {
	".zero", "", ".unk2", ".unk3", ".explicit", ".computed_bias", ".grdesc", ".unk7"
};


static const char *valhall_tex_dimensions[4] = { ".1d", ".2d", ".3d", ".cube" };

/* TODO: What else? */
enum va_register_format {
	VA_REGISTER_FORMAT_F32 = 2,
	VA_REGISTER_FORMAT_F16 = 3,
	VA_REGISTER_FORMAT_U32 = 4,
	/* U16 should be here, but the conversions aren't supported anymore it looks like */
	/* TODO: Bifrost has 64-bit here, probably dropped from Valhall since
	 * 64-bit was already gone in v7. Maybe there's .auto here? */
};

static const char *valhall_register_formats[8] = { ".unk0", ".unk1", ".f32", ".f16", ".u32", ".unk5", ".unk6", ".unk7" };

static inline void
va_print_regfmt(uint64_t instr, FILE *fp)
{
	enum va_register_format regfmt = (instr >> 24) & 0x7;
	fputs(valhall_register_formats[regfmt], fp);
}

static inline void
va_print_result_type(uint64_t instr, FILE *fp)
{
	enum va_result_type rt = (instr >> 30) & 0x3;
	fputs(valhall_result_types[rt], fp);
}

static inline void
va_print_cmp(uint64_t instr, FILE *fp)
{
	enum va_cond cond = (instr >> 32) & 0x7;
	fputs(va_conditions[cond], fp);
}

static inline void
va_print_vecsize(uint64_t instr, FILE *fp)
{
	unsigned vecsize = (instr >> 28) & 0x3;
	if (vecsize)
		fprintf(fp, ".v%u", vecsize + 1);
}

static inline void
va_print_lod_mode(uint64_t instr, FILE *fp)
{
	unsigned mode = (instr >> 13) & 7;
	fputs(valhall_lod_modes[mode], fp);
}

static inline void
va_print_sreg_count(uint64_t instr, FILE *fp)
{
	unsigned count = (instr >> 33) & 7;
    fprintf(fp, ".sr%u", count);
}

static inline void
va_print_slot(uint64_t instr, FILE *fp)
{
	unsigned slot = (instr >> 30) & 0x3;
	fprintf(fp, ".slot%u", slot);
}

static const char *va_clamps[] = {
	"",
	".clamp_0_inf",
	".clamp_m1_1",
	".clamp_0_1"
};

static inline void
va_print_roundmode(uint64_t instr, FILE *fp)
{
	enum va_round_mode mode = (instr >> 30) & 0x3;
	fputs(valhall_round_modes[mode], fp);
}

static inline void
va_print_clamp(uint64_t instr, FILE *fp)
{
	unsigned clamp = (instr >> 32) & 3;
	fputs(va_clamps[clamp], fp);
}

/* Byte 7 specifies metadata for the instruction. It plays a similar role to
 * the clause header on Bifrost. TODO: possibly here based on bifrost clause
 * header are flush-to-zero (DX11 mode) and wait on barrier slot #7 */
struct va_metadata {
	bool opcode_high : 1;
	bool unk1 : 1;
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

	if (m.unk1)
		fprintf(fp, ".unk1");
	if (m.unk2)
		fprintf(fp, ".unk2");

	if (m.wait_0 | m.wait_1 | m.wait_2 | m.wait_6) {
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

static inline void
va_print_swizzle(FILE *fp, enum va_op_size size, unsigned swz)
{
	if (size == VA_OP_SIZE_32)  {
		if (swz != VA_WIDEN_NONE)
			fprintf(fp, ".h%u", swz - VA_WIDEN_H0);
	} else if (size == VA_OP_SIZE_16) {
		fputs(va_swizzles[swz], fp);
	} else {
		fprintf(fp, ".bunk%X", swz);
	}
}

static inline void
va_print_widen(FILE *fp, enum va_op_size size, unsigned widen)
{
	const char *widen8[] = {
		"", /* .b0123 */, ".b3210", ".b0101", ".b2323",
		".b0000", ".b1111", ".b2222", ".b3333",
		".b2301", ".b1032", ".b0011", ".b2233",
		// read back zero, do not use
		".reserved", ".reserved", ".reserved", ".reserved",
	};


	const char *widen32[] = {
		"", ".unk1", ".h0", ".h1",
		".b0", ".b1", ".b2", ".b3"
	};

	if (size != VA_OP_SIZE_8)
		widen &= 0x7;

	if (size == VA_OP_SIZE_8) {
		fprintf(fp, "(%u)\n", widen);
		assert(widen < 16);
		fputs(widen8[widen], fp);
		fprintf(fp, "(%u)\n", widen);
	} else {
		assert(widen < 8);
		fputs(widen32[widen], fp);
	}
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
