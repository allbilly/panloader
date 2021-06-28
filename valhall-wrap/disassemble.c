/*
 * Copyright (C) 2021 Collabora, Ltd.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice (including the next
 * paragraph) shall be included in all copies or substantial portions of the
 * Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL
 * THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include <inttypes.h>
#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "disassemble.h"

/* Bytes 0, 1, 2 of Valhall ALU instructions describe sources */
struct va_src_reg {
	/* 64 registers of 32-bits each */
	unsigned reg : 6;
	bool discard : 1; // Last read, discard from register cache. Reads after are undefined.
	unsigned type : 1; // 0
} __attribute__((packed));

/* Fast Access Uniforms */
struct va_src_uniform {
	/* 64 registers of 32-bits each */
	unsigned index : 6;

#define VA_SRC_UNIFORM_TYPE 0x2
	unsigned type : 2;
} __attribute__((packed));

/* Immediate values (TODO: the rest? Definitely missing something here) */
enum va_fixed_imm {
	VA_IMM_0_0  = 0x00,
	VA_IMM_1_0  = 0x10,
	VA_IMM_PI   = 0x14,
	VA_IMM_0_25 = 0x19,
	VA_IMM_0_5  = 0x1A,
	VA_IMM_1_0H = 0x1B, /* 1.0 in the high */
	VA_IMM_2_0  = 0x1C,
	VA_IMM_4_0  = 0x1D,
	VA_IMM_8_0  = 0x1E,
	VA_IMM_PI_H = 0x1F, /* pi in the high */
};

static void
print_va_fixed_imm(FILE *fp, enum va_fixed_imm imm)
{
	switch (imm) {
	case VA_IMM_0_0: fprintf(fp, "0.0"); break;
	case VA_IMM_1_0: fprintf(fp, "1.0f"); break;
	case VA_IMM_1_0H: fprintf(fp, "1.0h"); break;
	case VA_IMM_PI : fprintf(fp, "pi_f"); break;
	case VA_IMM_PI_H: fprintf(fp, "pi_h"); break;
	case VA_IMM_0_25: fprintf(fp, "0.25"); break;
	case VA_IMM_0_5: fprintf(fp, "0.5"); break;
	case VA_IMM_2_0: fprintf(fp, "2.0"); break;
	case VA_IMM_4_0: fprintf(fp, "4.0"); break;
	case VA_IMM_8_0: fprintf(fp, "8.0"); break;
	default: fprintf(fp, "unk%X", imm); break;
	}
}

struct va_src_imm {
	/* Value. TODO: Is this a pattern or just indexing into a table? */
	unsigned value : 6;

#define VA_SRC_IMM_TYPE 0x3
	unsigned type : 2;
} __attribute__((packed));

enum va_round_mode {
	VA_ROUND_RTE = 0,
	VA_ROUND_RTP = 1,
	VA_ROUND_RTN = 2,
	VA_ROUND_RTZ = 3,
};

static const char *valhall_round_modes[4] = { "rte", "rtp", "rtn", "rtz" };

/* Same as Bifrost */
enum va_result_type {
	VA_RESULT_TYPE_I1 = 0,
	VA_RESULT_TYPE_F1 = 1,
	VA_RESULT_TYPE_M1 = 2,
};

static const char *valhall_result_types[4] = { "i1", "f1", "m1", "unk3" };

/* Same as Bifrost */
enum va_widen {
	VA_WIDEN_NONE = 0,
	VA_WIDEN_H0 = 1,
	VA_WIDEN_H1 = 2,
};

/* Byte 3 of 16-bit ALU. For CMP, round becomes result_type. For 32-bit ALU,
* interpret swizzles as va_widen */
struct va_swizzle_16 {
	unsigned swz2 : 2;
	unsigned swz1 : 2;
	unsigned swz0 : 2;
	enum va_round_mode round : 2;
} __attribute__((packed));

const char *va_swizzles[4] = { "h00", "h10", "h01", "h11" };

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

const char *va_conditions[8] = { "eq", "gt", "ge", "ne", "lt", "le", "gtlt", "total" };

/* Byte 5 specifies the ALU destination */
struct va_alu_dest {
	unsigned reg : 6;

	/* Acts as a write mask for 16-bit vec2. Leave both true for 16-bit */
	unsigned write_lo : 1;
	unsigned write_hi : 1;
} __attribute__((packed));

