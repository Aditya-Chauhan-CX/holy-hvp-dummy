



// (c) Holly Australia Pty Ltd 2010

#include "atom.h"
#include <gtest/gtest.h>

// ------------------------------------------------------------------------

const char msgAtomCharZero[] = {
   /* char   c   */  '\x00'
};

const char msgAtomShortZero[] = {
   /* short  n16 */  '\x00', '\x00',
};

const char msgAtomLongZero[] = {
   /* long   n32 */  '\x00', '\x00', '\x00', '\x00'
};

const char msgAtomFloatZero[] = {
   /* float  f32 */  '\x00', '\x00', '\x00', '\x00'
};

const char msgAtomDoubleZero[] = {
   /* double f64 */  '\x00', '\x00', '\x00', '\x00', '\x00', '\x00', '\x00', '\x00'
};

// ------------------------------------------------------------------------

const char msgAtomCharVal[] = {
   /* char   c   */  '\x12',
};

const char msgAtomShortVal[] = {
   /* short  n16 */  '\x12', '\x34'
};

const char msgAtomLongVal[] = {
   /* long   n32 */  '\x12', '\x34', '\x56', '\x78'
};

const char msgAtomFloatVal[] = {
   /* float  f32 */  '\x12', '\x34', '\x56', '\x78'
};

const char msgAtomDoubleVal[] = {
   /* double f64 */  '\x12', '\x34', '\x56', '\x78', '\x9a', '\xbc', '\xde', '\xf0'
};

// ------------------------------------------------------------------------
const char msgAtomShortMaxS[] = {
   /* short  n16 */  '\x7f', '\xff'
};

const char msgAtomLongMaxS[] = {
   /* long   n32 */  '\x7f', '\xff', '\xff', '\xff'
};

const char msgAtomShortMinS[] = {
   /* short  n16 */  '\xff', '\xff'
};

const char msgAtomLongMinS[] = {
   /* long   n32 */  '\xff', '\xff', '\xff', '\xff'
};

const char msgAtomShortMaxU[] = {
   /* short  n16 */  '\xff', '\xff'
};

const char msgAtomLongMaxU[] = {
   /* long   n32 */  '\xff', '\xff', '\xff', '\xff'
};
// ------------------------------------------------------------------------

const char msgAtomCharNeg[] = {
   /* char   c   */  '\xfe',         // -0x02
};

const char msgAtomShortNeg[] = {
   /* short  n16 */  '\xfe', '\xdc'   // -0x0124
};

const char msgAtomLongNeg[] = {
   /* long   n32 */  '\xfe', '\xdc', '\xba', '\x98'  // -0x01234568
};

// ------------------------------------------------------------------------

TEST(t_g1, atom_char_zero_encode)
{
   AtomChar a = {0};
   void* buffer = calloc(1, 1000);

   size_t msg_size = encode_AtomChar_Message(&a, (unsigned char*)buffer, 1000);
   EXPECT_EQ(sizeof(msgAtomCharZero), msg_size);
   EXPECT_EQ(0, memcmp(msgAtomCharZero, buffer, msg_size));
   free(buffer);
}

TEST(t_g1, atom_short_zero_encode)
{
   AtomShort a = {0};
   void* buffer = calloc(1, 1000);

   size_t msg_size = encode_AtomShort_Message(&a, (unsigned char*)buffer, 1000);
   EXPECT_EQ(sizeof(msgAtomShortZero), msg_size);
   EXPECT_EQ(0, memcmp(msgAtomShortZero, buffer, msg_size));
   free(buffer);
}

TEST(t_g1, atom_long_zero_encode)
{
   AtomLong a = {0};
   void* buffer = calloc(1, 1000);

   size_t msg_size = encode_AtomLong_Message(&a, (unsigned char*)buffer, 1000);
   EXPECT_EQ(sizeof(msgAtomLongZero), msg_size);
   EXPECT_EQ(0, memcmp(msgAtomLongZero, buffer, msg_size));
   free(buffer);
}

TEST(t_g1, atom_float_zero_encode)
{
   AtomFloat a = {0};
   void* buffer = calloc(1, 1000);

   size_t msg_size = encode_AtomFloat_Message(&a, (unsigned char*)buffer, 1000);
   EXPECT_EQ(sizeof(msgAtomFloatZero), msg_size);
   EXPECT_EQ(0, memcmp(msgAtomFloatZero, buffer, msg_size));
   free(buffer);
}

TEST(t_g1, atom_double_zero_encode)
{
   AtomDouble a = {0};
   void* buffer = calloc(1, 1000);

   size_t msg_size = encode_AtomDouble_Message(&a, (unsigned char*)buffer, 1000);
   EXPECT_EQ(sizeof(msgAtomDoubleZero), msg_size);
   EXPECT_EQ(0, memcmp(msgAtomDoubleZero, buffer, msg_size));
   free(buffer);
}

// ------------------------------------------------------------------------

TEST(t_g1, atom_char_val_encode)
{
   AtomChar a = {'\x12'};
   void* buffer = calloc(1, 1000);

   size_t msg_size = encode_AtomChar_Message(&a, (unsigned char*)buffer, 1000);
   EXPECT_EQ(sizeof(msgAtomCharVal), msg_size);
   EXPECT_EQ(0, memcmp(msgAtomCharVal, buffer, msg_size));
   free(buffer);
}

