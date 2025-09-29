// (c) Holly Australia Pty Ltd 2011

#include "bush.h"
#include <gtest/gtest.h>

// HVP-6754
// Check that we can make recursive data structures.

bush*
make_bush(int depth, int width, int id)
{
   bush* b = (bush*)(calloc(1, sizeof(bush)));
   b->id = id;

   if (depth > 0) {
      int child_id = id * 10;
      int child_depth = depth - 1;

      for (int i = 0; i < width; ++i) {
         ++child_id;
         bush* child = make_bush(child_depth, width, child_id);
         AddLinkedList(&b->baby, child);
      }
   }

   return b;
}

const size_t buf_size =  2000;

TEST(t_bush, endec) {
   bush* b1 = make_bush(3, 4, 1);
   void* buffer = calloc(1, buf_size);
   int enc_size = encode_bush_Message(b1, (unsigned char*)buffer, buf_size);

   bush b2 = {0};
   int dec_size = decode_bush_Message(&b2, (unsigned char*)buffer);

   EXPECT_GT(enc_size, 0);
   EXPECT_EQ(0, compare_bush_Message(b1, &b2));
   EXPECT_EQ(enc_size, dec_size);

   free_bush_Message(&b2);
   free_bush_Message(b1);
   free(b1);
}