/* Byte 6 is the ALU opcode */
enum va_alu_op {
	VA_OP_NOP = 0x00,
	VA_OP_BRANCH = 0x1F,
	VA_OP_DISCARD = 0x20,
	VA_OP_POSTFRAG = 0x2F,
	VA_OP_CSEL_U32 = 0x50,
	VA_OP_CSEL_U16 = 0x51,
	VA_OP_CSEL_F32 = 0x54,
	VA_OP_CSEL_F16 = 0x55,
	VA_OP_CSEL_I32 = 0x58,
	VA_OP_CSEL_I16 = 0x59,
	VA_OP_LD_VAR_F32 = 0x5C,
	VA_OP_LD_VAR_F16 = 0x5D,
	VA_OP_LEA_ATTR = 0x5E,
	VA_OP_LOAD = 0x60,
	VA_OP_STORE = 0x61,
	VA_OP_LD_ATTR_IMM = 0x66,
	VA_OP_LD_ATTR = 0x76,
	VA_OP_ATEST = 0x7D,
	VA_OP_ZS_EMIT = 0x7E,
	VA_OP_BLEND = 0x7F,
	VA_OP_CONVERT = 0x90,
	VA_OP_MOV_32 = 0x91,
	VA_OP_FREXP = 0x99,
	VA_OP_SFU_32 = 0x9C,
	VA_OP_INTOP_32 = 0xA0,
	VA_OP_INTOP_16 = 0xA1, // like MKVEC.v2i16 on Bifrost, except float constants are allowed
	VA_OP_INTOP_8 = 0xA2,
	VA_OP_INTOP_64 = 0xA3,
	VA_OP_FADDMINMAX_32 = 0xA4,
	VA_OP_FADDMINMAX_16 = 0xA5,
	VA_OP_XINT32 = 0xA8,
	VA_OP_FFMA_32 = 0xB2,
	VA_OP_FFMA_16 = 0xB3,
	VA_OP_BITWISE_32 = 0xB4,
	VA_OP_BITWISE_16 = 0xB5,
	VA_OP_BITWISE_8 = 0xB6,
	VA_OP_MUX = 0xB8, // vec32 (per-bit) C ? B : A
	VA_OP_CUBE_SEL = 0xBC,
	VA_OP_CUBEFACE1 = 0xC0,
	VA_OP_CUBEFACE2 = 0xC1,
	VA_OP_ICMP_I32 = 0xF0,
	VA_OP_ICMP_U16 = 0xF1,
	VA_OP_FCMP_F32 = 0xF4,
	VA_OP_FCMP_F16 = 0xF5,
	VA_OP_IADD_IMM_32 = 0x110, // Used as canonical mov_imm
	VA_OP_IADD_IMM_16 = 0x111, // replicate arg yourself
	VA_OP_IADD_IMM_8 = 0x112, // replicate arg yourself
	VA_OP_FADD_IMM_32 = 0x114,
	VA_OP_FADD_IMM_16 = 0x115, // replicate arg yourself
	VA_OP_TEX_FETCH = 0x125,
	VA_OP_TEX = 0x128,
	VA_OP_VARTEX = 0x130,
	VA_OP_FMA_RSCALE_F32 = 0x160,
	VA_OP_SINTOP_32 = 0x1A8,
	VA_OP_SINTOP_16 = 0x1A9,
	VA_OP_SINTOP_8 = 0x1AA,
	VA_OP_SINTOP_64 = 0x1AB,
};

enum va_special {
	VA_SPECIAL_FRCP_32 = 0,
	VA_SPECIAL_FRCP_16 = 1,
	VA_SPECIAL_FRSQ_32 = 2,
	VA_SPECIAL_FRSQ_16 = 3,
	VA_SPECIAL_SIN_TABLE_U6 = 4,
	VA_SPECIAL_COS_TABLE_U6 = 5,
	VA_SPECIAL_FLOGD_32 = 8,

	/* Keep last */
	VA_NUM_SPECIAL
};

static const char *valhall_special_ops[VA_NUM_SPECIAL] = {
	"FRCP.f32", "FRCP.f16", "FRSQ.f32", "FRSQ.f16",
	"FSIN_TABLE.u6", "FCOS_TABLE.u6",
	"UNK_SFU_6", "UNK_SFU_7",
	"FLOGD.f32",
};

enum va_frexp {
	VA_SPECIAL_FREXPM_32 = 0,
	VA_SPECIAL_FREXPM_16 = 1,
	VA_SPECIAL_FREXPE_32 = 2,
	VA_SPECIAL_FREXPE_16 = 3,

	/* Keep last */
	VA_NUM_FREXP
};

static const char *valhall_frexp_ops[VA_NUM_FREXP] = {
	"FREXPM.f32", "FREXPM.v2f16",
	"FREXPE.f32", "FREXPE.v2f16",
};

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


static const char *valhall_tex_dimensions[4] = { "1d", "2d", "3d", "cube" };

/* TODO: What else? */
enum va_register_format {
	VA_REGISTER_FORMAT_F32 = 2,
	VA_REGISTER_FORMAT_F16 = 3,
	VA_REGISTER_FORMAT_U32 = 4,
	/* U16 should be here, but the conversions aren't supported anymore it looks like */
	/* TODO: Bifrost has 64-bit here, probably dropped from Valhall since
	 * 64-bit was already gone in v7. Maybe there's .auto here? */
};

static const char *valhall_register_formats[8] = { "unk0", "unk1", "f32", "f16", "u32", "unk5", "unk6", "unk7" };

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

static void
disassemble_metadata(FILE *fp, uint8_t meta)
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

static void
disassemble_alu_src(FILE *fp, uint8_t src)
{
	unsigned type = (src >> 6);
	unsigned value = (src & 0x3F);

	if (type == VA_SRC_IMM_TYPE) {
		fprintf(fp, "imm%u", value);
	} else if (type == VA_SRC_UNIFORM_TYPE) {
		fprintf(fp, "u%u", value);
	} else {
		bool discard = (type & 1);
		fprintf(fp, "%sr%u", discard ? "`" : "", value);
	}
}