TEST(t_g1, atom_short_val_encode)
{
   AtomShort a = {0x1234};
   void* buffer = calloc(1, 1000);

   size_t msg_size = encode_AtomShort_Message(&a, (unsigned char*)buffer, 1000);
   EXPECT_EQ(sizeof(msgAtomShortVal), msg_size);
   EXPECT_EQ(0, memcmp(msgAtomShortVal, buffer, msg_size));
   free(buffer);
}

TEST(t_g1, atom_long_val_encode)
{
   AtomLong a = {0x12345678L};
   void* buffer = calloc(1, 1000);

   size_t msg_size = encode_AtomLong_Message(&a, (unsigned char*)buffer, 1000);
   EXPECT_EQ(sizeof(msgAtomLongVal), msg_size);
   EXPECT_EQ(0, memcmp(msgAtomLongVal, buffer, msg_size));
   free(buffer);
}

TEST(t_g1, atom_float_val_encode)
{
   AtomFloat a = {5.6904566e-28};
   void* buffer = calloc(1, 1000);

   size_t msg_size = encode_AtomFloat_Message(&a, (unsigned char*)buffer, 1000);
   EXPECT_EQ(sizeof(msgAtomFloatVal), msg_size);
   EXPECT_EQ(0, memcmp(msgAtomFloatVal, buffer, msg_size));
   free(buffer);
}

TEST(t_g1, atom_double_val_encode)
{
   AtomDouble a = {5.626349274901198034931323603413e-221L};
   void* buffer = calloc(1, 1000);

   size_t msg_size = encode_AtomDouble_Message(&a, (unsigned char*)buffer, 1000);
   EXPECT_EQ(sizeof(msgAtomDoubleVal), msg_size);
   EXPECT_EQ(0, memcmp(msgAtomDoubleVal, buffer, msg_size));
   free(buffer);
}

// ------------------------------------------------------------------------
// DECODING

// Zero
TEST(t_g1, atom_char_zero_decode)
{
   AtomChar a = {0};
   size_t n = decode_AtomChar_Message(&a, (unsigned char*)msgAtomCharZero);
   EXPECT_EQ(sizeof(msgAtomCharZero), n);
   EXPECT_EQ('\0', a.c);
}

TEST(t_g1, atom_short_zero_decode)
{
   AtomShort a = {0};
   size_t n = decode_AtomShort_Message(&a, (unsigned char*)msgAtomShortZero);
   EXPECT_EQ(sizeof(msgAtomShortZero), n);
   EXPECT_EQ(0, a.n16);
}

TEST(t_g1, atom_long_zero_decode)
{
   AtomLong a = {0};
   size_t n = decode_AtomLong_Message(&a, (unsigned char*)msgAtomLongZero);
   EXPECT_EQ(sizeof(msgAtomLongZero), n);
   EXPECT_EQ(0L, a.n32);
}

TEST(t_g1, atom_float_zero_decode)
{
   AtomFloat a = {0};
   size_t n = decode_AtomFloat_Message(&a, (unsigned char*)msgAtomFloatZero);
   EXPECT_EQ(sizeof(msgAtomFloatZero), n);
   EXPECT_FLOAT_EQ(0.0, a.f32);
}

TEST(t_g1, atom_double_zero_decode)
{
   AtomDouble a = {0};
   size_t n = decode_AtomDouble_Message(&a, (unsigned char*)msgAtomDoubleZero);
   EXPECT_EQ(sizeof(msgAtomDoubleZero), n);
   EXPECT_DOUBLE_EQ(0.0L, a.f64);
}

// --------------------------------
// Value

TEST(t_g1, atom_char_val_decode)
{
   AtomChar a = {0};
   size_t n = decode_AtomChar_Message(&a, (unsigned char*)msgAtomCharVal);
   EXPECT_EQ(sizeof(msgAtomCharVal), n);
   EXPECT_EQ('\x12', a.c);
}

TEST(t_g1, atom_short_val_decode)
{
   AtomShort a = {0};
   size_t n = decode_AtomShort_Message(&a, (unsigned char*)msgAtomShortVal);
   EXPECT_EQ(sizeof(msgAtomShortVal), n);
   EXPECT_EQ(0x1234, a.n16);
}

TEST(t_g1, atom_long_val_decode)
{
   AtomLong a = {0};
   size_t n = decode_AtomLong_Message(&a, (unsigned char*)msgAtomLongVal);
   EXPECT_EQ(sizeof(msgAtomLongVal), n);
   EXPECT_EQ(0x12345678L, a.n32);
}

TEST(t_g1, atom_float_val_decode)
{
   AtomFloat a = {0};

   size_t n = decode_AtomFloat_Message(&a, (unsigned char*)msgAtomFloatVal);
   EXPECT_EQ(sizeof(msgAtomFloatVal), n);
   EXPECT_FLOAT_EQ(5.6904566e-28, a.f32);
}

