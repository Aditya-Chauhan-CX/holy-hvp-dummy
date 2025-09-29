// (c) Holly Australia Pty Ltd 2010

#include "agg.h"
#include <gtest/gtest.h>

// ------------------------------------------------------------------------

const char msgAggZero[] = {
   /* char   c   */  '\x00',
   /* short  n16 */  '\x00', '\x00',
   /* long   n32 */  '\x00', '\x00', '\x00', '\x00',
   /* float  f32 */  '\x00', '\x00', '\x00', '\x00',
   /* double f64 */  '\x00', '\x00', '\x00', '\x00', '\x00', '\x00', '\x00', '\x00'
};

// ------------------------------------------------------------------------

const char msgAggVal[] = {
   /* char   c   */  '\x12',
   /* short  n16 */  '\x12', '\x34',
   /* long   n32 */  '\x12', '\x34', '\x56', '\x78',
   /* float  f32 */  '\x12', '\x34', '\x56', '\x78',
   /* double f64 */  '\x12', '\x34', '\x56', '\x78', '\x9a', '\xbc', '\xde', '\xf0'
};

// ------------------------------------------------------------------------

TEST(t_g1, agg_zero_encode)
{
   Agg a = {0, 0, 0L, 0.0, 0.0L};
   void* buffer = calloc(1, 1000);

   int msg_size = encode_Agg_Message(&a, (unsigned char*)buffer, 1000);
   EXPECT_EQ(sizeof(msgAggZero), msg_size);
   EXPECT_EQ(0, memcmp(msgAggZero, buffer, msg_size));
   free(buffer);
}

TEST(t_g1, agg_val_encode)
{
   Agg a = {'\x12',
            0x1234, 0x12345678L,
            5.6904566e-28, 5.626349274901198034931323603413e-221L};
   void* buffer = calloc(1, 1000);

   int msg_size = encode_Agg_Message(&a, (unsigned char*)buffer, 1000);
   EXPECT_EQ(sizeof(msgAggVal), msg_size);
   EXPECT_EQ(0, memcmp(msgAggVal, buffer, msg_size));
   free(buffer);
}

// ------------------------------------------------------------------------
// DECODING

// Zero
TEST(t_g1, agg_zero_decode)
{
   Agg a = {0};
   int n = decode_Agg_Message(&a, (unsigned char*)msgAggZero);
   EXPECT_EQ(sizeof(msgAggZero), n);
   EXPECT_EQ('\x0', a.c);
   EXPECT_EQ(0, a.n16);
   EXPECT_EQ(0L, a.n32);
   EXPECT_FLOAT_EQ(0.0, a.f32);
   EXPECT_DOUBLE_EQ(0.0L, a.f64);
}


// Val
TEST(t_g1, agg_val_decode)
{
   Agg a = {0};
   int n = decode_Agg_Message(&a, (unsigned char*)msgAggVal);
   EXPECT_EQ(sizeof(msgAggVal), n);
   EXPECT_EQ('\x12', a.c);
   EXPECT_EQ(0x1234, a.n16);
   EXPECT_EQ(0x12345678L, a.n32);
   EXPECT_FLOAT_EQ(5.6904566e-28, a.f32);
   EXPECT_DOUBLE_EQ(5.626349274901198034931323603413e-221L, a.f64);
}