static void
disassemble_float_alu_src(FILE *fp, uint8_t src, bool neg, bool abs)
{
	unsigned type = (src >> 6);
	unsigned value = (src & 0x3F);

	if (type == VA_SRC_IMM_TYPE) {
		/* Handle modifiers more naturally */
		if (neg)
			fprintf(fp, "-");

		print_va_fixed_imm(fp, value);

		/* Shouldn't be seen, unnecessary */
		if (abs)
			fprintf(fp, ".unk");

		/* Bypass other modifier printing */
		return;
	}

	disassemble_alu_src(fp, src);

	if (neg)
		fprintf(fp, ".neg");

	if (abs)
		fprintf(fp, ".abs");
}

static void
disassemble_alu_dest(FILE *fp, uint8_t dest, bool can_mask)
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

static void
print_va_op_size(FILE *fp, enum va_op_size sz, const char base)
{
	switch (sz) {
	case VA_OP_SIZE_64:
		fprintf(fp, "%c64", base);
		break;
	case VA_OP_SIZE_32:
		fprintf(fp, "%c32", base);
		break;
	case VA_OP_SIZE_16:
		fprintf(fp, "v2%c16", base);
		break;
	case VA_OP_SIZE_8:
		fprintf(fp, "v4%c8", base);
		break;
	default:
		assert(0);
		break;
	}
}

static void
print_swizzle(FILE *fp, enum va_op_size size, unsigned swz)
{
	if (size == VA_OP_SIZE_32)  {
		if (swz != VA_WIDEN_NONE)
			fprintf(fp, ".h%u", swz - VA_WIDEN_H0);
	} else if (size == VA_OP_SIZE_16) {
		fprintf(fp, ".%s", va_swizzles[swz]);
	} else {
		fprintf(fp, ".bunk%X", swz);
	}
}

static void
disassemble_float_alu(FILE *fp, const uint8_t *bytes, bool is_16, bool can_clamp,
		bool has_cmp,
		      unsigned nr_srcs, const char *name)
{
	enum va_alu_op op = bytes[6];
	struct va_swizzle_16 swizzles;
	memcpy(&swizzles, &bytes[3], 1);
	bool has_swizzles = nr_srcs <= 3;

	struct va_float_mods mods;
	memcpy(&mods, &bytes[4], 1);

	fprintf(fp, "%s.", name);
	enum va_op_size sz = is_16 ? VA_OP_SIZE_16 : VA_OP_SIZE_32;
	print_va_op_size(fp, sz, 'f');

	if (has_swizzles) {
		if (has_cmp) {
			fprintf(fp, ".%s", valhall_result_types[swizzles.round]);
		} else {
			if (swizzles.round)
				fprintf(fp, ".%s", valhall_round_modes[swizzles.round]);
		}
	}

	if (can_clamp) {
		if (mods.clamp_0_inf && mods.clamp_m1_1)
			fprintf(fp, ".clamp_0_1");
		else if (mods.clamp_0_inf)
			fprintf(fp, ".clamp_0_inf");
		else if (mods.clamp_m1_1)
			fprintf(fp, ".clamp_m1_1");
	} else if (has_cmp || op == VA_OP_DISCARD) {
		enum va_cond cond = bytes[4] & 0x7;
		fprintf(fp, ".%s", va_conditions[cond]);
	} else {
		assert(!mods.clamp_0_inf && !mods.clamp_m1_1);
	}

	disassemble_metadata(fp, bytes[7]);
	fprintf(fp, " ");
	disassemble_alu_dest(fp, bytes[5], true);

	if (nr_srcs >= 1) {
		fprintf(fp, ", ");
		disassemble_float_alu_src(fp, bytes[0], mods.neg0, mods.abs0);
		if (has_swizzles)
			print_swizzle(fp, sz, swizzles.swz0);
	}

	if (nr_srcs >= 2) {
		fprintf(fp, ", ");
		disassemble_float_alu_src(fp, bytes[1], mods.neg1, mods.abs1);
		if (has_swizzles)
			print_swizzle(fp, sz, swizzles.swz1);
	}

	if (nr_srcs >= 3) {
		fprintf(fp, ", ");
		disassemble_float_alu_src(fp, bytes[2], mods.neg2, mods.abs2);
		if (has_swizzles)
			print_swizzle(fp, sz, swizzles.swz2);
	}

	if (nr_srcs >= 4) {
		fprintf(fp, ", ");
		disassemble_float_alu_src(fp, bytes[3], false, false);
		assert(!has_swizzles);
	}
}

static void
disassemble_int_alu(FILE *fp, const uint8_t *bytes, enum va_op_size size, char base,
		    unsigned nr_srcs, const char *name)
{
	struct va_swizzle_16 swizzles;
	memcpy(&swizzles, &bytes[3], 1);
	bool has_swizzles = nr_srcs <= 3;

	fprintf(fp, "%s.", name);
	print_va_op_size(fp, size, base);

	/* IADD, ISUB .. not mad */
	if ((bytes[2] == 0 || bytes[2] == 0x01) && bytes[3] & 0x40)
		fprintf(fp, ".sat");

	disassemble_metadata(fp, bytes[7]);
	fprintf(fp, " ");
	disassemble_alu_dest(fp, bytes[5], true);

	if (nr_srcs >= 1) {
		fprintf(fp, ", ");
		disassemble_alu_src(fp, bytes[0]);
		if (has_swizzles)
			print_swizzle(fp, size, swizzles.swz0);
	}

	if (nr_srcs >= 2) {
		fprintf(fp, ", ");
		disassemble_alu_src(fp, bytes[1]);
		if (has_swizzles)
			print_swizzle(fp, size, swizzles.swz1);
	}

	if (nr_srcs >= 3) {
		fprintf(fp, ", ");
		disassemble_alu_src(fp, bytes[2]);
		if (has_swizzles)
			print_swizzle(fp, size, swizzles.swz2);
	}

	if (nr_srcs >= 4) {
		fprintf(fp, ", ");
		disassemble_alu_src(fp, bytes[3]);
		assert(!has_swizzles);
	}
}