TEST(t_g1, atom_double_val_decode)
{
   AtomDouble a = {0};

   size_t n = decode_AtomDouble_Message(&a, (unsigned char*)msgAtomDoubleVal);
   EXPECT_EQ(sizeof(msgAtomDoubleVal), n);
   EXPECT_DOUBLE_EQ(5.626349274901198034931323603413e-221L, a.f64);
}


// ------------------------------------------------------------------------
// Max Val

TEST(t_g1, atom_short_max_decode)
{
   AtomShort a = {0};
   size_t n = decode_AtomShort_Message(&a, (unsigned char*)msgAtomShortMaxS);
   EXPECT_EQ(sizeof(msgAtomShortMaxS), n);
   EXPECT_EQ(int16_t{0x7fff}, a.n16);
}


TEST(t_g1, atom_long_max_decode)
{
   AtomLong a = {0};
   size_t n = decode_AtomLong_Message(&a, (unsigned char*)msgAtomLongMaxS);
   EXPECT_EQ(sizeof(msgAtomLongMaxS), n);
   EXPECT_EQ(int32_t{0x7fffffff}, a.n32);
}

TEST(t_g1, atom_unsigned_short_max_decode)
{
   AtomUnsignedShort a = {0};
   size_t n = decode_AtomUnsignedShort_Message(&a, (unsigned char*)msgAtomShortMaxU);
   EXPECT_EQ(sizeof(msgAtomShortMaxU), n);
   EXPECT_EQ(uint16_t{0xffffu}, a.u16);
}


TEST(t_g1, atom_unsigned_long_max_decode)
{
   AtomUnsignedLong a = {0};
   size_t n = decode_AtomUnsignedLong_Message(&a, (unsigned char*)msgAtomLongMaxU);
   EXPECT_EQ(sizeof(msgAtomLongMaxU), n);
   // We unpack "unsigned long" a bit weirdly.
   // The serialisation format for "long" is only four bytes.
   // We "sign extend" that to the full 8 bytes of native longs.
   EXPECT_EQ(0xffff'ffff'ffff'ffffUL, a.u32);
}

TEST(t_g1, atom_short_min_decode)
{
   AtomShort a = {0};
   size_t n = decode_AtomShort_Message(&a, (unsigned char*)msgAtomShortMinS);
   EXPECT_EQ(sizeof(msgAtomShortMinS), n);
   EXPECT_EQ(short{-1}, a.n16);
}

TEST(t_g1, atom_long_min_decode)
{
   AtomLong a = {0};
   size_t n = decode_AtomLong_Message(&a, (unsigned char*)msgAtomLongMinS);
   EXPECT_EQ(sizeof(msgAtomLongMinS), n);
   // Here, the sign extension is correct
   EXPECT_EQ(-1L, a.n32);
}

// ------------------------------------------------------------------------
// Negative ints
TEST(t_g1, atom_char_neg_encode)
{
   AtomChar a = {'\xfe'};
   void* buffer = calloc(1, 1000);

   size_t msg_size = encode_AtomChar_Message(&a, (unsigned char*)buffer, 1000);
   EXPECT_EQ(sizeof(msgAtomCharNeg), msg_size);
   EXPECT_EQ(0, memcmp(msgAtomCharNeg, buffer, msg_size));
   free(buffer);
}

TEST(t_g1, atom_short_neg_encode)
{
   AtomShort a = {-0x0124};
   void* buffer = calloc(1, 1000);

   size_t msg_size = encode_AtomShort_Message(&a, (unsigned char*)buffer, 1000);
   EXPECT_EQ(sizeof(msgAtomShortNeg), msg_size);
   EXPECT_EQ(0, memcmp(msgAtomShortNeg, buffer, msg_size));
   free(buffer);
}

TEST(t_g1, atom_long_neg_encode)
{
   AtomLong a = {-0x01234568L};
   void* buffer = calloc(1, 1000);

   size_t msg_size = encode_AtomLong_Message(&a, (unsigned char*)buffer, 1000);
   EXPECT_EQ(sizeof(msgAtomLongNeg), msg_size);
   EXPECT_EQ(0, memcmp(msgAtomLongNeg, buffer, msg_size));
   free(buffer);
}




TEST(t_g1, atom_char_neg_decode)
{
   AtomChar a = {0};
   size_t n = decode_AtomChar_Message(&a, (unsigned char*)msgAtomCharNeg);
   EXPECT_EQ(sizeof(msgAtomCharNeg), n);
   EXPECT_EQ('\xfe', a.c);
}

TEST(t_g1, atom_short_neg_decode)
{
   AtomShort a = {0};
   size_t n = decode_AtomShort_Message(&a, (unsigned char*)msgAtomShortNeg);
   EXPECT_EQ(sizeof(msgAtomShortNeg), n);
   EXPECT_EQ(-0x0124, a.n16);
}

TEST(t_g1, atom_long_neg_decode)
{
   AtomLong a = {0};
   size_t n = decode_AtomLong_Message(&a, (unsigned char*)msgAtomLongNeg);
   EXPECT_EQ(sizeof(msgAtomLongNeg), n);
   EXPECT_EQ(-0x01234568L, a.n32);
}