static void
disassemble_sfu(FILE *fp, const uint8_t *bytes)
{
	enum va_special op = bytes[2];
	const char *opname = op < VA_NUM_SPECIAL ? valhall_special_ops[op] : NULL;
	if (opname)
		fprintf(fp, "%s", opname);
	else
		fprintf(fp, "UNK_SFU_%u", op);

	disassemble_metadata(fp, bytes[7]);
	fprintf(fp, " ");
	disassemble_alu_dest(fp, bytes[5], false);
	fprintf(fp, ", ");

	/* Clamps not supported on SFU, but neg/abs is */
	struct va_float_mods mods;
	memcpy(&mods, &bytes[4], 1);
	assert(!mods.clamp_0_inf && !mods.clamp_m1_1);

	struct va_swizzle_16 swizzles;
	memcpy(&swizzles, &bytes[3], 1);

	disassemble_float_alu_src(fp, bytes[0], mods.neg0, mods.abs0);
	print_swizzle(fp, op & 3, swizzles.swz0);
}

static void
disassemble_frexp(FILE *fp, const uint8_t *bytes)
{
	enum va_frexp op = bytes[2];
	const char *opname = op < VA_NUM_FREXP ? valhall_frexp_ops[op] : NULL;
	if (opname)
		fprintf(fp, "%s", opname);
	else
		fprintf(fp, "UNK_FREXP_%u", op);

	if (bytes[3] & 0x02)
		fprintf(fp, ".log");

	disassemble_metadata(fp, bytes[7]);
	fprintf(fp, " ");
	disassemble_alu_dest(fp, bytes[5], true);
	fprintf(fp, ", ");

	struct va_swizzle_16 swizzles;
	memcpy(&swizzles, &bytes[3], 1);

	disassemble_float_alu_src(fp, bytes[0], false, false);
	print_swizzle(fp, op & 3, swizzles.swz0);
}

static void
disassemble_float_imm_alu(FILE *fp, const uint8_t *bytes, const char *name)
{
	fprintf(fp, "%s", name);
	disassemble_metadata(fp, bytes[7]);
	fprintf(fp, " ");
	disassemble_alu_dest(fp, bytes[5], true);
	fprintf(fp, ", ");

	disassemble_float_alu_src(fp, bytes[0], false, false);
	fprintf(fp, ", ");

	uint32_t imm32 = 0;
	float immf = 0;
	memcpy(&imm32, bytes + 1, 4);
	memcpy(&immf, bytes + 1, 4);

	fprintf(fp, "#0x%08X /* %f */", imm32, immf);
}

static void
disassemble_mov(FILE *fp, const uint8_t *bytes, const char *name)
{
	fprintf(fp, "%s", name);
	disassemble_metadata(fp, bytes[7]);
	fprintf(fp, " ");
	disassemble_alu_dest(fp, bytes[5], true);
	fprintf(fp, ", r%u", bytes[0] & 0x3F);
}

static void
disassemble_bitwise(FILE *fp, const uint8_t *bytes, enum va_op_size size)
{
	const char *bitops[4] = { "AND", "OR", "XOR", "UNK3" };
	const char *bitop = bitops[bytes[3] & 0x3];
	bool lshift = (bytes[4] & 0x1);
	bool not2 = (bytes[4] & 0x8);
	bool not_result = (bytes[3] & 0x40);

	/* Notice the encoding already uses the lower 2 bits (swz2) and top 2
	 * bits, so this means we don't get swz2 */
	struct va_swizzle_16 swizzles;
	memcpy(&swizzles, &bytes[3], 1);

	fprintf(fp, "%cSHIFT_%s.%s%s", lshift ? 'L' : 'R', bitop,
			size == VA_OP_SIZE_32 ? "i32" :
			size == VA_OP_SIZE_16 ? "v2i16" : "v4i8",
			not_result ? ".not_result" : "");

	disassemble_metadata(fp, bytes[7]);
	fprintf(fp, " ");

	disassemble_alu_dest(fp, bytes[5], true);

	for (unsigned i = 0; i < 3; ++i) {
		fprintf(fp, ", ");
		disassemble_alu_src(fp, bytes[i]);
		if (not2 && i == 2)
			fprintf(fp, ".not");

		if (i != 1) {
			/* Yes, this is out of order... */
			unsigned swz = (i == 0) ? swizzles.swz0 : swizzles.swz1;
			print_swizzle(fp, size, swz);
		}
	}
}

static void
disassemble_csel(FILE *fp, const uint8_t *bytes, const char *suffix)
{
	enum va_cond cond = bytes[4] & 0x7;
	fprintf(fp, "CSEL.%s.%s", suffix, va_conditions[cond]);
	disassemble_metadata(fp, bytes[7]);
	fprintf(fp, " ");
	disassemble_alu_dest(fp, bytes[5], true);

	for (unsigned i = 0; i < 4; ++i) {
		fprintf(fp, ", ");
		disassemble_alu_src(fp, bytes[i]);
	}
}

static void
disassemble_branch(FILE *fp, const uint8_t *bytes)
{
	fprintf(fp, "BRANCHZ");
	disassemble_metadata(fp, bytes[7]);
	fprintf(fp, " ");

	/* Can jump +/- 26 bits, this is acceptable */
	int offset = 0;
	memcpy(&offset, bytes + 1, 4);
	offset &= 0x7ffffff;

	/* Sign extend by flipping sign bit and subtracting the sign bit from
	 * Hacker's Delight 2-6 via
	 * https://stackoverflow.com/questions/16220983/sign-extend-a-number-in-c
	 *
	 * Case (x >= 0): Then the sign bit is clear, so flipping yields the
	 * value with the sign bit added. Subtracting the sign bits returns x
	 * again.

	 * Case (x < 0); Then the sign bit is set, so flipping removes it.
	 * Subtracting yields the negative number represented by x, and the
	 * subtraction implicitly sign-extends to its full width */
	offset = (offset ^ 0x4000000) - 0x4000000;

	/* 0 means jump to the next instruction, normalize */
	offset++;

	disassemble_alu_src(fp, bytes[0]);
	fprintf(fp, ", %c%u", offset >= 0 ? '+' : '-', abs(offset));
}

static void
disassemble_unk(FILE *fp, const uint8_t *bytes)
{
	fprintf(fp, "unk");
	disassemble_metadata(fp, bytes[7]);
	fprintf(fp, " ");
}

static void
disassemble_tex(FILE *fp, const uint8_t *bytes)
{
	unsigned offset_index = (bytes[0] >> 1) & 0x3F;

	bool explicit_offset = bytes[1] & 0x08;
	bool shadow = (bytes[1] & 0x10);
	enum va_lod_mode lod_mode = (bytes[1] & 0xE0) >> 5;

	unsigned dest = bytes[2] & 0x3F;

	/* 0-3 unk */
	unsigned slot = bytes[3] >> 6;
	enum va_dim dim = (bytes[3] & 0x30) >> 4;

	/* TODO: can we ever pass 8+ registers? */
	unsigned sreg_count = (bytes[4] >> 1) & 0x7;
	bool skip = bytes[4] & 0x80;

	unsigned base_reg = bytes[5] & 0x3F;
	/* 0x80, 0x40 unk */

	fprintf(fp, "TEX");
	fprintf(fp, ".slot%u", slot);

	if (skip)
		fprintf(fp, ".skip");

	if (explicit_offset)
		fprintf(fp, ".offset");

	if (shadow)
		fprintf(fp, ".shadow");

	fprintf(fp, ".%s", valhall_tex_dimensions[dim]);
	fprintf(fp, "%s", valhall_lod_modes[lod_mode]);

	disassemble_metadata(fp, bytes[7]);

	fprintf(fp, " r%u, ", dest);

	for (unsigned i = 0; i < sreg_count; ++i)
		fprintf(fp, "%sr%u", (i > 0) ? ":" : "", base_reg + i);

	/* TODO: What does this index into? Something in the data structures?
	 * Why does it only work for negative offsets? */
	if (offset_index)
		fprintf(fp, " + offset%u", offset_index);
}

static void
disassemble_zs_emit(FILE *fp, const uint8_t *bytes)
{
	uint8_t descriptor = bytes[3];
	bool stencil = (descriptor & 0x01);
	bool depth = (descriptor & 0x02);

	if (bytes[3] > 3) {
		disassemble_unk(fp, bytes);
		return;
	}

	fprintf(fp, "ZS_EMIT");
	disassemble_metadata(fp, bytes[7]);

	if (stencil)
		fprintf(fp, ".stencil");
	if (depth)
		fprintf(fp, ".z");

	fprintf(fp, ", ");
	fprintf(fp, "r%u", bytes[5] & 0x3f); // Coverage mask
	fprintf(fp, ", ");
	disassemble_float_alu_src(fp, bytes[0], false, false); // Z
	fprintf(fp, ", ");
	disassemble_alu_src(fp, bytes[1]); // S
	fprintf(fp, ", ");
	disassemble_alu_src(fp, bytes[2]); // Coverage mask
}

static void
disassemble_icmp(FILE *fp, const uint8_t *bytes, const char *suffix)
{
	enum va_op_size sz = bytes[0] & 3;
	struct va_swizzle_16 swizzles;
	memcpy(&swizzles, &bytes[3], 1);
	enum va_cond cond = bytes[4] & 0x7;

	fprintf(fp, "ICMP.%s", suffix);
	disassemble_metadata(fp, bytes[7]);
	fprintf(fp, ".%s", valhall_result_types[swizzles.round]);
	fprintf(fp, ".%s", va_conditions[cond]);
	fprintf(fp, " ");
	disassemble_alu_dest(fp, bytes[5], true);
	fprintf(fp, ", ");
	disassemble_alu_src(fp, bytes[0]);
	print_swizzle(fp, sz, swizzles.swz0);
	fprintf(fp, ", ");
	disassemble_alu_src(fp, bytes[1]);
	print_swizzle(fp, sz, swizzles.swz1);
}

static void
disassemble_ld_attr(FILE *fp, const uint8_t *bytes, bool imm)
{
	unsigned vecsize = ((bytes[3] >> 4) & 0x3) + 1;
	enum va_register_format regfmt = (bytes[3] & 0x7);

	fprintf(fp, "LD_ATTR%s", imm ? "_IMM" : "");
	disassemble_metadata(fp, bytes[7]);
	fprintf(fp, ".slot%u", bytes[3] >> 6);
	fprintf(fp, ".%s", valhall_register_formats[regfmt]);
	if (vecsize > 1)
		fprintf(fp, ".v%u", vecsize);

	fprintf(fp, " r%u", bytes[5] & 0x3F);
	fprintf(fp, ", ");
	disassemble_alu_src(fp, bytes[0]); // vertex ID
	fprintf(fp, ", ");
	disassemble_alu_src(fp, bytes[1]); // instance ID
	fprintf(fp, ", ");

	if (imm)
		fprintf(fp, "index:%u", bytes[2] >> 4);
	else
		disassemble_alu_src(fp, bytes[2]); // index - must not be divergent
}

void
disassemble_valhall(FILE *fp, const uint64_t *code, unsigned size)
{
	assert((size & 7) == 0);

	/* Segment into 8-byte instructions */
	for (unsigned i = 0; i < (size / 8); ++i) {
		uint64_t instr = code[i];
		const uint8_t *bytes = (const uint8_t *) &instr;
		uint16_t op = bytes[6] | ((bytes[7] & 1) << 8);

		/* TODO: is there a stop-bit? or does all-0's mean stop? */
		if (instr == 0)
			return;

		/* Print byte pattern */
		for (unsigned j = 0; j < 8; ++j)
			fprintf(fp, "%02x ", (uint8_t) (instr >> (j * 8)));

		fprintf(fp, "   ");

		switch (op) {
		case VA_OP_CONVERT:
			if (bytes[2] == 0x0)
				disassemble_float_alu(fp, bytes, true, false, false, 1, "S8_TO_S32");
			else if (bytes[2] == 0x10)
				disassemble_float_alu(fp, bytes, true, false, false, 1, "U8_TO_U32");
			else if (bytes[2] == 0x1)
				disassemble_float_alu(fp, bytes, true, false, false, 1, "S8_TO_F32");
			else if (bytes[2] == 0x11)
				disassemble_float_alu(fp, bytes, true, false, false, 1, "U8_TO_F32");
			else if (bytes[2] == 0x2)
				disassemble_float_alu(fp, bytes, true, false, false, 1, "S8_TO_S16");
			else if (bytes[2] == 0x12)
				disassemble_float_alu(fp, bytes, true, false, false, 1, "U8_TO_U16");
			else if (bytes[2] == 0x3)
				disassemble_float_alu(fp, bytes, true, false, false, 1, "S8_TO_F16");
			else if (bytes[2] == 0x13)
				disassemble_float_alu(fp, bytes, true, false, false, 1, "U8_TO_F16");

			else if (bytes[2] == 0x4)
				disassemble_float_alu(fp, bytes, true, false, false, 1, "S16_TO_S32");
			else if (bytes[2] == 0x14)
				disassemble_float_alu(fp, bytes, true, false, false, 1, "U16_TO_U32");
			else if (bytes[2] == 0x5)
				disassemble_float_alu(fp, bytes, true, false, false, 1, "S16_TO_F32");
			else if (bytes[2] == 0x15)
				disassemble_float_alu(fp, bytes, true, false, false, 1, "U16_TO_F32");
			/* 0x6 would be S16_TO_S16 which would not make sense */
			else if (bytes[2] == 0x7)
				disassemble_float_alu(fp, bytes, true, false, false, 1, "S16_TO_F16");
			else if (bytes[2] == 0x17)
				disassemble_float_alu(fp, bytes, true, false, false, 1, "U16_TO_F16");

			/* 0x8 would be S32_TO_S32 which would not make sense */
			else if (bytes[2] == 0x09)
				disassemble_float_alu(fp, bytes, false, false, false, 1, "S32_TO_F32");
			else if (bytes[2] == 0x19)
				disassemble_float_alu(fp, bytes, false, false, false, 1, "U32_TO_F32");
			/* 0xA would be S32_TO_S16 which is a no-op */
			/* 0xB would be S32_TO_F16, but this is not supported -- use S32_TO_F32 and downconvert instead */

			else if (bytes[2] == 0x0B)
				disassemble_float_alu(fp, bytes, true, false, false, 1, "F16_TO_F32");
			else if (bytes[2] == 0x0C)
				disassemble_float_alu(fp, bytes, false, false, false, 1, "F32_TO_S32");
			else if ((bytes[2] & ~0x2) == 0x0D)
				disassemble_float_alu(fp, bytes, (bytes[2] & 0x2), false, false, 1, "FROUND");
			else if (bytes[2] == 0x0E)
				disassemble_float_alu(fp, bytes, true, false, false, 1, "F16_TO_S16");
			else if (bytes[2] == 0x1C)
				disassemble_float_alu(fp, bytes, false, false, false, 1, "F32_TO_U32");
			else if (bytes[2] == 0x1E)
				disassemble_float_alu(fp, bytes, true, false, false, 1, "F16_TO_U16");
			else
				disassemble_unk(fp, bytes);
			break;
		case VA_OP_FADDMINMAX_16:
		case VA_OP_FADDMINMAX_32:
			disassemble_float_alu(fp, bytes, op == VA_OP_FADDMINMAX_16, true, false, 2,
					bytes[2] == 0 ? "FADD" :
					bytes[2] == 2 ? "FMIN" :
					bytes[2] == 3 ? "FMAX" :
					bytes[2] == 6 ? "FRSCALE" : // used in arg reduction for fexp2
					bytes[2] == 8 ? "FEXP" : // fp32 only, takes f32_to_s32(scale), orig, base 2
					bytes[2] == 9 ? "FADD_LSCALE" : // used for flog2, fp32
					"FUNKNOWN");
			break;
		case VA_OP_FADD_IMM_32:
			disassemble_float_imm_alu(fp, bytes, "FADD.f32");
			break;
		case VA_OP_FADD_IMM_16:
			disassemble_float_imm_alu(fp, bytes, "FADD.v2f16");
			break;
		case VA_OP_IADD_IMM_32:
			disassemble_float_imm_alu(fp, bytes, "IADD.i32");
			break;
		case VA_OP_IADD_IMM_16:
			disassemble_float_imm_alu(fp, bytes, "IADD.v2i16");
			break;
		case VA_OP_IADD_IMM_8:
			disassemble_float_imm_alu(fp, bytes, "IADD.v4i8");
			break;
		case VA_OP_FMA_RSCALE_F32:
			disassemble_float_alu(fp, bytes, false, true, false, 4, "FMA_RSCALE");
			break;
		case VA_OP_FFMA_32:
			disassemble_float_alu(fp, bytes, false, true, false, 3, "FMA");
			break;
		case VA_OP_FFMA_16:
			disassemble_float_alu(fp, bytes, true, true,  false, 3,"FMA");
			break;
		case VA_OP_INTOP_8:
		case VA_OP_INTOP_16:
		case VA_OP_INTOP_32:
		case VA_OP_INTOP_64:
		case VA_OP_SINTOP_8:
		case VA_OP_SINTOP_16:
		case VA_OP_SINTOP_32:
		case VA_OP_SINTOP_64:
		{
			bool sign = (op >= VA_OP_SINTOP_8) && (op <= VA_OP_SINTOP_64);
			char pre = sign ? 's' : 'u';

			if (bytes[2] == 0x00)
				disassemble_int_alu(fp, bytes, op & 0x3, pre, 2, "IADD");
			else if (bytes[2] == 0x01)
				disassemble_int_alu(fp, bytes, op & 0x3, pre, 2, "ISUB");
			else if (bytes[2] == 0x05)
				disassemble_int_alu(fp, bytes, op & 0x3, pre, 2, "FMKVEC");
			else if (bytes[2] == 0x0A)
				disassemble_int_alu(fp, bytes, op & 0x3, pre, 2, "IMUL");
			else if (bytes[2] == 0x0B)
				disassemble_int_alu(fp, bytes, op & 0x3, pre, 2, bytes[3] & 0x40 ? "IRHADD" : "IHADD");
			else if (bytes[2] == 0x0F)
				disassemble_int_alu(fp, bytes, op & 0x3, pre, 2, "IUNK");
			else if (bytes[2] == 0x17)
				disassemble_int_alu(fp, bytes, op & 0x3, pre, 2, "IADDC_0"); // Used in 64-bit add sequences
			else if (bytes[2] == 0x27)
				disassemble_int_alu(fp, bytes, op & 0x3, pre, 2, "IADDC_1"); // Used in 64-bit add sequences
			else if (bytes[2] == 0x37)
				disassemble_int_alu(fp, bytes, op & 0x3, pre, 2, "IADDC_2"); // Used in 64-bit add sequences
			else
				disassemble_unk(fp, bytes);
			break;
		}

		case VA_OP_BITWISE_8:
		case VA_OP_BITWISE_16:
		case VA_OP_BITWISE_32:
			disassemble_bitwise(fp, bytes, (op & 3));
			break;

		case VA_OP_MUX:
		     disassemble_int_alu(fp, bytes, op & 0x3, 'i', 3, "MUX");
		     break;

		case VA_OP_CSEL_F32: disassemble_csel(fp, bytes, "f32"); break;
		case VA_OP_CSEL_F16: disassemble_csel(fp, bytes, "v2f16"); break;
		case VA_OP_CSEL_U32: disassemble_csel(fp, bytes, "u32"); break;
		case VA_OP_CSEL_U16: disassemble_csel(fp, bytes, "v2u16"); break;
		case VA_OP_CSEL_I32: disassemble_csel(fp, bytes, "i32"); break;
		case VA_OP_CSEL_I16: disassemble_csel(fp, bytes, "v2i16"); break;

		case VA_OP_NOP:
		     disassemble_float_alu(fp, bytes, false, false, false, 0, "NOP");
		     break;

		case VA_OP_FCMP_F32:
		     disassemble_float_alu(fp, bytes, false, false, true, 2, "FCMP");
		     break;
		case VA_OP_DISCARD:
		     disassemble_float_alu(fp, bytes, false, false, false, 2, "DISCARD");
		     break;

		case VA_OP_FCMP_F16:
		     disassemble_float_alu(fp, bytes, true, false, true, 2, "FCMP");
		     break;

		case VA_OP_CUBEFACE1:
		     disassemble_float_alu(fp, bytes, false, false, false, 3, "CUBEFACE1");
		     break;
		case VA_OP_CUBEFACE2:
		     disassemble_float_alu(fp, bytes, false, false, false, 3, "CUBEFACE2");
		     break;
		case VA_OP_SFU_32:
		     disassemble_sfu(fp, bytes);
		     break;
		case VA_OP_FREXP:
		     disassemble_frexp(fp, bytes);
		     break;
		case VA_OP_MOV_32:
			if (bytes[2] == 0x0)
				disassemble_mov(fp, bytes, "MOV.i32");
			else if (bytes[2] == 0x4)
				disassemble_mov(fp, bytes, "CLZ.i32");
			else if (bytes[2] == 0x8)
				disassemble_mov(fp, bytes, "ABS.i32");
			else if (bytes[2] == 0xC)
				disassemble_mov(fp, bytes, "POPCOUNT.i32");
			else if (bytes[2] == 0xD)
				disassemble_mov(fp, bytes, "BITREV.i32");
			else
				disassemble_unk(fp, bytes);
			break;
		case VA_OP_POSTFRAG:
			fprintf(fp, "TODO.postfrag");
			disassemble_metadata(fp, bytes[7]);
			break;
		case VA_OP_LD_VAR_F32:
		case VA_OP_LD_VAR_F16:
			fprintf(fp, "TODO.ld_var%s", op == VA_OP_LD_VAR_F16 ? ".f16" : ".f32");
			disassemble_metadata(fp, bytes[7]);
			fprintf(fp, ".slot%u", bytes[3] >> 6);
			fprintf(fp, " r%u", bytes[5] & 0x3F);
			break;
		case VA_OP_LD_ATTR:
			disassemble_ld_attr(fp, bytes, false);
			break;
		case VA_OP_LD_ATTR_IMM:
			disassemble_ld_attr(fp, bytes, true);
			break;
		case VA_OP_LEA_ATTR:
			fprintf(fp, "TODO.lea_attr");
			disassemble_metadata(fp, bytes[7]);
			fprintf(fp, ".slot%u", bytes[3] >> 6);
			fprintf(fp, " r%u", bytes[5] & 0x3F);
			break;
		case VA_OP_LOAD:
			fprintf(fp, "TODO.load");
			disassemble_metadata(fp, bytes[7]);
			fprintf(fp, ".slot%u", bytes[3] >> 6);
			fprintf(fp, " r%u", bytes[5] & 0x3F);
			fprintf(fp, ", ");
			disassemble_alu_src(fp, bytes[0]);
			break;
		case VA_OP_STORE:
			fprintf(fp, "TODO.store");
			disassemble_metadata(fp, bytes[7]);
			fprintf(fp, " ");
			disassemble_alu_src(fp, bytes[0]);
			fprintf(fp, ", @r%u", bytes[5] & 0x3F);
			break;
		case VA_OP_VARTEX:
			fprintf(fp, "TODO.vartex");
			disassemble_metadata(fp, bytes[7]);
			fprintf(fp, " ");
			fprintf(fp, "r%u", bytes[5] & 0x3F);
			break;
		case VA_OP_TEX:
			disassemble_tex(fp, bytes);
			break;
		case VA_OP_ATEST:
			fprintf(fp, "ATEST");
			disassemble_metadata(fp, bytes[7]);
			fprintf(fp, " r%u, r%u, r%u", bytes[5] & 0x3F, bytes[0] & 0x3F, bytes[1] & 0x3f);
			break;
		case VA_OP_BLEND:
			fprintf(fp, "TODO.blend");
			disassemble_metadata(fp, bytes[7]);
			fprintf(fp, " 0x%x, r%u, @r%u", bytes[0], bytes[2], bytes[5] & 0x3f);
			break;
		case VA_OP_TEX_FETCH:
			fprintf(fp, "TODO.texfetch");
			disassemble_metadata(fp, bytes[7]);
			break;
		case VA_OP_ZS_EMIT:
			disassemble_zs_emit(fp, bytes);
			break;
		case VA_OP_CUBE_SEL:
			if (bytes[3] == 0)
				disassemble_float_alu(fp, bytes, false, false, false, 3, "CUBE_SSEL");
			else if (bytes[3] == 1)
				disassemble_float_alu(fp, bytes, false, false, false, 3, "CUBE_TSEL");
			else
				disassemble_unk(fp, bytes);
			break;
		case VA_OP_BRANCH:
			disassemble_branch(fp, bytes);
			break;
		case VA_OP_ICMP_I32:
			disassemble_icmp(fp, bytes, "i32");
			break;
		case VA_OP_ICMP_U16:
			disassemble_icmp(fp, bytes, "u16");
			break;
		default:
			disassemble_unk(fp, bytes);
			break;
		}

		fprintf(fp, "\n");
	}
}
